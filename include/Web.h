#ifndef __Web_H__
#define __Web_H__

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <stddef.h>

#include "CONFIG.h"

struct MachineInfo
{
	String nom;
	String type;
	bool disponible;
	String temps;
	String statut;
};

void InitWeb();
bool getAllMachinesFromWeb(MachineInfo *machines, size_t maxMachines, size_t &machineCount, String &siteName);

#endif // __Web_H__