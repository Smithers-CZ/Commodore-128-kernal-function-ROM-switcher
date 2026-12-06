#include <Arduino.h>
#include <File_handling.h>
#include <settings.h>
#include <vector>

byte U32ROMCount = 0; // počet ROM - 1!! // number of ROMs - 1!!
byte U35ROMCount = 0;
byte U36ROMCount = 0;
byte U32ROMSel = 1; // reálné číslo ROM // real number ROM
byte U35ROMSel = 1;
byte U36ROMSel = 1;
String U32ROMName[8]; // pole pro názvy ROM // ROM name array
String U35ROMName[4];
String U36ROMName[8];
bool U36Empty = false; // pokud nemáme v U36 EPROM, bude tato hodnota true // if we do not have EPROM in U36, this value will be true

// --------------------------------------------------------------------------
// Pomocné funkce sdílené všemi IOUxxConfig() a dalšími načítacími funkcemi.
// Helper functions shared by all IOUxxConfig() and other loading functions.
// --------------------------------------------------------------------------

// Načte všechny řádky souboru; při chybě volitelně zastaví běh přes ConfigError() // Reads all lines of a file; on error optionally stops execution via ConfigError()
static std::vector<String> ReadLines(const char *path, const char *errMsg, bool fatalIfMissing = true)
{
  std::vector<String> lines;
  File file = LittleFS.open(path, "r");
  if (!file)
  {
    DebugText("Soubor nenalezen / File not found: ");
    DebugTextln(errMsg);
    if (fatalIfMissing)
    {
      ConfigError(errMsg);
    }
    return lines;
  }
  while (file.available())
  {
    lines.push_back(file.readStringUntil('\n'));
  }
  file.close();

  // Soubor existuje, ale je prazdny (0 radku) - pro volajici kod je to stejny problem jako chybejici soubor (nasledny lines[0] by jinak spadl mimo rozsah).
  // The file exists but is empty (0 lines) - for the caller this is the same problem as a missing file (a later lines[0] would otherwise go out of range).
  if (lines.empty() && fatalIfMissing)
  {
    DebugText("Soubor je prazdny / File is empty: ");
    DebugTextln(errMsg);
    ConfigError(errMsg);
  }

  return lines;
}

// Ověří, že řetězec obsahuje jen tisknutelné ASCII znaky (32-126), které Commodore 128 umí zobrazit na obrazovce. 
// České diakritické znaky, UTF-8 vícebajtové znaky nebo řídicí znaky by se zobrazily jako náhodné PETSCII grafické symboly 
// nebo by rozbily textový protokol po sériové lince.
// Checks that a string contains only printable ASCII characters (32-126) that the Commodore 128 can display on screen. 
// Czech diacritics, multi-byte UTF-8 characters, or control characters would show up as random PETSCII graphics symbols 
// or could break the text-based serial protocol.
static bool IsDisplayableOnCommodore(const String &s)
{
  for (unsigned int i = 0; i < s.length(); i++)
  {
    char c = s.charAt(i);
    if (c < 32 || c > 126)
    {
      return false;
    }
  }
  return true;
}

// Naplní pole názvů ROM z načtených řádků, ořízne dlouhé názvy a zbytek dolní do "NONE" // Fills the ROM name array from the read lines, trims long names and fills the rest with "NONE"
static void LoadROMNames(String names[], byte arraySize, byte count, std::vector<String> &lines)
{
  // Soubor musi mit presne radek s poctem + 1 radek na kazdy nazev (index 1..count+1).
  // Min. radku -> indexovani lines[x + 1] nize by slo mimo rozsah vektoru -> pad.
  // Vic radku -> soubor neodpovida deklarovanemu poctu ROM (tichy, ale realny nesoulad konfigurace - nekdo pridal/smazal radek 
  // a zapomnel upravit cislo na prvnim radku), proto to hlasime take jako chybu, i kdyz by to samo o sobe nespadlo.
  // The file must have exactly the count line plus one line per name (index 1..count+1).
  // Too few lines -> indexing lines[x + 1] below would go out of the vector's range -> crash.
  // Too many lines -> the file doesn't match the declared ROM count (a silent but real config mismatch - someone added/removed 
  // a line and forgot to update the number on the first line), so we report it as an error too, even though it wouldn't crash by itself.
  if (lines.size() != (size_t)count + 2)
  {
    ConfigError("Pocet radku v konfiguracnim souboru neodpovida udanemu poctu ROM! / The number of lines in the config file does not match the stated ROM count!");
    return; // sem se nedostaneme, ConfigError() se nikdy nevraci // unreachable, ConfigError() never returns
  }

  for (uint8_t x = 0; x <= count; x++)
  {
    names[x] = removeNewline(lines[x + 1]);
    if (names[x].length() > 26)
    {
      names[x] = names[x].substring(0, 26);
    }
    if (names[x].length() == 0)
    {
      ConfigError("Chybi nazev ROM! / ROM name missing!");
    }
    if (!IsDisplayableOnCommodore(names[x]))
    {
      ConfigError("Nazev ROM obsahuje znak, ktery C128 neumi zobrazit! / ROM name contains a character the C128 cannot display!");
    }
  }
  for (uint8_t x = count + 1; x < arraySize; x++)
  {
    names[x] = "NONE";
  }
}

// Přísně načte počet ROM z prvního řádku: jen 1-2 číslice, jinak -1 (text typu "abc" se už netváří jako 0 = prázdná patice).
// Strictly parses the ROM count from the first line: only 1-2 digits, otherwise -1 (text like "abc" no longer passes as 0 = empty socket).
static int ParseROMCount(String line)
{
  line.trim();
  if (line.length() == 0 || line.length() > 2)
  {
    return -1;
  }
  for (unsigned int i = 0; i < line.length(); i++)
  {
    if (!isDigit(line.charAt(i)))
    {
      return -1;
    }
  }
  return (int)line.toInt();
}

// Načte vybrané číslo ROM ze stavového souboru a ověří platný rozsah // Loads the selected ROM number from the state file and validates the range
static byte LoadROMSelection(const char *path, const char *errMsg, byte count)
{
  std::vector<String> lines = ReadLines(path, errMsg);
  if (lines.empty())
  {
    return 1;
  }
  long sel = lines[0].toInt(); // long, aby se velké číslo neoříznulo do byte na platnou hodnotu // long, so a large number isn't truncated into a valid byte value
  if (sel < 1 || sel > count + 1)
  {
    sel = 1;
  }
  return (byte)sel;
}

// Uloží jednu hodnotu (vybraný kernel) do souboru // Saves a single value (selected kernel) to a file
static void SaveValue(const char *path, byte value, const char *label)
{
  File file = LittleFS.open(path, "w");
  if (!file)
  {
    DebugText("Failed to open for writing: ");
    DebugTextln(path);
    return;
  }
  if (file.print(value))
  {
    DebugText(label);
    DebugTextln(" zapsan. / written.");
  }
  else
  {
    DebugText("Chyba pri zapisu / Error writing: ");
    DebugTextln(path);
  }
  file.close();
}

void InitFilesystem() // inicializace souborového systému a načtení hodnot ze souborů // file system initialization and reading values from files
{
  if (!LittleFS.begin())
  {
    DebugTextln("Chyba pri inicializaci LittleFS! / Error mounting LittleFS!");
    ConfigError("Error mounting LittleFS!");
  }
  else
  {
    DebugTextln("LittleFS OK");
  }
  IOU32Config();
  IOU35Config();
  IOU36Config();
  DeviceConfig();
  DebugTextln("006 Konfigurace IO nactena! / IO configuration loaded!");
}

void ReadWiFiConfig() // načtení parametrů pro WiFi ze souboru // loading WiFi parameters from a file
{
  // WiFi NENÍ kritická pro chod Commodoru - chyba v souborech už nezastaví celý přepínač (ConfigError), jen se použije záloha.
  // WiFi is NOT critical for running the Commodore - an error in the files no longer halts the whole switcher (ConfigError), a fallback is used instead.

  // --- klient (připojení k domácí síti) // client (connecting to the home network) ---
  Client_SSID = "";
  Password_SSID = "";
  std::vector<String> v = ReadLines("/wifi.txt", "WiFi data not found!", false);
  if (v.size() >= 2)
  {
    Client_SSID = removeNewline(v[0]);
    Password_SSID = removeNewline(v[1]);
    DebugTextln(Client_SSID); // heslo se záměrně nevypisuje // the password is intentionally not printed
  }
  else
  {
    DebugTextln("wifi.txt chybi nebo ma mene nez 2 radky - pripojeni klienta se preskoci / wifi.txt is missing or has fewer than 2 lines - client connection is skipped");
  }

  // --- přístupový bod // access point ---
  AP_SSID = "";
  Password_AP = "";
  std::vector<String> q = ReadLines("/wifi_AP.txt", "WiFi_AP data not found!", false);
  if (q.size() >= 2)
  {
    AP_SSID = removeNewline(q[0]);
    Password_AP = removeNewline(q[1]);
  }
  // SSID 1-32 znaků, heslo WPA2 8-63 znaků, jinak softAP() selže // SSID 1-32 characters, WPA2 password 8-63 characters, otherwise softAP() fails
  if (AP_SSID.length() < 1 || AP_SSID.length() > 32 || Password_AP.length() < 8 || Password_AP.length() > 63)
  {
    DebugTextln("wifi_AP.txt je neplatny (SSID 1-32 znaku, heslo 8-63 znaku) - pouzije se vychozi AP / wifi_AP.txt is invalid (SSID 1-32 characters, password 8-63 characters) - the default AP is used");
    AP_SSID = DEFAULT_AP_SSID;
    Password_AP = DEFAULT_AP_PASSWORD;
  }
  DebugTextln("008 Read WiFi Config");
}

void IOU32Config() // načtení konfigurace pro U32 (C64 Kernel) // loading configuration for U32 (C64 Kernel)
{
  DebugTextln("IOU32Config");
  std::vector<String> lines = ReadLines("/U32ROM.txt", "U32 ROM names not found!");

  int n32 = ParseROMCount(lines[0]);
  if (n32 < 1 || n32 > 8)
  {
    ConfigError("U32ROMCount Error");
  }
  U32ROMCount = n32 - 1;
  LoadROMNames(U32ROMName, 8, U32ROMCount, lines);

  U32ROMSel = LoadROMSelection("/U32stav.txt", "U32 ROM state not found!", U32ROMCount);
  DebugTextln("U32 ROM kernel selected");
}

void IOU35Config() // načtení konfigurace pro U35 (C128 Kernel) // loading configuration for U35 (C128 Kernel)
{
  DebugTextln("IOU35Config");
  std::vector<String> lines = ReadLines("/U35ROM.txt", "U35 ROM names not found!");

  int n35 = ParseROMCount(lines[0]);
  if (n35 < 1 || n35 > 4)
  {
    ConfigError("U35ROMCount Error");
  }
  U35ROMCount = n35 - 1;
  LoadROMNames(U35ROMName, 4, U35ROMCount, lines); 
  U35ROMSel = LoadROMSelection("/U35stav.txt", "U35 ROM state not found!", U35ROMCount);
  DebugTextln("U35 ROM kernel selected");
}

void IOU36Config() // načtení konfigurace pro U36 (Function ROM) // loading configuration for U36 (Function ROM)
{
  DebugTextln("IOU36Config");
  std::vector<String> lines = ReadLines("/U36ROM.txt", "U36 ROM names not found!");

  // první řádek: 0 = patice U36 je prázdná, 1-8 = počet ROM, cokoli jiného = chyba
  // first line: 0 = the U36 socket is empty, 1-8 = number of ROMs, anything else = error
  int n36 = ParseROMCount(lines[0]);
  if (n36 < 0 || n36 > 8)
  {
    ConfigError("U36ROMCount Error");
  }
  U36Empty = (n36 == 0);
  U36ROMCount = U36Empty ? 0 : (byte)(n36 - 1);
  DebugText("U36ROMCount: ");
  DebugTextln(String(U36ROMCount));

  if (U36Empty)
  {
    DebugTextln("Patice pro U36 je prázdná / The socket for U36 is empty.");
  }

  if (!U36Empty)
  {
    LoadROMNames(U36ROMName, 8, U36ROMCount, lines);
  }
  else
  {
    for (uint8_t x = 0; x < 8; x++)
    {
      U36ROMName[x] = "NONE";
    }
  }

  U36ROMSel = LoadROMSelection("/U36stav.txt", "U36 ROM state not found!", U36ROMCount);
  DebugTextln("U36 ROM kernel selected");

  if (U36Empty)
  {
    U36ROMSel = 8; // LED pro U36 bude černá (nebude svítit) // The LED for U36 will be black (not lit).
  }
}

void saveIOconfig() // uložení čísel zvolených kernelů do konfiguračních souborů // saving the numbers of selected kernels in configuration files
{
  DebugTextln("Save config");
  SaveValue("/U32stav.txt", U32ROMSel, "Stav U32");
  SaveValue("/U35stav.txt", U35ROMSel, "Stav U35");
  SaveValue("/U36stav.txt", U36ROMSel, "Stav U36");
}

String removeNewline(String input) // odstranění znaků pro nový řádek // removing newline characters
{
  String output = "";
  for (unsigned int i = 0; i < input.length(); i++)
  {
    char c = input.charAt(i);
    if ((c != '\n') && (c != '\r') && (c != '\0') && (c != 13) && (c != 0))
    {
      output += c;
    }
  }
  return output;
}

void DeviceConfig() // kontrola čísla interního zařízení, zda-li není v konfliktu // checking the internal device number for conflicts
{
  byte RestrictedDevice[] = {0, 1, 2, 4, 8, 9, 10, 11};

  DebugTextln("DeviceConfig");
  std::vector<String> lines = ReadLines("/devicenr.txt", "Device number not found!", true);
  if (lines.empty())
  {
    return;
  }

  long dn = lines[0].toInt();
  if (dn < 1 || dn > 30) // povolený rozsah 1-30 (zakázané hodnoty hlídá RestrictedDevice); toInt() bez kontroly by se oříznulo do byte // allowed range 1-30 (forbidden values are checked via RestrictedDevice); an unchecked toInt() would be truncated into a byte
  {
    ConfigError("Device number out of range (1-30)!");
  }
  DEVICE_NUMBER = (byte)dn;
  DebugText("Cislo zarizeni/Device ID: ");
  DebugTextln(String(DEVICE_NUMBER));
  for (byte r = 0; r < VelikostPole(RestrictedDevice); r++)
  {
    if (DEVICE_NUMBER == RestrictedDevice[r])
    {
      DebugTextln("Zadane cislo zarizeni bude v konfliktu s jinym zarizenim! / The entered device number will conflict with another device!");
      DebugText("ID zarizeni / Device ID: ");
      DebugTextln(String(RestrictedDevice[r]));
      ConfigError("Device number in conflict!");
    }
  }
}
