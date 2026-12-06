#include <Arduino.h>
#include <Commodore_comm.h>
#include <settings.h>
#include <vector>

// inicializace hardwarových sériových portů (CommSer není fyzicky připojen)
// initialization of hardware serial ports (CommSer is not physically connected)
HardwareSerial CommSer(1);
HardwareSerial C64Serial(2);
// ---------------- Fronta odpovedi pro C64/C128 ----------------
std::vector<String> responseQueue;

String searchString[] = {"U32", "U35", "U36"}; // Vyhledávaný text přes LOAD (pro vyhledávání se přidá znak #) // Search text via LOAD (add the # character for search)
String TextFromSerial = ""; // text skládaný z IEC sběrnice // text assembled from the IEC bus
String CompletTextFromSerial;
bool test = false;

// ---------------- Přijímací kruhový buffer IEC ----------------
// ---------------- IEC receive ring buffer ----------------
// IECBasicSerial::write() jen uloží bajt do bufferu (žádná alokace paměti, žádný String - write() může běžet v kontextu přerušení),
// zpracování probíhá až v loop() v ReadIECSerial(). Jeden zapisovatel (IEC) + jeden čtenář (loop) = není potřeba zámek.
// IECBasicSerial::write() only stores the byte in the buffer (no memory allocation, no String - write() may run in interrupt context),
// processing happens later in loop() in ReadIECSerial(). One writer (IEC) + one reader (loop) = no lock needed.
// (konstanty IEC_RX_BUF_SIZE, IEC_MAX_LINE a IEC_IDLE_TIMEOUT jsou v Commodore_comm.h)
// (the constants IEC_RX_BUF_SIZE, IEC_MAX_LINE and IEC_IDLE_TIMEOUT are in Commodore_comm.h)
static volatile uint8_t iecRxBuf[IEC_RX_BUF_SIZE];
static volatile uint8_t iecRxHead = 0; // zapisuje IEC task // written by the IEC task
static volatile uint8_t iecRxTail = 0; // čte loop() // read by loop()
static uint32_t iecLastCharTime = 0;
// ---------------- Buffer prichoziho radku pro user port ----------------
String c64InputLine = "";

// -----------------------------------------------------------------------------
// IECBasicSerial class implements a very basic IEC-to-serial converter
//
// Copyright (C) 2023 David Hansel
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301  USA
// -----------------------------------------------------------------------------

// ---------------- Nahrání programu SWITCHER CONTROL z LittleFS přes LOAD ----------------
// ---------------- Loading the SWITCHER CONTROL program from LittleFS via LOAD ----------------
// LOAD"*",12 nebo LOAD"SWITCHER CONTROL",12 pošle C128 program z LittleFS. Všechny ostatní názvy (U32#1...) jdou dál původní cestou.
// LOAD"*",12 or LOAD"SWITCHER CONTROL",12 sends the program from LittleFS to the C128. All other names (U32#1...) follow the original path.
// POZOR: listen()/unlisten()/talk()/untalk()/write() mohou běžet v kontextu přerušení (musí skončit do 1 ms) - žádný LittleFS, malloc ani String.
// NOTE: listen()/unlisten()/talk()/untalk()/write() may run in interrupt context (must return within 1 ms) - no LittleFS, malloc or String.
// Soubor se načte do RAM až v canRead() (tam smí operace trvat libovolně dlouho) a uvolní se v task().
// The file is loaded into RAM only in canRead() (which may take any amount of time) and freed in task().
// (konstanty SWITCHER_PRG_PATH, SWITCHER_PRG_NAME, SWITCHER_PRG_MAXSIZE a IEC_NAME_MAX jsou v Commodore_comm.h)
// (the constants SWITCHER_PRG_PATH, SWITCHER_PRG_NAME, SWITCHER_PRG_MAXSIZE and IEC_NAME_MAX are in Commodore_comm.h)

static char iecName[IEC_NAME_MAX];
static volatile uint8_t iecNameLen = 0;
static volatile bool iecNameOpen = false;  // právě přichází název souboru (OPEN na kanálu 0-14) // a file name is arriving (OPEN on channel 0-14)
static volatile bool prgRequested = false; // název odpovídá SWITCHER CONTROL // the name matches SWITCHER CONTROL
static volatile bool prgMode = false;      // probíhá TALK, posíláme program // TALK in progress, we are sending the program
static volatile bool prgCleanup = false;   // task() má uvolnit buffer // task() should free the buffer
static uint8_t *prgBuf = nullptr;
static size_t prgLen = 0;
static volatile size_t prgPos = 0;

// LOAD"$",12: adresář neexistuje, místo hlášky FILE NOT FOUND pošleme falešný "adresář" s textem, který se zobrazí po LIST
// LOAD"$",12: there is no directory, instead of FILE NOT FOUND we send a fake "directory" with a text that is shown by LIST
// (text chybové hlášky nelze po IEC změnit - LOAD čte jen data, status se čte jen z kanálu 15)
// (the error message text cannot be changed over IEC - LOAD reads only data, the status is readable only from channel 15)
// (text DIR_MESSAGE je v Commodore_comm.h) // (the DIR_MESSAGE text is in Commodore_comm.h)
static volatile bool dirRequested = false; // název začíná znakem $ // the name starts with the $ character
static volatile bool prgIsDir = false;     // posíláme falešný adresář místo programu // we are sending the fake directory instead of the program
static uint8_t dirBuf[128];
static size_t dirLen = 0;

// Název: "*", "SWITCHER*", "SWITCHER CONTROL", případně s předponou "0:". Znak ? zastupuje jeden znak.
// Name: "*", "SWITCHER*", "SWITCHER CONTROL", optionally with the "0:" prefix. The ? character stands for one character.
static bool NameMatchesSwitcher(const char *n, uint8_t len)
{
  const char *ref = SWITCHER_PRG_NAME;
  const uint8_t refLen = sizeof(SWITCHER_PRG_NAME) - 1;

  if (len >= 2 && n[0] == '0' && n[1] == ':')
  {
    n += 2;
    len -= 2;
  }
  for (uint8_t i = 0; i < len; i++)
  {
    if (n[i] == '*')
    {
      return true;
    }
    if (i >= refLen || (n[i] != '?' && n[i] != ref[i]))
    {
      return false;
    }
  }
  return len == refLen;
}

// Sestaví BASIC program ve tvaru adresáře (adresa $0401, odkazy na další řádky se po LOAD přepočítají samy)
// Builds a BASIC program in the form of a directory listing (address $0401, the links to the next lines are recalculated by BASIC after LOAD)
static void DirBuild()
{
  size_t p = 0;
  dirBuf[p++] = 0x01; // adresa načtení $0401 // load address $0401
  dirBuf[p++] = 0x04;

  auto addLine = [&](uint16_t num, const char *txt)
  {
    size_t len = strlen(txt);
    uint16_t next = 0x0401 + (uint16_t)(p - 2) + 4 + (uint16_t)len + 1; // adresa dalšího řádku // address of the next line
    dirBuf[p++] = next & 0xFF;
    dirBuf[p++] = next >> 8;
    dirBuf[p++] = num & 0xFF;
    dirBuf[p++] = num >> 8;
    for (size_t i = 0; i < len; i++)
    {
      dirBuf[p++] = (uint8_t)txt[i];
    }
    dirBuf[p++] = 0;
  };

  addLine(0, "\x12\"IEC SWITCHER    \" 12 2A"); // záhlaví v reverzu // header in reverse
  addLine(0, "\"" DIR_MESSAGE "\"");
  addLine(0, "BLOCKS FREE.");
  dirBuf[p++] = 0; // konec programu // end of program
  dirBuf[p++] = 0;
  dirLen = p;
}

static bool PrgLoad()
{
  File f = LittleFS.open(SWITCHER_PRG_PATH, "r");
  if (!f)
  {
    DebugTextln("PRG: soubor nenalezen / file not found: " SWITCHER_PRG_PATH);
    return false;
  }
  size_t sz = f.size();
  if (sz < 3 || sz > SWITCHER_PRG_MAXSIZE)
  {
    DebugTextln("PRG: neplatna velikost souboru / invalid file size");
    f.close();
    return false;
  }
  uint8_t *b = (uint8_t *)malloc(sz);
  if (b == nullptr)
  {
    DebugTextln("PRG: malo pameti / out of memory");
    f.close();
    return false;
  }
  size_t got = f.read(b, sz);
  f.close();
  if (got != sz)
  {
    free(b);
    return false;
  }
  prgBuf = b;
  prgLen = sz;
  prgPos = 0;
  DebugTextln("PRG: SWITCHER CONTROL nacten do RAM / loaded into RAM");
  return true;
}

class IECBasicSerial : public IECDevice
{
public:
  IECBasicSerial(uint8_t devnum) : IECDevice(devnum) {}

  virtual void task();
  virtual void listen(uint8_t secondary);
  virtual void unlisten();
  virtual void talk(uint8_t secondary);
  virtual void untalk();

  virtual int8_t canRead();
  virtual uint8_t read();
  virtual uint8_t peek();

  virtual int8_t canWrite();
  virtual void write(uint8_t data, bool eoi);
};

void IECBasicSerial::task()
{
  // volá se z IECBusHandler::task() (loop), tady je bezpečné uvolnit paměť
  // called from IECBusHandler::task() (loop), it is safe to free memory here
  if (prgCleanup && !prgMode)
  {
    free(prgBuf);
    prgBuf = nullptr;
    prgLen = 0;
    prgPos = 0;
    prgCleanup = false;
  }
}

void IECBasicSerial::listen(uint8_t secondary)
{
  if ((secondary & 0xF0) == 0xF0 && (secondary & 0x0F) != 0x0F) // OPEN kanálu 0-14 = název souboru (LOAD) // OPEN of channel 0-14 = file name (LOAD)
  {
    iecNameLen = 0;
    iecNameOpen = true;
    prgRequested = false;
    dirRequested = false;
  }
  else
  {
    iecNameOpen = false;
    if ((secondary & 0xF0) == 0xE0) // CLOSE
    {
      prgMode = false;
      prgCleanup = true;
    }
  }
}

void IECBasicSerial::unlisten()
{
  if (iecNameOpen) // název je kompletní // the name is complete
  {
    prgRequested = NameMatchesSwitcher(iecName, iecNameLen);
    dirRequested = !prgRequested && iecNameLen >= 1 && iecName[0] == '$';
    iecNameOpen = false;
  }
}

void IECBasicSerial::talk(uint8_t secondary)
{
  if ((prgRequested || dirRequested) && (secondary & 0xF0) == 0x60 && (secondary & 0x0F) < 2) // LOAD čte z kanálu 0 (nebo 1) // LOAD reads from channel 0 (or 1)
  {
    prgPos = 0;
    prgIsDir = dirRequested;
    prgMode = true;
  }
}

void IECBasicSerial::untalk()
{
  if (prgMode)
  {
    prgMode = false;
    prgRequested = false;
    dirRequested = false;
    prgCleanup = true;
  }
}

int8_t IECBasicSerial::canWrite()
{
  // Return -1 if we can't receive IEC bus data right now which will cause this
  // to be called again until we are ready and return 1.
  // Alternatively we could just wait within this function until we are ready.
  // Přijímáme do vlastního bufferu, takže stav CommSer (není fyzicky připojen) je tu nepodstatný.
  // We receive into our own buffer, so the state of CommSer (not physically connected) is irrelevant here.
  return (((iecRxHead + 1) % IEC_RX_BUF_SIZE) != iecRxTail) ? 1 : -1;
}

void IECBasicSerial::write(uint8_t data, bool eoi)
{
  // write() will only be called if canWrite() returned >0.
  uint8_t next = (iecRxHead + 1) % IEC_RX_BUF_SIZE;
  if (next != iecRxTail)
  {
    iecRxBuf[iecRxHead] = data;
    iecRxHead = next;
  }

  // paralelně skládáme název souboru (jen pro porovnání se SWITCHER CONTROL), PETSCII malá/velká písmena převedeme na velká ASCII
  // in parallel we assemble the file name (only for comparison with SWITCHER CONTROL), PETSCII lower/upper case letters are converted to ASCII uppercase
  if (iecNameOpen && iecNameLen < IEC_NAME_MAX)
  {
    uint8_t c = data;
    if (c >= 0xC1 && c <= 0xDA)
    {
      c -= 0x80;
    }
    else if (c >= 'a' && c <= 'z')
    {
      c -= 0x20;
    }
    iecName[iecNameLen] = (char)c;
    iecNameLen = iecNameLen + 1;
  }
}

int8_t IECBasicSerial::canRead()
{
  // Return 0 if we have nothing to send. This will indicate a "nothing to send"
  // (error) condition on the bus. If we returned -1 instead then canRead()
  // would be called repeatedly, blocking the bus, until we have something to send.
  // That would prevent us from receiving incoming data on the bus.
  if (prgMode)
  {
    if (prgIsDir)
    {
      if (dirLen == 0)
      {
        DirBuild();
      }
    }
    else if (prgBuf == nullptr && !PrgLoad())
    {
      prgMode = false; // soubor chybí = C128 dostane FILE NOT FOUND // file missing = the C128 gets FILE NOT FOUND
      return 0;
    }
    size_t total = prgIsDir ? dirLen : prgLen;
    size_t rem = (prgPos < total) ? (total - prgPos) : 0;
    return rem > 1 ? 2 : (int8_t)rem; // poslední bajt se pošle s EOI // the last byte is sent with EOI
  }

  uint8_t n = CommSer.available();
  return n > 1 ? 2 : n;
}

uint8_t IECBasicSerial::read()
{
  // read() will only be called if canRead() returned >0.
  if (prgMode)
  {
    const uint8_t *src = prgIsDir ? dirBuf : prgBuf;
    size_t total = prgIsDir ? dirLen : prgLen;
    return (src != nullptr && prgPos < total) ? src[prgPos++] : 0;
  }
  return CommSer.read();
}

uint8_t IECBasicSerial::peek()
{
  // použije se jen s JiffyDOS/fast-load protokoly // only used with JiffyDOS/fast-load protocols
  if (prgMode)
  {
    const uint8_t *src = prgIsDir ? dirBuf : prgBuf;
    size_t total = prgIsDir ? dirLen : prgLen;
    return (src != nullptr && prgPos < total) ? src[prgPos] : 0;
  }
  return 0;
}

// -----------------------------------------------------------------------------

IECBasicSerial iecSerial(DEVICE_NUMBER);
IECBusHandler iecBus(PIN_ATN, PIN_CLK, PIN_DATA);

void AttachDevice() // Pro použití v jiné části programu // For use in another part of the program
{
  iecSerial.setDeviceNumber(DEVICE_NUMBER);
  iecBus.attachDevice(&iecSerial);
  DebugText("013 Attach device no. ");
  DebugTextln(String(DEVICE_NUMBER));
}

void IECBusBegin() // Pro použití v jiné části programu // For use in another part of the program
{
  iecBus.begin();
  DebugTextln("014 IEC bus begin");
}

void IECBusTask() // Pro použití v jiné části programu // For use in another part of the program
{
  iecBus.task();
  if (test)
  {
    DebugTextln("016 Task in main loop");
    test = false;
  }
}

void CommSerBegin() // Inicializace sériového portu pro IECSerial // Initializing the serial port for IECSerial
{
  DebugTextln("002 UART2 IEC");
  CommSer.begin(BaudRate, SERIAL_8N1, RXD, TXD); // pro UART1 // for UART1
}

void Comm64SerBegin() // Inicializace sériového portu pro Commodore User port // Initializing the serial port for Commodore User port
{
  DebugTextln("003 UART1 C64");
  C64Serial.begin(BaudRateC64, SERIAL_8N1, RXDC64, TXDC64); // pro UART2 // for UART2
}

void ReadIECSerial() // Čtení dat (pokud jsou nějaká k dispozici) z IEC bufferu // Reading data (if any available) from the IEC buffer
{
  while (iecRxTail != iecRxHead)
  {
    char c = (char)iecRxBuf[iecRxTail];
    iecRxTail = (iecRxTail + 1) % IEC_RX_BUF_SIZE;
    if (TextFromSerial.length() < IEC_MAX_LINE)
    {
      TextFromSerial += c;
    }
    iecLastCharTime = millis();
  }

  // příkaz je kompletní, když po posledním znaku uplyne IEC_IDLE_TIMEOUT (rozdíl v uint32_t je odolný proti přetečení millis())
  // the command is complete when IEC_IDLE_TIMEOUT has passed since the last character (the uint32_t difference is safe against millis() overflow)
  if (TextFromSerial.length() > 0 && (uint32_t)(millis() - iecLastCharTime) >= IEC_IDLE_TIMEOUT)
  {
    CompletTextFromSerial = TextFromSerial;
    TextFromSerial = "";
    DebugText("Command from Commodore: ");
    DebugTextln(CompletTextFromSerial);
  }
}

// ---------------- Fronta odpovědí pro User port (LOAD/GET z BASICu) ----------------
// ---------------- Response queue for the User port (LOAD/GET from BASIC) ----------------
// Protokol: C128 pošle řádek "request <cmd>" a poté opakovaně "rts", dokud nedostane odpověď (fronta se vyprázdní prázdným řádkem).
// Protocol: the C128 sends a "request <cmd>" line and then repeatedly "rts"  until it gets a reply (the queue signals empty with a blank line).

static void queueKernelGroup(String names[], byte romCount)
// romCount je "pocet - 1", takze realny pocet poloh je romCount + 1
// romCount is "count - 1", so the real number of positions is romCount + 1
{
  byte realCount = romCount + 1;
  responseQueue.push_back(String(realCount));
  for (byte i = 0; i < realCount; i++)
  {
    responseQueue.push_back(names[i]);
  }
}

// Přepnutí ze sériové linky má dvě fáze, aby se program SWITCHER CONTROL mohl zeptat "jste si jisti?" jen když opravdu dojde k resetu:
//  1) "SET <U32> <U35> <U36>" (např. "SET 1 2 3") - jen zkontroluje a zapamatuje čísla, nic nepřepíná.
//     Odpověď: "0" = beze změny (reset nebude), "1" = změna a reset budou provedeny po příkazu GO, "2" = neplatná čísla/formát.
//  2) "GO" - provede zapamatované přepnutí (uloží, resetuje Commodore). Odpověď: "1" = provedu (reset proběhne až po odeslání odpovědi),
//     "0" = mezitím už se nic nemění, "2" = není co provést (nejdřív musí přijít SET).
// Serial switching has two phases so that the SWITCHER CONTROL program can ask "are you sure?" only when a reset will really happen:
//  1) "SET <U32> <U35> <U36>" (e.g. "SET 1 2 3") - only checks and remembers the numbers, switches nothing.
//     Reply: "0" = unchanged (no reset), "1" = change and reset will be done by the GO command, "2" = invalid numbers/format.
//  2) "GO" - performs the remembered switch (saves, resets the Commodore). Reply: "1" = doing it (the reset happens after the reply is sent),
//     "0" = nothing to change any more, "2" = nothing to do (SET must come first).
static bool pendingSerialValid = false; // SET prošel kontrolou a čeká na GO // SET passed the check and waits for GO
static bool pendingSerialApply = false; // odpověď na GO je ve frontě, po jejím odeslání přepnout // the reply to GO is queued, switch after it is sent
static byte pendingSerialSel[3] = {1, 1, 1};

static bool pendingSerialDiffers()
{
  return pendingSerialSel[0] != U32ROMSel || pendingSerialSel[1] != U35ROMSel || pendingSerialSel[2] != U36ROMSel;
}

static void queueKernelSet(const String &cmd)
{
  int v[3] = {0, 0, 0};
  if (sscanf(cmd.c_str() + 4, "%d %d %d", &v[0], &v[1], &v[2]) != 3)
  {
    responseQueue.push_back("2");
    return;
  }
  bool valid = v[0] >= 1 && v[0] <= U32ROMCount + 1 && v[1] >= 1 && v[1] <= U35ROMCount + 1 &&
               (U36Empty || (v[2] >= 1 && v[2] <= U36ROMCount + 1)); // prázdná U36 se nekontroluje ani nepřepíná // an empty U36 is neither checked nor switched
  if (!valid)
  {
    responseQueue.push_back("2");
    return;
  }

  pendingSerialSel[0] = (byte)v[0];
  pendingSerialSel[1] = (byte)v[1];
  pendingSerialSel[2] = U36Empty ? U36ROMSel : (byte)v[2];
  if (!pendingSerialDiffers())
  {
    DebugTextln("SET: ROM select unchanged.");
    responseQueue.push_back("0");
    return;
  }

  pendingSerialValid = true;
  responseQueue.push_back("1");
}

static void queueKernelGo()
{
  if (!pendingSerialValid)
  {
    responseQueue.push_back("2");
    return;
  }
  pendingSerialValid = false;
  if (!pendingSerialDiffers()) // mezitím se změnilo např. přes web // it changed in the meantime, e.g. via the web UI
  {
    responseQueue.push_back("0");
    return;
  }
  pendingSerialApply = true;
  responseQueue.push_back("1");
}

static void sendNextFromQueue()
{
  if (responseQueue.empty())
  {
    C64Serial.print("\r"); // fronta prazdna, aby C128 nezustal viset
    return;
  }
  String value = responseQueue.front();
  responseQueue.erase(responseQueue.begin());

  DebugText("Sending \"");
  DebugText(value);
  DebugTextln("\" to Commodore.");

  C64Serial.print(swapCase(value));
  C64Serial.print("\r");
  DebugTextln("Sent.");
}

static void buildResponseQueue(const String &cmd)
{
  responseQueue.clear();
  pendingSerialApply = false; // nový požadavek ruší nedokončené přepnutí // a new request cancels an unfinished switch
  if (!cmd.startsWith("SET ") && cmd != "GO")
  {
    pendingSerialValid = false; // jiný požadavek než SET/GO zapomene připravené přepnutí // any request other than SET/GO forgets the prepared switch
  }

  DebugText("Požadavek z Commodore / Request from Commodore: ");
  DebugTextln(cmd);

  if (cmd == "IP")
  {
    // IPAddressDHCP je prázdná, dokud se switcher nepřipojí k routeru // IPAddressDHCP is empty until the switcher has connected to the router
    responseQueue.push_back(IPAddressDHCP.length() > 0 ? IPAddressDHCP : String("Not connected!"));
  }
  else if (cmd == "AP")
  {
    responseQueue.push_back(IPAddressAP);
  }
  else if (cmd == "NR")
  {
    responseQueue.push_back(String(U32ROMSel));
    responseQueue.push_back(String(U35ROMSel));
    responseQueue.push_back(String(U36ROMSel));
  }
  else if (cmd == "U32")
  {
    queueKernelGroup(U32ROMName, U32ROMCount);
  }
  else if (cmd == "U35")
  {
    queueKernelGroup(U35ROMName, U35ROMCount);
  }
  else if (cmd == "U36")
  {
    if (U36Empty)
    {
      // prázdná patice: BASIC program očekává počet 0 (větev "U36 IS EMPTY") a žádné názvy
      // empty socket: the BASIC program expects a count of 0 (the "U36 IS EMPTY" branch) and no names
      responseQueue.push_back("0");
    }
    else
    {
      queueKernelGroup(U36ROMName, U36ROMCount);
    }
  }
  else if (cmd == "ID")
  {
    responseQueue.push_back(String(DEVICE_NUMBER));
  }
  else if (cmd.startsWith("SET "))
  {
    queueKernelSet(cmd);
  }
  else if (cmd == "GO")
  {
    queueKernelGo();
  }
}

static void handleC64Line(String line)
{
  line.trim();

  if (line == "RTS")
  {
    sendNextFromQueue();
    if (pendingSerialApply && responseQueue.empty()) // odpověď "1" je odeslána, teď můžeme resetovat // the "1" reply has been sent, now we can reset
    {
      pendingSerialApply = false;
      C64Serial.flush(); // počkej, až odejde poslední bajt // wait until the last byte has been sent
      DebugTextln("SET: ROM select changed, saving configuration.");
      ApplyKernelSelection(pendingSerialSel[0], pendingSerialSel[1], pendingSerialSel[2]); // uloží, resetuje, přepne a rozešle web klientům // saves, resets, switches and notifies web clients
    }
    return;
  }

  if (line.startsWith("REQUEST "))
  {
    String cmd = line.substring(8);
    cmd.trim();
    buildResponseQueue(cmd);
    return;
  }
}

void ReadC64Serial() // Čtení dat ze sériové linky na User portu a obsluha fronty odpovědí // Reading data from the User port serial line and handling the response queue
{
  while (C64Serial.available())
  {
    char c = (char)C64Serial.read();
    if (c == '\r' || c == '\n')
    {
      if (c64InputLine.length() > 0)
      {
        DebugText("Received \"");
        DebugText(c64InputLine);
        DebugTextln("\" on serial line.");

        handleC64Line(c64InputLine);
        c64InputLine = "";
      }
    }
    else
    {
      c64InputLine += c;
      if (c64InputLine.length() > 64)
      {
        c64InputLine = ""; // ochrana proti prasarne na lince // protection against garbage on the line
      }
    }
  }
}

// Najde v textu výraz <jmeno>#<cislice> (např. "U32#1") a vrátí číslici, jinak 0.
// Finds the expression <name>#<digit> in the text (e.g. "U32#1") and returns the digit, otherwise 0.
static byte FindRomNumber(const String &text, const String &name)
{
  int from = 0;
  while (true)
  {
    int idx = text.indexOf(name, from);
    if (idx < 0)
    {
      return 0;
    }
    int pos = idx + name.length();
    if (pos + 1 < (int)text.length() && text.charAt(pos) == ZnakProCislo[0] && isDigit(text.charAt(pos + 1)))
    {
      return (byte)(text.charAt(pos + 1) - '0');
    }
    from = idx + name.length();
  }
}

void SearchSerial(const String &vstup) // Hledání klíčových výrazů z IEC // Searching for key terms from IEC
{
  if (vstup.length() < 5) // nejkratší platný příkaz je např. "U32#1" // the shortest valid command is e.g. "U32#1"
  {
    return;
  }

  byte nova[3] = {U32ROMSel, U35ROMSel, U36ROMSel};
  byte maxRom[3] = {(byte)(U32ROMCount + 1), (byte)(U35ROMCount + 1), (byte)(U36ROMCount + 1)};
  bool ROMChanged = false;

  for (byte s = 0; s < VelikostPole(searchString); s++)
  {
    if (s == 2 && U36Empty) // prázdná patice U36 se nikdy nepřepíná // an empty U36 socket is never switched
    {
      continue;
    }

    DebugText("Hledam vyraz c. / I am looking for expression no. ");
    DebugText(String(s));
    DebugText(": ");
    DebugTextln(searchString[s]);

    byte vybrana = FindRomNumber(vstup, searchString[s]);

    DebugText("Selected ROM: ");
    DebugText(String(vybrana));
    DebugText(" ROM count: ");
    DebugText(String(maxRom[s]));
    DebugText(" Current ROM: ");
    DebugTextln(String(nova[s]));

    if (vybrana >= 1 && vybrana <= maxRom[s] && vybrana != nova[s]) // jen platné a změněné hodnoty // only valid and changed values
    {
      nova[s] = vybrana;
      ROMChanged = true;
    }
  }

  if (ROMChanged)
  {
    DebugTextln("ROM select changed, saving configuration.");
    ApplyKernelSelection(nova[0], nova[1], nova[2]); // uloží, resetuje, přepne a rozešle web klientům // saves, resets, switches and notifies web clients
  }
  else
  {
    DebugTextln("ROM select unchanged.");
  }
}

String swapCase(String text) // Funkce pro převod velkých písmen na malá a naopak // Function for converting uppercase letters to lowercase and vice versa
{
  String result = "";
  for (int i = 0; i < text.length(); i++)
  {
    char c = text.charAt(i);
    if (isupper(c))
    {
      result += (char)tolower(c);
    }
    else if (islower(c))
    {
      result += (char)toupper(c);
    }
    else
    {
      result += c; // čísla, mezery, interpunkce nechat beze změny
    }
  }
  DebugText("Switched text: ");
  DebugTextln(result);
  return result;
}
