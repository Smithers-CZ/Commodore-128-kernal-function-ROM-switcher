#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Adafruit_MCP23X17.h>
#include <IECDevice.h>
#include <IECBusHandler.h>

#include <File_handling.h>
#include <Wifi_operations.h>
#include <main.h>
#include <web_strany.h>
#include <diagnostic.h>
#include <ovladani.h>
#include <Commodore_comm.h>


#define VelikostPole(arg) ((unsigned int) (sizeof (arg) / sizeof (arg [0])))
#define BaudRate 115200
#define BaudRateC64 1200
#define ZnakProCislo "#"

#define SCL 22
#define SDA 21
#define RXD 26 // UART2
#define TXD 27 // UART2
#define RXDC64 16 // C64 UART1
#define TXDC64 17 // C64 UART1


#define MCP1 0x20
#define MCP2 0x21

#define RESETPin 5 // ovládání přímo z ESP // control directly from ESP
#define COMMODOREResetTime 1000 // čas přidržení resetu pro Commodore v ms //

#define RychlostLED 500 // pauza v ms pro LED // pause in ms for LED


//#define DebugON // Pro zapnutí zobrazrní diagnostických textů na Serial Monitoru // To enable the display of diagnostic texts on the Serial Monitor

// převod názvu barvy na číslo pro RGB LED // converting color name to number for RGB LED
#define RGB_Black 0
#define RGB_Blue 1
#define RGB_Green 2
#define RGB_Cyan 3
#define RGB_Red 4
#define RGB_Magenta 5
#define RGB_Yellow 6
#define RGB_White 7


// nastavení AP // AP settings
extern IPAddress ip;
extern String IPAddressAP;
extern IPAddress gateway;
extern IPAddress subnet;
#define WiFiPocetPokusuPripojeni 10 // maximální počet pokusů připojení k WiFi // maximum number of WiFi connection attempts
// Výchozí AP, pokud je wifi_AP.txt chybný/chybí // Default AP if wifi_AP.txt is missing/invalid
#define DEFAULT_AP_SSID "Commodore 128"
#define DEFAULT_AP_PASSWORD "Commodore"


// device number
extern byte DEVICE_NUMBER;

//IEC BUS deklarace // IEC BUS declaration
#if defined(__AVR__) || defined(__SAM3X8E__) || defined(ARDUINO_UNOR4_MINIMA) || defined(ARDUINO_UNOR4_WIFI)

#define PIN_ATN   3
#define PIN_CLK   4
#define PIN_DATA  5

#elif defined(ARDUINO_ARCH_RP2040)

#define PIN_ATN   2
#define PIN_CLK   3
#define PIN_DATA  4

#elif defined(ARDUINO_WT32_ETH01)

#define PIN_ATN   IO35
#define PIN_CLK   IO14
#define PIN_DATA  IO15

#elif defined(ARDUINO_ARCH_ESP32)

#define PIN_ATN 35
#define PIN_CLK 32
#define PIN_DATA 33

#endif

#endif // SETTINGS_H
