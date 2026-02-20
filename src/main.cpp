#include <Arduino.h>

#include "Display.h"
#include "Web.h"

void setup()
{
  Serial.begin(115200);
  delay(200);

  // Display initialization
  initDisplay();
  
  // Web initialization
  InitWeb();
}

void loop()
{
  ClearDisplay();
  LineDisplay();

  const size_t MAX_MACHINES = 24;
  MachineInfo machines[MAX_MACHINES];
  size_t machineCount = 0;
  String siteName;

  if (getAllMachinesFromWeb(machines, MAX_MACHINES, machineCount, siteName))
  {
    Serial.println("Données récupérées :");
    if (!siteName.isEmpty())
    {
      Serial.println("Site : " + siteName);
    }
    Serial.println("Nombre de machines : " + String(machineCount));
    

    const char* line1 = "-";
    if (machineCount > 0)
    {
      if (machines[0].statut == "Disponible")
      {
        line1 = "Disp";
      }
      else
      {
        line1 = machines[0].temps.c_str();
      }
    }

    const char* line2 = "-";
    if (machineCount > 0)
    {
      if (machines[1].statut == "Disponible")
      {
        line2 = "Disp";
      }
      else
      {
        line2 = machines[1].temps.c_str();
      }
    }

    const char* line3 = "-";
    if (machineCount > 0)
    {
      if (machines[2].statut == "Disponible")
      {
        line3 = "Disp";
      }
      else
      {
        line3 = machines[2].temps.c_str();
      }
    }

    const char* line4 = "-";
    if (machineCount > 0)
    {
      if (machines[3].statut == "Disponible")
      {
        line4 = "Disp";
      }
      else      {
        line4 = machines[3].temps.c_str();
      }
    }
    
    WriteText(line1, line2, line3, line4);

    for (size_t i = 0; i < machineCount; i++)
    {
      Serial.println("------");
      Serial.println("Nom : " + machines[i].nom);
      Serial.println("Type : " + machines[i].type);
      Serial.println("Disponible : " + String(machines[i].disponible ? "true" : "false"));
      Serial.println("Statut : " + machines[i].statut);
      Serial.println("Temps : " + (machines[i].temps.isEmpty() ? String("-") : machines[i].temps));
    }
  }
  else
  {
    Serial.println("Erreur lors de la récupération des machines");
  }



  delay(30000);
}