#include "Web.h"
#include <time.h>

namespace
{
    const char *BASE_URL = "https://api.touchnpay.fr";

    String extractUidFromPageUrl(const char *pageUrl)
    {
        String url(pageUrl ? pageUrl : "");
        int lastSlash = url.lastIndexOf('/');
        if (lastSlash < 0 || lastSlash >= (int)url.length() - 1)
        {
            return "";
        }
        return url.substring(lastSlash + 1);
    }

    bool isDryerName(const String &name)
    {
        String upper = name;
        upper.toUpperCase();
        return upper.indexOf("SECHOIR") >= 0 || upper.indexOf("SÉCHOIR") >= 0;
    }

    String extractTimeFromIso(const String &isoDate)
    {
        int tPos = isoDate.indexOf('T');
        if (tPos >= 0 && (tPos + 6) <= (int)isoDate.length())
        {
            return isoDate.substring(tPos + 1, tPos + 6);
        }
        return "";
    }

    time_t parseIsoToEpochUTC(const String &isoDate)
    {
        int year = 0;
        int month = 0;
        int day = 0;
        int hour = 0;
        int minute = 0;
        int second = 0;

        if (sscanf(isoDate.c_str(), "%d-%d-%dT%d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6)
        {
            return 0;
        }

        struct tm tmValue = {};
        tmValue.tm_year = year - 1900;
        tmValue.tm_mon = month - 1;
        tmValue.tm_mday = day;
        tmValue.tm_hour = hour;
        tmValue.tm_min = minute;
        tmValue.tm_sec = second;
        tmValue.tm_isdst = 0;

        return mktime(&tmValue);
    }

    long minutesSinceIso(const String &isoDate)
    {
        time_t now = time(nullptr);
        if (now < 1700000000)
        {
            return -1;
        }

        time_t started = parseIsoToEpochUTC(isoDate);
        if (started <= 0 || now < started)
        {
            return -1;
        }

        return (long)((now - started) / 60);
    }

    bool httpGet(WiFiClientSecure &client, const String &url, String &payload)
    {
        String finalUrl = url;
        finalUrl += (url.indexOf('?') >= 0) ? "&_ts=" : "?_ts=";
        finalUrl += String(millis());

        HTTPClient https;
        if (!https.begin(client, finalUrl))
        {
            Serial.println("Erreur: impossible d'initialiser HTTPS");
            return false;
        }

        https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
        https.setRedirectLimit(5);

        int httpCode = https.GET();
        if (httpCode <= 0)
        {
            Serial.print("Erreur HTTP: ");
            Serial.println(httpCode);
            https.end();
            return false;
        }

        if (httpCode != HTTP_CODE_OK)
        {
            Serial.print("Code HTTP inattendu: ");
            Serial.println(httpCode);
            https.end();
            return false;
        }

        payload = https.getString();
        https.end();
        return true;
    }
}

void InitWeb()
{
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nConnecté");

    setenv("TZ", "UTC0", 1);
    tzset();
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    time_t now = time(nullptr);
    int tries = 0;
    while (now < 1700000000 && tries < 20)
    {
        delay(250);
        now = time(nullptr);
        tries++;
    }
}

bool getDataFromWeb(String &nom, String &statut)
{
    MachineInfo machine;
    size_t count = 0;
    String siteName;
    bool ok = getAllMachinesFromWeb(&machine, 1, count, siteName);
    if (!ok || count == 0)
    {
        return false;
    }
    nom = machine.nom;
    statut = machine.statut;
    return true;
}

bool getAllMachinesFromWeb(MachineInfo *machines, size_t maxMachines, size_t &machineCount, String &siteName)
{
    machineCount = 0;
    siteName = "";

    if (machines == nullptr || maxMachines == 0)
    {
        Serial.println("Buffer machines invalide");
        return false;
    }

    String uid = extractUidFromPageUrl(PAGE_URL);
    if (uid.isEmpty())
    {
        Serial.println("Impossible d'extraire l'UID depuis PAGE_URL");
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();

    String infoPayload;
    String machinesPayload;
    String infoUrl = String(BASE_URL) + "/public/" + uid + "/infos";
    String machinesUrl = String(BASE_URL) + "/public/" + uid;

    if (!httpGet(client, infoUrl, infoPayload))
    {
        return false;
    }
    if (!httpGet(client, machinesUrl, machinesPayload))
    {
        return false;
    }

    {
        DynamicJsonDocument infoDoc(4096);
        DeserializationError infoError = deserializeJson(infoDoc, infoPayload);
        if (!infoError)
        {
            siteName = infoDoc["publicname"] | "";
        }
    }

    DynamicJsonDocument machinesDoc(32768);
    DeserializationError machinesError = deserializeJson(machinesDoc, machinesPayload);
    if (machinesError)
    {
        Serial.print("Erreur JSON machines: ");
        Serial.println(machinesError.c_str());
        return false;
    }

    JsonArray list = machinesDoc.as<JsonArray>();
    if (list.isNull())
    {
        Serial.println("Format inattendu: la réponse machines n'est pas une liste");
        return false;
    }

    for (JsonObject machine : list)
    {
        if (machineCount >= maxMachines)
        {
            break;
        }

        String machineTypeCode = machine["machine_type"] | "";
        String name = machine["machine_name"] | "Inconnue";

        String normalizedType;
        if (machineTypeCode == "mal")
        {
            normalizedType = "Lavage";
        }
        else if (machineTypeCode == "sec")
        {
            normalizedType = "Sèche-linge";
        }
        else if (isDryerName(name))
        {
            normalizedType = "Sèche-linge";
        }
        else
        {
            continue;
        }

        bool isFictiveOccupation = machine["is_fictive_occupation"] | false;
        bool machineStateFictive = machine["machine_state_fictive"] | false;
        String machineState = machine["machine_state"] | "1";
        bool machineDisabled = machine["machine_in_service"] | false;

        bool available = false;
        if (isFictiveOccupation)
        {
            available = (machineStateFictive == false);
        }
        else
        {
            available = (machineState == "0");
        }

        String startedAt = machine["started_at"] | "";
        String dateTime = machine["date_time"] | "";

        machines[machineCount].nom = name;
        machines[machineCount].type = normalizedType;
        machines[machineCount].disponible = available;

        if (machineDisabled)
        {
            machines[machineCount].statut = "Hors service";
            machines[machineCount].temps = "";
        }
        else if (available)
        {
            machines[machineCount].statut = "Disponible";
            machines[machineCount].temps = "";
        }
        else
        {
            String hhmm = extractTimeFromIso(startedAt);
            if (hhmm.isEmpty())
            {
                hhmm = extractTimeFromIso(dateTime);
            }
            long elapsedMin = minutesSinceIso(startedAt);

            if (!hhmm.isEmpty())
            {
                machines[machineCount].statut = "Occupé";
                if (elapsedMin >= 0)
                {
                    machines[machineCount].temps = String(elapsedMin) ;
                }
                else
                {
                    machines[machineCount].temps = "En cours";
                }
            }
            else
            {
                machines[machineCount].statut = "Occupé";
                machines[machineCount].temps = "En cours";
            }
        }

        machineCount++;
    }

    if (machineCount == 0)
    {
        Serial.println("Aucune machine lave-linge/sèche-linge trouvée");
        return false;
    }

    return true;
}
