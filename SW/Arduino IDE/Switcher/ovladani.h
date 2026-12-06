#ifndef OVLADANI_H
#define OVLADANI_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

extern byte RGBLEDporadi[8];

// Mutex chránící přístup k I2C sběrnici (mcp1/mcp2). Změna kernelů se nově provádí VÝHRADNĚ z loop()
// (WebSocket task jen zadá požadavek přes RequestKernelChange()), mutex zůstává jako pojistka.
// Mutex protecting access to the I2C bus (mcp1/mcp2). Kernel changes are now done ONLY from loop()
// (the WebSocket task only queues a request via RequestKernelChange()); the mutex stays as a safeguard.
extern SemaphoreHandle_t i2cMutex;

// Požadavek na změnu kernelů z jiného tasku (WebSocket). Ověří rozsah; vrací false, pokud jsou hodnoty neplatné.
// Samotné uložení, reset a přepnutí provede ProcessKernelChange() volané z loop().
// Kernel change request from another task (WebSocket). Validates the range; returns false if the values are invalid.
// The actual saving, reset and switching is done by ProcessKernelChange() called from loop().
bool RequestKernelChange(int u32, int u35, int u36);
void ProcessKernelChange();
// Uloží volbu, provede reset + přepnutí a rozešle novou stránku webovým klientům (volat jen z loop()).
// Saves the selection, performs reset + switch and sends the new page to web clients (call from loop() only).
void ApplyKernelSelection(byte u32, byte u35, byte u36);


void INITMCP1(byte address);
void INITMCP2(byte address);
void INITMCP();
void RGBLEDcontrol(byte cislo, bool R, bool G, bool B);
void RGBLED(byte cislo, byte color);
void CReset (bool stav);
void PowerOn();
void OneColor (byte barva);
void WiFiConnectLED();
void SetIOKernels();
void PortIOSet();
void ShowIOStatLED();
void ConfigError(String ErrMessage);
bool DecToBin(byte vstup, byte pozice);

#endif
