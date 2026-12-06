#ifndef WIFI_OPERATIONS_H
#define WIFI_OPERATIONS_H

#include <Arduino.h>


extern String Client_SSID, Password_SSID ,AP_SSID, Password_AP;

extern bool pripojeno;

void setupAP();
void PripojWiFi(String ssid, String password);
void WiFiDualMode();
extern String IPAddressDHCP;

#endif
