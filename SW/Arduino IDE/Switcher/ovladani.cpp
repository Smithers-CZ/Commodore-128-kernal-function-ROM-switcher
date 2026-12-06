#include <Arduino.h>
#include "ovladani.h"
#include "settings.h"

Adafruit_MCP23X17 mcp1, mcp2; // mcp1 = I/O výstup; mcp2 = RGB LED panel

SemaphoreHandle_t i2cMutex = NULL; // vytvořen v INITMCP(), viz níže // created in INITMCP(), see below

// Dokud inicializace neproběhne úspěšně, považujeme MCP za chybné - ConfigError() pak nesahá na neinicializovaný hardware.
// Until initialization succeeds, the MCP is considered faulty - ConfigError() then does not touch uninitialized hardware.
bool MCP1error = true, MCP2error = true;
byte RGBLEDporadi[8] = {RGB_Red, RGB_Green, RGB_Blue, RGB_Magenta, RGB_Yellow, RGB_Cyan, RGB_White, RGB_Black};
uint64_t Temptime;
bool firstrun = true;
byte wifiLED = 1;
bool PortIOConfig[8] = {0, 0, 0, 0, 0, 0, 0, 0};

void INITMCP1(byte address) // Inicializace MCP1 // Initializing MCP1 - for kernels
{
    if (!mcp1.begin_I2C(address))
    {
        DebugText("MCP 0x");
        DebugText(String(address, HEX));
        DebugTextln(" Error.");
        MCP1error = true; // chybu ohlásí INITMCP() až po pokusu o inicializaci obou MCP // INITMCP() reports the error after trying to initialize both MCPs
    }
    else
    {
        MCP1error = false;
        DebugTextln("Nastavuji Piny na MCP1 / Setting the Pins on the MCP1");
        for (byte a = 0; a < 16; a++)
        {
            mcp1.pinMode(a, OUTPUT);
            DebugText("PIN ");
            DebugTextln(String(a));
        }
    }
}

void INITMCP2(byte address) // Inicializace MCP2 // Initializing MCP2 - for LEDs
{
    if (!mcp2.begin_I2C(address))
    {
        DebugText("MCP 0x");
        DebugText(String(address, HEX));
        DebugTextln(" Error.");
        MCP2error = true;
    }
    else
    {
        MCP2error = false;
        DebugTextln("Nastavuji Piny na MCP2 / Setting the Pins on the MCP2");
        for (byte a = 0; a < 16; a++)
        {
            mcp2.pinMode(a, OUTPUT);
            DebugText("PIN ");
            DebugTextln(String(a));
        }
    }
}

void INITMCP() // Inicializace obou MCP // Initializing both MCPs
{
    i2cMutex = xSemaphoreCreateMutex(); // musí existovat dřív, než se rozběhne webserver/websocket task // must exist before the webserver/websocket task starts
    INITMCP1(MCP1);
    INITMCP2(MCP2);
    // Chyba se hlásí až teď: když selže jen jeden MCP, druhý (LED) může ještě fungovat a ConfigError() jím zablikat.
    // The error is reported only now: if just one MCP fails, the other one (LED) may still work and ConfigError() can blink with it.
    if (MCP1error || MCP2error)
    {
        ConfigError(MCP1error ? "MCP1 Error" : "MCP2 Error");
    }
    DebugTextln("004 MCP Phase done.");
}

// ---------------------------------------- ovládání RGB LED / RGB LED control ---------------------------------------- //

void RGBLEDcontrol(byte cislo, bool R, bool G, bool B) // číslo LED / LED number (1, 2, 3), R ON|OFF, G ON|OFF, B ON|OFF
{
    if (!MCP2error && cislo >= 1 && cislo <= 3) // jen existující LED (1-3) // only existing LEDs (1-3)
    {
        byte pinstart = 0;
        pinstart = (cislo * 3) - 3;
        mcp2.digitalWrite(pinstart, R);
        mcp2.digitalWrite(pinstart + 1, G);
        mcp2.digitalWrite(pinstart + 2, B);
    }
}

void RGBLED(byte cislo, byte color) // zapnutí LED č. (1,2,3) barvou R-G-B (převod DEC-BIN) // turning on LED no. (1,2,3) with R-G-B color (DEC-BIN conversion)
{
    // "color" (0-7) je binárně R-G-B (viz #define RGB_xxx v settings.h), takže stačí vyčíst jednotlivé bity místo osmi ručně vypsaných case větví.
    // "color" (0-7) is binary R-G-B (see #define RGB_xxx in settings.h), so we can just read out the individual bits instead of eight hand-written case branches.
    color &= 7; // jen 0-7 // only 0-7
    RGBLEDcontrol(cislo, bitRead(color, 2), bitRead(color, 1), bitRead(color, 0));
}

void CReset(bool stav) // Signál RESET pro Commodore se zpožďováním // Commodore RESET signal with delay
{
    if (stav)
    {
        DebugTextln("RESET high");
        delay(COMMODOREResetTime);
        digitalWrite(RESETPin, stav);
    }
    else
    {
        DebugTextln("RESET low");
        digitalWrite(RESETPin, stav);
        delay(COMMODOREResetTime);
    }
}

void PowerOn() // Efekt po zapnutí systému (RED - GREEN) // Effect after turning on the system (RED - GREEN)
{
    delay(RychlostLED);
    OneColor(RGB_Green);
    delay(RychlostLED);
    OneColor(RGB_Red);
    delay(RychlostLED);
    OneColor(RGB_Blue);
    DebugTextln("005 Power On");
}

void OneColor(byte barva) // Nastaví na všech LED jednotnou barvu // Sets all LEDs to a uniform color
{
    for (byte c = 1; c <= 3; c++)
    {
        RGBLED(c, barva);
    }
}

void WiFiConnectLED() // Efekt při připojování WiFi (modré běžící světlo) // WiFi connecting effect (blue running light)
{
    RGBLED(wifiLED, RGB_Blue);
    delay(RychlostLED); // sekvenční kód (setup) - stačí obyčejný delay() // sequential code (setup) - a plain delay() is enough
    wifiLED++;
    if (wifiLED == 4)
    {
        wifiLED = 1;
        RGBLED(1, RGB_Black);
        RGBLED(2, RGB_Black);
        RGBLED(3, RGB_Black);
    }
    if (wifiLED > 1)
    {
        RGBLED(wifiLED - 1, RGB_Black);
    }
}
// ---------------------------------------- ovládání IO / IO control ---------------------------------------- //

void SetIOKernels() // Spustí RESET, nastaví adresy pro zvolené kernely a vypne RESET // Starts RESET, sets addresses for selected kernels, and turns off RESET
{
    // Zamknutí I2C mutexu - může sem vstoupit jak hlavní loop(), tak WebSocket task, proto se nesmí prolnout dvě souběžná volání.
    // Lock the I2C mutex - both the main loop() and the WebSocket task can enter here, so two concurrent calls must not interleave.
    if (i2cMutex != NULL)
    {
        xSemaphoreTake(i2cMutex, portMAX_DELAY);
    }

    CReset(LOW);
    PortIOSet();
    for (byte f = 0; f < 8; f++)
    {
        if (!MCP1error)
        {
            mcp1.digitalWrite(f, PortIOConfig[f]);
        }
    }
    ShowIOStatLED();
    CReset(HIGH);

    if (i2cMutex != NULL)
    {
        xSemaphoreGive(i2cMutex);
    }

    DebugTextln("007 Set IO Kernels");
}

// ---------------------------------------- změna kernelů z více tasků / kernel change from multiple tasks ---------------------------------------- //

static portMUX_TYPE kernelMux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool kernelChangePending = false;
static byte pendingSel[3] = {1, 1, 1};

bool RequestKernelChange(int u32, int u35, int u36) // volá WebSocket task // called by the WebSocket task
{
    if (u32 < 1 || u32 > U32ROMCount + 1 || u35 < 1 || u35 > U35ROMCount + 1)
    {
        return false;
    }
    if (!U36Empty && (u36 < 1 || u36 > U36ROMCount + 1)) // prázdná U36 se nekontroluje, bude vždy 8 // an empty U36 is not checked, it will always be 8
    {
        return false;
    }
    portENTER_CRITICAL(&kernelMux);
    pendingSel[0] = (byte)u32;
    pendingSel[1] = (byte)u35;
    pendingSel[2] = U36Empty ? 8 : (byte)u36;
    kernelChangePending = true;
    portEXIT_CRITICAL(&kernelMux);
    return true;
}

void ProcessKernelChange() // volá loop() // called by loop()
{
    if (!kernelChangePending)
    {
        return;
    }
    byte s[3];
    portENTER_CRITICAL(&kernelMux);
    s[0] = pendingSel[0];
    s[1] = pendingSel[1];
    s[2] = pendingSel[2];
    kernelChangePending = false;
    portEXIT_CRITICAL(&kernelMux);
    ApplyKernelSelection(s[0], s[1], s[2]);
}

void ApplyKernelSelection(byte u32, byte u35, byte u36)
{
    U32ROMSel = u32;
    U35ROMSel = u35;
    U36ROMSel = U36Empty ? 8 : u36; // LED pro prázdnou U36 je černá // the LED for an empty U36 is black
    saveIOconfig();
    SetIOKernels();
    notifyClients(Strana());
}

void PortIOSet() // Nastavení binárních hodnot podle zvolených kernelů (převod DEC->BIN) // Setting binary values ​​according to selected kernels (DEC->BIN conversion)
{
    // --- U32 select--
    // first digit
    PortIOConfig[2] = DecToBin(U32ROMSel, 3);
    // second digit
    PortIOConfig[1] = DecToBin(U32ROMSel, 2);
    // third digit
    PortIOConfig[0] = DecToBin(U32ROMSel, 1);

    // --- U35 select--
    // first digit
    PortIOConfig[4] = DecToBin(U35ROMSel, 2);
    // second digit
    PortIOConfig[3] = DecToBin(U35ROMSel, 1);

    // --- U36 select--
    // first digit
    PortIOConfig[7] = DecToBin(U36ROMSel, 3);
    // second digit
    PortIOConfig[6] = DecToBin(U36ROMSel, 2);
    // third digit
    PortIOConfig[5] = DecToBin(U36ROMSel, 1);
}

void ShowIOStatLED() // nastavení barev LED podle zvolených kernelů //setting LED colors according to selected kernels
{
    // index je ošetřen proti čtení mimo pole (platné hodnoty jsou 1-8, jinak LED zhasne)
    // the index is guarded against reading outside the array (valid values are 1-8, otherwise the LED goes off)
    RGBLED(1, (RGBLEDporadi[(U32ROMSel >= 1 && U32ROMSel <= 8) ? U32ROMSel - 1 : 7]));
    RGBLED(2, (RGBLEDporadi[(U35ROMSel >= 1 && U35ROMSel <= 8) ? U35ROMSel - 1 : 7]));
    RGBLED(3, (RGBLEDporadi[(U36ROMSel >= 1 && U36ROMSel <= 8) ? U36ROMSel - 1 : 7]));
    DebugTextln("010 Show IO Stat LED");
}

void ConfigError(String ErrMessage) // zastav běh Commodoru, pokud je v konfiguračních souborech jakákoli chyba // stop Commodore if there is any error in the configuration files
{
    CReset(LOW);
    DebugText("Configuration Error at: ");
    DebugTextln(ErrMessage);

    while (1) // nekonečná smyčka  // infinite loop 
    {
        // Blikani cervenou LED jde pres I2C (mcp2). Pokud MCP2 vubec neni pripojeny/nalezeny, nesmime se o zapis na jeho piny ani pokouset -
        // jen cekat. SW tak zustane "zastaveny" navzdy (nikdy se nevrati ze setup()), ale nijak nesahne na nepripojeny hardware.
        // Blinking the red LED goes over I2C (mcp2). If MCP2 isn't connected/found at all, we must not even attempt to write to its
        // pins - just wait. The SW stays "halted" forever (never returns from setup()), but never touches hardware that isn't connected.
        if (!MCP2error)
        {
            OneColor(RGB_Red);
            delay(RychlostLED);
            OneColor(RGB_Black);
            delay(RychlostLED);
        }
        else
        {
            delay(RychlostLED);
        }
    }
}

bool DecToBin(byte vstup, byte pozice) // pozice: 1 = 00X, 2=0X0, 3=X00 (vstup je v rozsahu 1-8)
// pozice: 1 = 00X, 2 = 0X0, 3 = X00 (vstup is in range 1-8)
{
    // vstup 1-8 odpovídá binárnímu číslu (vstup-1) 0-7; "pozice" jen vybírá bit. // vstup 1-8 corresponds to the binary number (vstup-1) 0-7; "pozice" just picks the bit.
    return bitRead(vstup - 1, pozice - 1);
}
