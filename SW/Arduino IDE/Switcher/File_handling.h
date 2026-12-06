#ifndef FILE_HANDLING_H
#define FILE_HANDLING_H

#include <Arduino.h>
#include "FS.h"
#include <LittleFS.h>

#define FORMAT_LITTLEFS_IF_FAILED true

extern byte U32ROMCount;
extern byte U35ROMCount;
extern byte U36ROMCount;
extern byte U32ROMSel;
extern byte U35ROMSel;
extern byte U36ROMSel;
extern String U32ROMName[8];
extern String U35ROMName[4];
extern String U36ROMName[8];
extern bool U36Empty;


void InitFilesystem();
void ReadWiFiConfig();
void IOU32Config();
void IOU35Config();
void IOU36Config();
void saveIOconfig();
String removeNewline(String input);
void DeviceConfig();

#endif
