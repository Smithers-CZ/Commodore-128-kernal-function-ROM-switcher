#include <Arduino.h>
#include <diagnostic.h>
#include <settings.h>

void DebugText(String text)
{
    #ifdef DebugON
    Serial.print(text);
    #endif
}

void DebugTextln(String text)
{
    #ifdef DebugON
    Serial.println(text);
    #endif
}

