#include <Arduino.h>
#include "settings.h"

IPAddress ip(10, 10, 10, 10);
// přepis předchozího řádku do textu s IP pro AP pro poslání do Commodore // rewrite the previous line into text with the IP for the AP to send to Commodore
String IPAddressAP = "10.10.10.10";
IPAddress gateway(10, 10, 10, 1);
IPAddress subnet(255, 255, 255, 0);

byte DEVICE_NUMBER = 0; // číslo zařízení pro identifikaci // device number for identification
