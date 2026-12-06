#include <Arduino.h>
#include <main.h>
#include <settings.h>
// doplňkem je programové vybavení pro Commodore (basic) - ovládání pomocí programu "SWITCHER CONTROL.PRG"
// The package includes software for the Commodore (BASIC)—operation via the "SWITCHER CONTROL.PRG" program.
// změna KERNELŮ pomocí výše uvedeného programu, webového rozhraní a příkazů z C= (LOAD"U32#1", ID..., LOAD"U35#1", ID..., LOAD"U36#1", ID..., LOAD"U32#1U35#1U36#1", ID...)
// changing KERNELs using the aforementioned program, the web interface, and C= commands (LOAD"U32#1", ID..., LOAD"U35#1", ID..., LOAD"U36#1", ID..., LOAD"U32#1U35#1U36#1", ID...)


void setup()
{
    pinMode(RESETPin, OUTPUT); // pin pro reset Commodore // Commodore reset pin
    CReset(LOW); // než se zapne ovládání, bude Commodore Reset na LOW // before the control is turned on, the Commodore Reset will be LOW
    // Inicializace SCL, SDA, Serial a dalších komponentů - IEC... // Initialization of SCL, SDA, Serial and other components - IEC...

    #ifdef DebugON
    Serial.begin(BaudRate); // debug serial line USB
    #endif

    DebugTextln("");
    DebugTextln("001 BOOTING...");
    CommSerBegin();            // UART 1
    Comm64SerBegin();          // UART 2
    INITMCP();                 // inicializace MCP (ovládání LED, přepínání kernelů) // MCP initialization (LED control, kernel switching)

    // Power-ON sekvence (LED) // Power-ON sequence (LED)
    PowerOn();

    // Načtení dat z LittleFS (pokud nejsou k dispozici, běh se zastaví (a také jakákoli chyby vyvolají RESET low a začne blikat červená LED)
    // Load data from LittleFS (if not available, the run will stop (and any errors will trigger RESET low and the red LED will start blinking)
    InitFilesystem();
    // Nastavení Kernelů - RESET high // Kernel Settings - RESET high
    SetIOKernels(); // zde je CReset LOW/HiGH

    // Připojení k WiFi a vytvoření přístupového bodu (dual mode) - LED připojovací frajeřinky // Connecting to WiFi and creating an access point (dual mode) - LED connection indicators
    ReadWiFiConfig();
    WiFiDualMode();
    ShowIOStatLED();

    // Web rozhraní // Web interface
    Webpages();
    initserver();

    // připojení sériového zařízení k sběrnici IEC // attach serial device to IEC bus
    AttachDevice();

    // inicializace sběrnice IEC // initialize IEC bus
    IECBusBegin();
    DebugTextln("015 End of Setup phase");
    test=true;
}

void loop()
{
    WebSocketCleanup(); // vyčištění Websocketu // Websocket cleanup
    IECBusTask();       // komunikace sběrnice IEC (toto zavolá funkce čtení a zápisu) // handle IEC bus communication (this will call the read and write functions)
    ReadIECSerial();    // kontrola, zda jsou nějaká data na sběrnici IEC // checking if there is any data on the IEC bus
    // pokud jsou na sběrnici IEC nějaká data, prohledej, zda-li obsahuje relevantní data, a pokud ano, nastav kernely podle těchto hodnot
    // if there is any data on the IEC bus, check if it contains relevant data, and if so, set the kernels according to these values
    // příkaz z IEC se zpracuje právě jednou a hned se vymaže - dříve se opakovaně vyhodnocoval při každém průchodu loop()
    // the IEC command is processed exactly once and cleared immediately - formerly it was re-evaluated on every pass of loop()
    if (CompletTextFromSerial.length() > 0)
    {
        String cmd = CompletTextFromSerial;
        CompletTextFromSerial = "";
        SearchSerial(cmd);
    }
    // změna kernelů zadaná z webu (WebSocket task jen zařadí požadavek, provede se zde v loop())
    // kernel change requested from the web (the WebSocket task only queues the request, it is executed here in loop())
    ProcessKernelChange();
    // pokud jsou na sériové lince USER portu nějaká data, zjisti, jestli bylo posláno klíčové slovo z programu v BASICu, a pokud ano, pošli po sériové lince odpověď
    // if there is any data on the USER port serial line, check if a keyword was sent from a BASIC program, and if so, send a response over the serial line
    ReadC64Serial();
}
