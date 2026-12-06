#ifndef COMMODORE_COMM_H
#define COMMODORE_COMM_H

#include <Arduino.h>

// ---------------- Konstanty / Constants ----------------

// Přijímací kruhový buffer IEC (viz Commodore_comm.cpp) // IEC receive ring buffer (see Commodore_comm.cpp)
#define IEC_RX_BUF_SIZE 128     // velikost kruhového bufferu // ring buffer size
#define IEC_MAX_LINE 64         // maximální délka příkazu z IEC (zbytek se zahodí) // maximum IEC command length (the rest is dropped)
#define IEC_IDLE_TIMEOUT 1000   // pauza v ms po posledním znaku = příkaz je kompletní // pause in ms after the last character = command is complete

// Nahrání programu SWITCHER CONTROL z LittleFS přes LOAD // Loading the SWITCHER CONTROL program from LittleFS via LOAD
#define SWITCHER_PRG_PATH "/switcher_control.prg" // soubor ve složce data/ // file in the data/ folder
#define SWITCHER_PRG_NAME "SWITCHER CONTROL"
#define SWITCHER_PRG_MAXSIZE 49152              // ochrana proti omylem nahranému obřímu souboru // protection against a huge file uploaded by mistake
#define IEC_NAME_MAX 32                         // maximální délka názvu souboru z LOAD // maximum length of the file name from LOAD

// LOAD"$",12: text, který se zobrazí po LIST místo adresáře // LOAD"$",12: the text shown by LIST instead of a directory
#define DIR_MESSAGE "DIRECTORY LISTING IS NOT SUPPORTED"


void AttachDevice();
void IECBusBegin();
void IECBusTask();
void CommSerBegin();
void Comm64SerBegin();
void ReadIECSerial();
void ReadC64Serial(); // nová verze s frontou odpovědí (dříve ReadC64Serial_II) // new version with a response queue (formerly ReadC64Serial_II)
void SearchSerial(const String &text);
String swapCase(String text);

extern String CompletTextFromSerial;
extern bool test;

#endif
