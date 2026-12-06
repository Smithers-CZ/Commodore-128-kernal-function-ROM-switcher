# Přepínač kernelů pro C128 = U32 (C64 kernel), U35 (C128 kernel) a U36 (funkční ROM – volitelně)  

Česká verze následuje / Czech version follows 
Webovou stránku s projektem naleznete [zde](http://c128rs.eschranka.cz)

![LED indikace v akci](<pictures/Test LED board.jpg>)

## Popis
Při procházení internetu jsem nalezl přepínače pro kernely a funkční ROM, ale buď to bylo jen pro kernely, nebo jen pro funkční ROM. Většinou se jednalo o přepínače ovládané z klávesnice s velkým množstvím vodičů uvnitř počítače.
Potřeboval jsem něco, co půjde ovládat jednoduše příkazy z klávesnice, nebo přes webové rozhraní. Děsila mě představa velkého množství vodičů (a tím pádem potenciálních problémů) uvnitř počítače. Proto jsem se rozhodl, že si postavím vlastní přepínač kernelů.
Začal jsem realizovat svoji představu a sepsal jsem si požadavky na ovládání:
- ovládání z klávesnice nějakým příkazem
- ovládání přes webové rozhraní
- minimum vodičů uvnitř počítače
- co nejmenší dopad na vnější vzhled počítače  

![Ověřování nápadu na breadboardu](<pictures/Prototyping on breadboard.jpg>)  
*Ověřování nápadu na breadboardu*

Nakonec se mi podařilo vytvořit řídicí desku, která je s počítačem spojena pouze přes patice IO, které jsou na desce vhodně umístěné u sebe. Pro indikaci stavu jsem navrhl druhou desku, která je s řídicí deskou spojena čtyřmi vodiči. Veškerá komunikace s počítačem probíhá pouze pomocí signálů na řídicí desce, s pomocí vhodných propojení IO. Použití řídicí desky neovlivní žádnou obvyklou funkci počítače. Funguje s jakýmikoli kernely (včetně JiffyDOS atp.) a funkčními ROM, a to jak v módu C128, tak C64. Napájení přepínače je zajištěno z počítače přes patice IO. A jak to celé funguje? Zde je popis jednotlivých částí:

> ### **Software**

Po zapnutí Commodoru proběhne následující:
* Přepínač přidrží RESET na Commodoru
* Proběhne sekvence zelená – červená – modrá na všech LED
* Při připojování k WiFi běží modré „běžící světlo“. IP adresa se nastaví podle DHCP.
* Při neúspěšném připojení (po 10 pokusech po 1 s) se pokračuje bez zeleného probliknutí a přepínač bude fungovat jen přes AP (viz Poznámka 2).
* Po připojení k WiFi se všechny LED krátce rozsvítí zeleně, potom se zobrazí barvy zvolených ROM.
* Při chybě blikají červeně všechny tři diody současně (viz Poznámka 1).

#### Obslužný program v ESP32
Uvedený software je vytvořen v [PlatformIO](https://platformio.org/). Měl by fungovat i v jiných IDE pro vývojové platformy, do kterých si musíte doinstalovat potřebné knihovny. PlatformIO si potřebné knihovny stáhne sám z repozitáře, kromě knihovny [IECDevice](https://github.com/dhansel/IECDevice), ale pokud máte nainstalovaný program [Git](https://git-scm.com/install/windows), tak se stáhne i tato. Pokud upřednostňujete jiný IDE software, budete potřebovat ještě tyto knihovny: [AsyncTCP](https://github.com/esphome/AsyncTCP), [ESP Async Web Server](https://github.com/esphome/ESPAsyncWebServer), [Arduino Json](https://github.com/bblanchon/ArduinoJson), [Adafruit MCP23017 Arduino Library](https://github.com/adafruit/adafruit-mcp23017-arduino-library) a již dříve uvedenou [IECDevice](https://github.com/dhansel/IECDevice).  

Před kompilací a nahráním do ESP32 je potřeba změnit hodnoty v jednotlivých konfiguračních souborech ve složce „data“. Po změně hodnot je potřeba nejdříve nahrát konfigurační soubory do vnitřní flash paměti ESP32 pomocí souborového systému LittleFS, společně se soubory pro webové rozhraní (ve složce `/data/www/`).  
Poté nahrajte hlavní program do ESP32. Pokud pořadí obrátíte, nic se nestane, akorát se program okamžitě zastaví a Commodore zůstane v trvalém resetu.
Názvy konfiguračních souborů jsou pevně dané a nelze je měnit (pokud tedy nezměníte tyto názvy i v samotném programu)!  
Nastavené hodnoty (zvolené kernely a ROM) se uchovávají i po vypnutí počítače, takže při dalším spuštění zůstane C128 v poslední zvolené konfiguraci.

Standardně je program nastavený bez režimu ladění (na sériovém výstupu z ESP32 se neobjeví žádná data informující o průběhu programu). Pokud program z nějakého důvodu nefunguje a jsou potřeba diagnostická data z běhu programu, je potřeba v souboru „settings.h“ odkomentovat řádek 44 (DebugON).

| Konfigurační soubor (název) | popis |
| ------------------ | -------------------------------------------------------- |
| devicenr.txt | V tomto souboru je číslo zařízení (DEVICE ID) pro změnu kernelů pomocí příkazu LOAD. V souboru je nastavena výchozí hodnota na 12. Kromě zakázaných hodnot platí rozsah 1–30, jinak dojde k chybě |
| U32ROM.txt, U35ROM.txt | Počet a názvy kernelů.<br>  ***Struktura souboru:***<br> Počet kernelů <br>  Jednotlivé názvy kernelů (viz pravidla níže) | 
| U36ROM.txt | Počet a názvy funkčních ROM. Pokud nebudete U36 využívat, napište do souboru místo počtu ROM 0 (osazení patice nelze žádným způsobem detekovat, proto je tento zápis nutný). <br> ***Struktura souboru:***<br> Počet funkčních ROM<br>  Názvy funkčních ROM (viz pravidla níže) | 
| U32stav.txt, U35stav.txt, U36stav.txt | Soubory obsahují pouze číslo kernelu nebo ROM, které se spustí jako první (po každém uploadu LittleFS do ESP32). Pokud bude hodnota mimo rozsah, nastaví se hodnota na 1. |  
| wifi.txt | Parametry pro připojení k WiFi <br>  ***Struktura souboru:***<br> Název WiFi (SSID)<br> Heslo k této WiFi |
| wifi_AP.txt | Parametry pro vytvoření WiFi přístupového bodu (AP)<br>  ***Struktura souboru:***<br> Název AP (SSID) 1–32 znaků (výchozí je „Commodore 128“) <br> Heslo k této WiFi – 8–63 znaků (výchozí je „Commodore“) |
| switcher_control.prg | Program Switcher control v BASIC 7.0 pro nahrání programu přímo z ESP32. Název souboru je pevně daný, maximální velikost je 48 kB. Pokud soubor chybí (nebo nebyl nahrán do LittleFS), vypíše příkaz `LOAD"*", ID` hlášení `?FILE NOT FOUND ERROR.` |  

**Pravidla pro U32ROM.txt, U35ROM.txt, U36ROM.txt:** 
Počet kernelů je 1–8 u U32 a 1–4 u U35, u U36 je to 0–8. Soubor musí mít přesně jeden řádek s počtem a jeden řádek na každý název, jinak jde o chybný konfigurační soubor. Názvy smějí obsahovat jen tisknutelné ASCII znaky (32–126), tedy bez diakritiky, jinak je to chyba. Delší název se ořízne na 26 znaků.

> **Poznámka 1:** Soubory wifi.txt a wifi_AP.txt nejsou kritické. Pokud chybí nebo jsou neplatné, přepínač pokračuje dál: bez wifi.txt se nepřipojí k WiFi (viz Poznámka 2) a při špatném wifi_AP.txt použije výchozí název AP a heslo. 
> Při jakékoli jiné chybě (v konfiguraci, v softwaru nebo při chybějícím hardwaru) přepínač zastaví činnost a drží Commodore v trvalém resetu; LED diody přitom blikají červeně. <br> Možné chyby v konfiguraci (pro zjištění problému zapněte DebugON a chybu vyčtěte z logu z ESP32):  
> 1. Chyba DEVICE ID (zakázány jsou tyto ID: 0, 1, 2, 4, 8, 9, 10, 11)  
> 2. Chybějící (nenalezené) nebo prázdné konfigurační soubory: devicenr.txt, soubory s ROM a stavové soubory 
> 3. Špatný počet řádků v konfiguračních souborech pro ROM, neplatné znaky v názvu ROM, prázdný soubor, chyba při připojení LittleFS
> 4. Nenalezený obvod MCP23017 (na řídicí desce nebo na desce LED indikace)
> 

> 
> Pokud bude v konfiguračních souborech méně ROM, než je maximum (např. jen 4 pro U36), nevyužité pozice budou mít automaticky název „NONE“ a nelze je zvolit. 

> **Poznámka 2:** Pokud se přepínač nemůže připojit k WiFi uložené v souboru wifi.txt, nebo tento soubor chybí, bude ovládání přes webové rozhraní fungovat jen přes AP. Výchozí IP adresa pro AP je 10.10.10.10. Pokud ji chcete změnit, v src/settings.cpp upravte řádky 4 až 8 (pouze v případě, pokud dochází ke konfliktu s jinými WiFi sítěmi).

> **POZOR!** Nelze provozovat přepínač bez desky indikace (chybějící obvod MCP23017 je chyba, která přepínač zastaví – viz Poznámka 1)! Pokud byste i přes to nepotřebovali indikaci, je potřeba změnit řídicí software přepínače.  

===============================
### Kompilace v Arduino IDE
===============================  
Složka Switcher obsahuje stejný program upravený tak, aby šel přeložit i v Arduino IDE 2.x.

#### Co je ve složce

Složka `Switcher/` obsahuje:

- `Switcher.ino` – prázdná „kotva“ projektu (Arduino IDE vyžaduje `.ino` se stejným názvem, jako má složka). `setup()` a `loop()` jsou dál v `main.cpp`.
- všechny soubory `.cpp` a `.h` z `src/`, položené přímo ve složce (bez podsložky `src/`).

Složka `data/` v balíčku **není**. Zkopíruj ji z projektu pro PlatformIO (viz krok 4).

#### 1. Arduino IDE a podpora ESP32

1. Nainstaluj Arduino IDE 2.x.
2. `File → Preferences → Additional boards manager URLs` vlož:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. `Tools → Board → Boards Manager`, vyhledej **esp32 by Espressif Systems** a nainstaluj. PlatformIO bere nejnovější jádro, proto doporučuji aktuální stabilní verzi řady 3.x. Pokud by se objevily chyby v knihovnách `AsyncTCP` nebo `ESPAsyncWebServer`, zkus starší jádro 2.0.17.

#### 2. Knihovny

Ve `Sketch → Include Library → Manage Libraries` nainstaluj:

- **ArduinoJson** (autor Benoit Blanchon), verze 7.x
- **Adafruit MCP23017 Arduino Library** (nainstaluje i závislost Adafruit BusIO)

Další tři knihovny nejsou ve Správci knihoven ve správné verzi. Na GitHubu u každé zvol `Code → Download ZIP` a nainstaluj přes `Sketch → Include Library → Add .ZIP Library…`:

- https://github.com/esphome/AsyncTCP
- https://github.com/esphome/ESPAsyncWebServer
- https://github.com/dhansel/IECDevice

AsyncTCP a ESPAsyncWebServer jsou od ESPHome, stejné jako v `platformio.ini`. Neinstaluj vedle nich jiné knihovny se stejným názvem (např. verzi od „ESP32Async“), jinak se objeví hlášení o více knihovnách a může dojít ke konfliktu.

#### 3. Složka s programem

1. Zkopíruj složku `Switcher/` z balíčku do složky pro skici Arduino IDE (např. `Documents/Arduino/`).
2. Otevři `Switcher/Switcher.ino`. V IDE se objeví všechny soubory jako záložky.

#### 4. Složka data

Zkopíruj celou složku `data/` ze svého projektu do `Switcher/data/`. Musí v ní být konfigurační soubory (`devicenr.txt`, `U32ROM.txt`, `U35ROM.txt`, `U36ROM.txt`, soubory `*stav.txt`, `wifi.txt`, `wifi_AP.txt`), složka `www/` a `switcher_control.prg`.

#### 5. Nastavení desky

V menu `Tools` nastav:

- **Board:** ESP32 Arduino → *ESP32 Dev Module*
- **Partition Scheme:** *Default 4MB with spiffs* (stejný oddíl používá i LittleFS)
- **Upload Speed:** 921600 (při problémech 115200)
- **Port:** port, na kterém je ESP32 připojené

#### 6. Překlad a nahrání programu

1. Tlačítko **Verify** (zatržítko) přeloží program a ukáže případné chyby.
2. Tlačítko **Upload** (šipka) program nahraje do ESP32. U některých desek je nutné při zahájení nahrávání podržet tlačítko BOOT.

#### 7. Nahrání složky data (LittleFS)

Samotné nahrání programu složku `data/` nenahraje. Arduino IDE 2.x to umí jen přes doplněk:

1. Stáhni doplněk **arduino-littlefs-upload** (autor earlephilhower, github.com/earlephilhower/arduino-littlefs-upload), soubor `.vsix`.
2. Zkopíruj ho do složky `~/.arduinoIDE/plugins/` (ve Windows `C:\Users\<jméno>\.arduinoIDE\plugins\`) a restartuj IDE.
3. Zavři Serial Monitor (jinak je port obsazený).
4. Stiskni `Ctrl+Shift+P` a spusť příkaz **Upload LittleFS to Pico/ESP8266/ESP32**.

Nahrání přepíše celý souborový systém, tedy i soubory `U32stav.txt`, `U35stav.txt` a `U36stav.txt` s posledním výběrem kernelů. Po každé změně souboru ve složce `data/` (včetně nového `switcher_control.prg`) je potřeba nahrát LittleFS znovu.

#### 8. Ladění

- **Serial Monitor:** `Tools → Serial Monitor`, rychlost **115200 baud**.
- Diagnostické texty se vypisují jen pokud je v `settings.h` odkomentované `#define DebugON`.
- Po spuštění by se měla objevit hlášení o načtení konfigurace a o připojení k WiFi. Červené blikání LED znamená chybu v konfiguraci. Podrobnosti jsou v popisu zařízení.

#### Časté problémy v Arduino IDE

| Chyba | Možná příčina |
|---|---|
| `fatal error: settings.h: No such file` | Soubory `.cpp` a `.h` nejsou přímo ve složce `Switcher/`, nebo je v nich ještě původní `<settings.h>` |
| `fatal error: ESPAsyncWebServer.h` nebo `AsyncTCP.h` | Nenainstalované ZIP knihovny z kroku 2 |
| `Multiple libraries were found for "AsyncTCP.h"` | Jsou nainstalované dvě různé AsyncTCP, ponech jen tu od ESPHome |
| `IECDevice.h: No such file` | Nenainstalovaná knihovna IECDevice |
| Chyby uvnitř `AsyncTCP` nebo `ESPAsyncWebServer` | Neshoda s verzí jádra ESP32, zkus jádro 2.0.17 (nebo naopak 3.x) |
| Červené blikání LED po startu | Chybí nebo je neplatný konfigurační soubor ve `data/`, nebo se LittleFS nenahrál |  

===============================


> #### **OVLÁDÁNÍ SWITCHERU:**

##### Ovládání z Commodoru  
Kernely je možné měnit přímo z Commodoru pomocí příkazu LOAD nebo DLOAD (nevýhodou je ovšem to, že je potřeba si napsat nebo pamatovat pozice jednotlivých kernelů pro každou EPROM), nebo programem SWITCHER CONTROL, který přepíná i kernely.  

Změna kernelů a funkčních ROM pomocí příkazu LOAD nebo DLOAD:  

*Syntaxe:*  
```
LOAD "U32#XU35#XU36#X", ID
LOAD "U32#XU35#X", ID
LOAD "U32#X", ID
LOAD "U35#X", ID
LOAD "U36#X", ID

DLOAD "U32#XU35#XU36#X", D0,UID
DLOAD "U32#XU35#X", D0,UID
DLOAD "U32#X", D0,UID
DLOAD "U35#X", D0,UID
DLOAD "U36#X", D0,UID
```

Klíčové výrazy jsou **U32#X, U35#X, U36#X,** kde X udává číslo ROM, do které se má příslušná EPROM přepnout. ID je číslo zadané v konfiguračním souboru devicenr.txt. Pokud jsou tato čísla mimo limit uvedený v konfiguračním souboru, nedojde k žádné změně. Nezáleží na pořadí přepínačů, ani na správnosti zadávaného textu, pokud se nenajde klíčový výraz, nic se nestane.  

Číslo ROM je jedna číslice (1–8) bezprostředně za znakem #. Příkaz se vyhodnotí asi 1 s poté, co na sběrnici IEC dorazí poslední znak, takže se kernely přepnou (a Commodore resetuje) s krátkým zpožděním. Příkaz může mít nejvýše 64 znaků, zbytek se zahodí. Pokud není osazena funkční ROM U36 (počet ROM v U36ROM.txt je 0), je výraz U36#X ignorován.  

Příklad: ```LOAD "JER**U32#3**GR**U36#5**", 12```  
Jedná se o korektní výraz, U32 se přepne na kernel č. 3 a U36 na funkční ROM č. 5  
Po ```LOAD "U32#…", ID``` C128 vždy vypíše ?FILE NOT FOUND ERROR, ať už přepínač rozpoznal odeslaná data, nebo ne, nejde tedy o chybu v softwaru. Stejně to funguje i s příkazem ```DLOAD```.


**Poznámka:** Pokud se jakýmkoli způsobem změní jeden z kernelů nebo funkční ROM, provede se okamžitý RESET! Při shodných číslech ROM se počítač neresetuje.

##### Změna kernelů pomocí programu a webového rozhraní  

Pro získání IP adres slouží program „SWITCHER CONTROL.PRG“ napsaný v BASIC 7.0 a lze ho tedy použít jen v módu C128, a to jak v módu pro 40 sloupců, tak i v módu pro 80 sloupců - i když zde s omezením barev. Program lze nahrát do počítače několika způsoby:
* program nahraný z obrazu disku *switch.D64*
* příkazem ```LOAD"*", ID``` nebo ```LOAD"SWITCHER CONTROL", ID``` přímo z přepínače 
* příkazem ```DLOAD"*", D0,UID``` nebo ```DLOAD"SWITCHER CONTROL", D0,UID``` přímo z přepínače 
* název lze zkrátit hvězdičkou (např. ```LOAD"SWITCHER*", ID```), znak ? zastupuje jeden libovolný znak a lze použít i předponu „0:“ (např. ```LOAD"0:*", ID```)

Příkaz ```LOAD"$", ID``` a následný ```LIST``` nebo ```DIRECTORY D0,UID``` nevypíše obsah LittleFS, zařízení pošle falešný adresář, který ukáže ```"DIRECTORY LISTING IS NOT SUPPORTED"```. Platí i pro jakýkoli název začínající "\$".   

Program „SWITCHER CONTROL.PRG“ komunikuje přes User port. User port je ovládán přes optočleny, které fungují zároveň jako převodník úrovní. Program načítá z přepínače IP adresy, aktuální čísla ROM, jejich názvy a device ID. Pokud se přepínač nepřipojil k WiFi routeru a nemá od něj IP adresu, bude u IP napsáno "Not connected!". 
V pull-down menu jsou zobrazeny aktuálně zvolené ROM, které lze pomocí šipek a klávesy Return dále měnit pomocí dalšího pull-down menu. Čtvereček zobrazuje barvu, která odpovídá jednotlivým kernelům nebo ROM v přepínači (včetně barvy stavových LED). Pokud není osazena funkční ROM U36, nabízí menu jen U32 a U35. 
Poslední položkou v menu je „Confirm selected choice“. Zvolená čísla se po potvrzení pošlou do switcheru a ten zjistí, zda došlo ke změně. Program poté zobrazí jednu ze zpráv:
* čísla se neliší od aktuálních: NOTHING CHANGED - NO RESET IS NEEDED (nic se nestane),
* switcher čísla odmítl (jsou mimo rozsah): hlášení o odmítnutí,
* čísla se liší: upozornění na okamžitý reset a dotaz na potvrzení. Po stisku Y se ROM přepnou a Commodore se resetuje.

V prvních dvou případech program po stisku libovolné klávesy skončí. Pokud switcher po dobu asi 10 s nepošle ani jeden znak, program vypíše TIMEOUT - NO DATA FROM THE SWITCHER, doporučí zkontrolovat ladicí výpis na switcheru (viz DebugON) a skončí. Doba čekání je v proměnné TJ na řádku 645 programu (600 = 10 s při 60 Hz, 500 = 10 s při 50 Hz).  

![Nahrání programu Switcher Control](pictures/screen1.png)  
*Nahrání programu Switcher Control z přepínače - příkaz*  

![Nahrávání programu Switcher Control z přepínače](pictures/screen2.png)  
*Nahrávání programu Switcher Control z přepínače*  

![Start programu Switcher Control – načítají se data z přepínače](pictures/screen3.png)  
*Start programu Switcher Control – načítají se data z přepínače*  

![Hlavní menu – zobrazení aktuálních kernelů a ROM](pictures/screen4.png)  
*Hlavní menu – zobrazení aktuálních kernelů a ROM (příklad)*

![Výběr kernelů pro mód C64 (příklad)](pictures/screen5.png)  
*Výběr kernelů pro mód C64 (příklad)*

![Výběr kernelů pro mód C128 (příklad)](pictures/screen6.png)  
*Výběr kernelů pro mód C128 (příklad)*

![Výběr funkčních ROM (příklad)](pictures/screen7.png)  
*Výběr funkčních ROM (příklad)*  

![Zapsání vybraných ROM do přepínače](pictures/screen8.png)  
*Zapsání vybraných ROM do přepínače*

![Upozornění na reset počítače](pictures/screen9.png)  
*Upozornění na reset počítače*

Kernely lze měnit také pomocí jednoduchého webového rozhraní na PC nebo chytrém telefonu (klidně i současně). Na jediné obrazovce se objeví obrázek desky, kde jsou IO zabarveny odstínem podle zvoleného kernelu (barvy jsou stejné jak na RGB LED v Commodoru, tak i na webovém rozhraní). 
Pokud je v U36ROM.txt počet ROM nastaven na 0, bude U36 na obrázku desky přeškrtnutá a nebude možno zvolit žádnou ROM (tlačítka budou neaktivní). Třetí RGB LED určená pro hodnotu ROM nebude svítit (jako by byl vybrán kernel č. 8). 
Po výběru ROM je třeba stisknout tlačítko **OK**. Teprve potom se kernely přepnou a resetuje se počítač.  

Do adresního řádku prohlížeče zadejte IP adresu přepínače (zobrazí ji program SWITCHER CONTROL nebo ESP32 v serial monitoru při zapnutí DebugON). Při zadání neexistující stránky se zobrazí chybová stránka 404 ve stylu Commodore.  
Webové rozhraní funguje v asynchronním režimu, takže se změna zobrazí na všech připojených zařízeních bez nutnosti ručního obnovení. 

![Webové rozhraní](<pictures/web main screen.png>)  
*Webové rozhraní z prohlížeče na PC*  

![Webové rozhraní](<pictures/Phone connected via AP.jpg>)  
*Webové rozhraní na mobilním telefonu připojeném přes AP.*

![Webové rozhraní](<pictures/Phone connected via network.jpg>)  
*Webové rozhraní na mobilním telefonu připojeném přes lokální síť.*

##### Komunikace přes User port *(pro vývojáře)*
Program SWITCHER CONTROL komunikuje sériově rychlostí 1200 baud. Počítač pošle řádek `REQUEST <příkaz>` a potom opakovaně řádek `RTS`. Na každé `RTS` odpoví switcher jednou hodnotou zakončenou znakem CR (když je fronta prázdná, pošle jen CR). Texty se posílají s prohozenou velikostí písmen, aby se na Commodoru zobrazily správně.

| Příkaz | Odpověď |
| ------ | ------- |
| IP | IP adresa přidělená routerem, nebo „Not connected!“ |
| AP | IP adresa přístupového bodu |
| NR | tři hodnoty: aktuální čísla ROM pro U32, U35 a U36 |
| U32<br>U35<br>U36 | počet ROM a potom jejich názvy (u prázdné U36 jen 0) |
| ID | číslo zařízení |
| SET u32 u35 u36 | jen zkontroluje a zapamatuje čísla, nic nepřepíná: 0 = beze změny, 1 = změna (reset provede až GO), 2 = neplatná čísla |
| GO | provede zapamatované přepnutí: 1 = přepnu a resetuji (až po odeslání odpovědi), 0 = už není co měnit, 2 = nejdřív musí přijít SET |

### Naprogramování E(E)PROM  
Naprogramování EPROM, nebo lépe EEPROM, záleží čistě na vašich potřebách. Lze nalézt spoustu kernelů pro mód C64, pouze několik pro C128 a dostatek souborů pro funkční ROM. Kernely pro C64 a C128 lze nalézt např. na [myoldcomputer.nl](https://myoldcomputer.nl/technical-info/commodore-8-bit-roms/computer-roms/) nebo na [mhv.bplaced.net](http://mhv.bplaced.net/cbmroms/cbmroms.php). JiffyDOS lze zakoupit nejlépe na [Go4Retro](https://store.go4retro.com/products/JiffyDOS-128DCR-ROM-Overlay-Image-Set.html). Pro ověření jakýchkoli ROM pro C128 pro oba módy doporučuji emulátor [VICE](https://vice-emu.sourceforge.io/), který obsahuje i fungující tovární kernely a lze vyzkoušet funkčnost stažených kernelů.  
Pro funkční ROM v patici U36 lze nalézt nějaké ROM na [Zimmers.net](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c128/other/index.html). Pokud byste chtěli mít přístup k nějakým vlastním programům hned po spuštění, lze pro vytvoření vlastní funkční ROM využít program [StartApps](https://pastbytes.com/startapps/). Upravit a zkompilovat to pro vlastní programy není složité. Můžete také využít již hotové StartApps ROM, které naleznete na webu. Pokud se rozhodnete pro vlastní programy, mějte na paměti, že se všechny musejí vejít do 32 kB včetně obslužného programu.  
Doporučuji každou StartApps ROM vyzkoušet v emulátoru (VICE).

#### *Struktura kernelů pro C64:*
Každý slot je složený z kernelu pro BASIC (8 kB) a dalšího kernelu (např. JiffyDOS) (8 kB), takže jeden slot má 16 kB. Všechny zvolené kernely je potřeba spojit do jednoho *.bin souboru (lze použít např. [BIN Wizard](https://github.com/r1me/BINWizard)) a poté naprogramovat do E(E)PROM. Zvolil jsem EEPROM pro snadnější změnu kernelů (pokud bude potřeba).

<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>č. kernelu</th><th>BIN</th><th>velikost (kB)</th></tr>
  </thead>
  <tbody>
    <tr><td rowspan="2" style="text-align: center;">1</td><td>C64 BASIC (901226-01)</td><td  style="text-align: center;">8</td></tr>
    <tr><td>C64 kernel (901227-03)</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2"  style="text-align: center;">2</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 2</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2"  style="text-align: center;">3</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 3</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2" style="text-align: center;">4</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 4</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2" style="text-align: center;">5</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 5</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2" style="text-align: center;">6</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 6</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2" style="text-align: center;">7</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 7</td><td style="text-align: center;">8</td></tr>
    <tr><td rowspan="2" style="text-align: center;">8</td><td>C64 BASIC (901226-01)</td><td style="text-align: center;">8</td></tr>
    <tr><td>kernel 8</td><td style="text-align: center;">8</td></tr>
  </tbody>
</table>

#### *Struktura kernelů pro C128:*
Lze nalézt již hotové kernely, které mají 16 kB. 

<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>č. kernelu</th><th>BIN</th><th>velikost (kB)</th></tr>
  </thead>
  <tbody>
    <tr><td style="text-align: center;">1</td><td>C128 kernel (318020-06)</td><td style="text-align: center;">16</td></tr>
    <tr><td style="text-align: center;">2</td><td>kernel 2</td><td style="text-align: center;">16</td></tr>
    <tr><td style="text-align: center;">3</td><td>kernel 3</td><td style="text-align: center;">16</td></tr>
    <tr><td style="text-align: center;">4</td><td>kernel 4</td><td style="text-align: center;">16</td></tr>
  </tbody>
</table>

#### *Struktura pro funkční ROM:*
Každá funkční ROM má 32 kB. Existuje jich celkem dost.  


<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>č. ROM</th><th>BIN</th><th>velikost (kB)</th></tr>
  </thead>
  <tbody>
    <tr><td style="text-align: center;">1</td><td>ROM 1</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">2</td><td>ROM 2</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">3</td><td>ROM 3</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">4</td><td>ROM 4</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">5</td><td>ROM 5</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">6</td><td>ROM 6</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">7</td><td>ROM 7</td><td style="text-align: center;">32</td></tr>
    <tr><td style="text-align: center;">8</td><td>ROM 8</td><td style="text-align: center;">32</td></tr>
  </tbody>
</table>

> **DŮLEŽITÉ UPOZORNĚNÍ:** Nevkládejte do přepínače jiné typy E(E)PROMů, než je uvedeno v seznamu součástek. Nevkládejte E(E)PROMy s jinou strukturou (naprogramováním), než je uvedena! Nebude to fungovat a mohlo by dojít k poškození počítače!  
###  

> ### **Hardware**  

#### **Návrh a realizace**
Pro ovládání jsem zvolil [ESP32](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#) kvůli kompatibilitě s knihovnami, které jsem chtěl použít. 

![ESP32 rozložení pinů](pictures/esp32_devkitC_v4_pinlayout.png)
*Rozložení pinů ESP32*

![Použité ESP32](<pictures/used ESP32.jpg>)  
*Použité ESP32*  

> **POZOR!**
> Dbejte na to, aby ESP32 měl 38 pinů a stejné zapojení vývodů dle obrázku výše. Ověřte také, že rozteč mezi jednotlivými pinovými lištami je 25,4 mm (jinak bude problematické umístit ESP32 na hlavní desku). 

Pro ovládání přes webové rozhraní se dá použít jakýkoli počítač nebo chytrý telefon připojený na stejnou WiFi jako je přepínač. Lze se připojit přímo na ESP32 – přepínač vytvoří vlastní AP.  
Pro indikaci, která ROM je aktuálně nastavena, slouží trojice RGB LED umístěná místo LED, která signalizovala zapnutí počítače. LED diody signalizují barvou číslo aktivní ROM v pořadí U32 – U35 – U36.  

<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>číslo kernelu / ROM</th><th>barva</th></tr>
  </thead>
  <tbody>
    <tr><td style="text-align: center;">1</td><td>červená</td></tr>
    <tr><td style="text-align: center;">2</td><td>zelená</td></tr>
    <tr><td style="text-align: center;">3</td><td>modrá</td></tr>
    <tr><td style="text-align: center;">4</td><td>magenta</td></tr>
    <tr><td style="text-align: center;">5</td><td>žlutá</td></tr>
    <tr><td style="text-align: center;">6</td><td>cyan</td></tr>
    <tr><td style="text-align: center;">7</td><td>bílá</td></tr>
    <tr><td style="text-align: center;">8</td><td>černá (vypnutá)</td></tr>
  </tbody>
</table>

![Hlavní deska a deska pro LED indikaci](<pictures/Main board and LED board.jpg>)  
*Hlavní deska a deska pro LED indikaci*

## **Seznam potřebných součástek:**

| Symbol | hodnota | množství (ks) |
| ------ | :---: | ---: |
| **ŘÍDÍCÍ DESKA** | 
| U32 (C64 kernely) | W27C010 | 1 |
| U35 (C128 kernely) | W27C512 | 1 |
| U36 (funkční ROM) | W27C020 | 1 |
| U30 | 7406 (pokud je potřeba) | 1 |
| MCU1 | [ESP32](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#) 38 pin<br>(dle specifikace výše) | 1 |
| LVL1 | převodník úrovní pro 8 signálů | 1 |
| U1 | KB846 (4× optočlen) | 1 |
| U2 | MCP23017 | 1 |
| U3 | UA78M33 (nebo podobný 3V3 regulátor, TO-220) | 1 |
| R10 | 10k | 1 |
| R1, R4, R5 | 4k7 | 3 |
| R2 | 2k2 | 1 |
| R3, R8, R9 | 180R | 3 |
| R6 | 330R | 1 |
| PIN lišta M-M precizní** | 14 pinů | 14 |
| PIN lišta M-M precizní | 20 pinů | 2 |
| PIN lišta M-M precizní | 7 pinů | 2 |
| PIN lišta F-M precizní | pro MCU1 19 pinů | 2 |
| PIN lišta F-M precizní | pro level converter 8 pinů | 2 |
| Patice pro IO, precizní** | 28 pinů, široká | 7 |
| Patice pro IO, precizní | 32 pinů, široká | 1 |
| Patice pro IO, precizní | 40 pinů, široká | 1 |
| Patice pro IO, precizní | 28 pinů, úzká | 1 |
| Patice pro IO, precizní | 16 pinů, úzká | 1 |
| Patice pro IO, precizní | 14 pinů, úzká | 1 |
| **Konektory JST 2,54 mm** |
| Napájení* | 2 piny | 1 |
| Výstup pro LED desku | 4 piny | 1 |
| **Pinové lišty\*** |
| Výstup pro Serial + RESET* | 5 pinů | 1 |
| Výstup pro Serial IEC* | 4 piny | 1 |
| **Ostatní materiál\*\*\*** | 
| Mosazná závitová matice | M3 (pro snazší vyjmutí přepínače z patic základní desky Commodoru) | 6 |
| Plastová podložka | s oboustrannou lepící páskou (cca 5×5 mm) | 6 | 
| Dlouhý šroub*** | M3x25 mm | 6 |

> \* = pouze pro diagnostické účely, není nutno osazovat  
> \*\* = U33 a U34 jsou sice na desce navrženy k osazení, ale nemusí se osazovat. Pro manipulaci s těmito IO bude nutné přepínač vždy vytáhnout z patic!  
> \*\*\* = je dobré mít dostatečně dlouhé šroubky M3 na zdvihnutí celé desky z patic
> *Precizní pinové lišty jsou zvoleny kvůli hladšímu vsouvání do patic a optimální výšce.*   

![EEPROM použité v projektu](<pictures/IO compare.jpg>)
*EEPROM použité v projektu*

| Symbol | hodnota | množství (ks) |
| ------ | :---: | ---: |
| **LED DESKA** |
| U1 | MCP23017 | 1 |
| Patice pro IO, precizní | 28 pinů, úzká | 1 |
| R1, R2, R4, R5, R7, R8 | 220R | 6 |
| R3, R6, R9 | 130R | 3 |
| R10 | 10k | 1 |
| D1, D2, D3 | RGB LED 5×2 mm, společná katoda (BGKR) | 3 |
| **JST konektor:** |
| Vstup pro připojení | 4 piny | 1 |
| **Ostatní materiál** |
| distanční sloupky | M3, 10 mm | 2 |  

Po kompletním osazení doporučuji vše odzkoušet „na stole“, se zapnutým debugem, zda vše funguje tak, jak má (např. nefunkční komunikace přes sériový port). Pro napájení použijte externí zdroj. Teprve po úspěšném testu bych přepínač zabudoval do počítače.  
> **Pro instalaci přepínače je zapotřebí, aby IO U32, (U33, U34), U35, U36, U4 a U30 měly na desce C128 patice (nejlépe obyčejné, ne precizní).**

## Detaily z montáže

### Montáž LED desky

![Demontáž Power led](<pictures/keyboard power led.jpg>)
*Demontáž Power LED*

![Power LED demontována](<pictures/Power led dismounted.jpg>)
*Power LED demontována*

![Kompletní LED deska](<pictures/Complete LED board.jpg>)
*Kompletní LED deska*

![Detail distančních sloupků](<pictures/detail of spacer pillars.jpg>)
*Detail distančních sloupků*

![Detail ohnutí LED](<pictures/LED board - installing LED.jpg>)
*Detail ohnutí LED*

![Detail LED umístěných v krytu](<pictures/RGB LED detail.jpg>)
*Detail LED umístěných v krytu*

![Osazená deska LED na svém místě](<pictures/LED board mounted on place.jpg>)
*Osazená deska LED na svém místě*

![LED v provozu](<pictures/Switcher in action.jpg>)
*LED v provozu*

### Montáž hlavní desky

![Prostor pro umístění hlavní desky](<pictures/Place for switcher main board on C128 board.jpg>)
*Prostor pro umístění hlavní desky*

![Deska C128 připravená pro hlavní desku](<pictures/C 128 board prepared for inserting switcher board.jpg>)
*Deska C128 připravená pro hlavní desku: Přidána patice pro U30, odletovány piny pro původní Power LED*

![Detail patice pro U30](<pictures/Installed socket for U30.jpg>)
*Detail patice pro U30*

![Detail odletování pinů pro Power LED](<pictures/removed pins for power led.jpg>)
*Detail odletování pinů pro Power LED*

![Hlavní deska umístěná na své místo](<pictures/Switcher 2.0 board on place.jpg>)
*Hlavní deska umístěná na své místo*

![Umístění pomocí pinové lišty](<pictures/Positioning board.jpg>)
*Umístění pomocí pinové lišty, nejlépe na čtyřech místech*

![Značení míst pro plastové podložky](<pictures/plastic pad marks on C128 board.jpg>)
*Značení míst pro plastové podložky*

![Matky M3 před pájením](<pictures/M3 nuts before soldering.jpg>)
*Matky M3 před pájením, vystředěno pomocí šroubu*

![Připájené matky M3 na hlavní desku](<pictures/Soldered M3 nuts.jpg>)
*Připájené matky M3 na hlavní desku*

![Doporučený postup pro letování pinových lišt](<pictures/Aligning pins with IO socket as helper.jpg>)
*Doporučený postup pro letování pinových lišt – pinové lišty zarovnány pomocí standardní patice*

![Detail naletování pinové lišty](<pictures/Detail of soldered pins - top.jpg>)
*Detail naletování pinové lišty – vrchní strana*

![Detail naletování pinové lišty](<pictures/Detail of soldered pins.jpg>)
*Detail naletování pinové lišty – spodní strana*

![Pájení pinů pro U32 pomocí obyčejné patice](<pictures/Soldering 2x14 pins - bottom.jpg>)
*Pájení pinů pro U32 pomocí obyčejné patice*

![Doporučený postup pro pájení pinových lišt pro U32](<pictures/Soldered 2x14 pins - bottom.jpg>)
*Doporučený postup pro pájení pinových lišt pro U32 – při pohledu na vrchní stranu hlavní desky zleva doprava (jako první naletovat pinové lišty, potom precizní patice)*

![Patice pro U32](<pictures/Soldered IC socket 2x14 pins - top.jpg>)
*Připájená patice pro EPROM pro U32 (na obrázku vpravo vzadu)*

![Piny pro U33](<pictures/Soldering procedure - 1 bottom.jpg>)  
*Piny pro U33 (vepředu)*

![Patice pro U33](<pictures/Soldering procedure -1 top.jpg>)  
*Patice pro U33 (vzadu)*

![Piny pro U34](<pictures/Soldering procedure -2 bottom.jpg>)  
*Piny pro U34 (vepředu)*

![Patice pro U34](<pictures/Soldering procedure -2 top.jpg>)  
*Patice pro U34 (vzadu)*

![Kompletně osazená hlavní deska bez IO](<pictures/Completed main board without IC.jpg>)
*Kompletně osazená hlavní deska paticemi, bez IO*

![Doporučené piny pro ESP32 a převodník úrovní](<pictures/Recommended pins for MCU and level converter.jpg>)
*Doporučené piny pro ESP32 a převodník úrovní*

![Osazení hlavní desky ESP32 a převodníku úrovní](<pictures/Almost completed main board.jpg>)
*Osazení hlavní desky ESP32 a převodníku úrovní*

![Kompletně osazená hlavní deska s IO](<pictures/Completed main board with IC.jpg>)
*Kompletně osazená hlavní deska s IO*

![Kompletně osazená hlavní deska – spodní strana](<pictures/Completed main board - bottom.jpg>)
*Kompletně osazená hlavní deska – spodní strana*

![Hlavní deska usazená na desce C128](<pictures/main board on place.jpg>)
*Hlavní deska usazená na desce C128*

![Detail pinů v patici](<pictures/pins in socket detail.jpg>)
*Detail pinů v patici*

![Detail vytahovacího mechanismu](<pictures/detail of the pull-out mechanism.jpg>)
*Detail vytahovacího mechanismu – plastová podložka nalepená na desce; dlouhý šroub určený pro vytažení pinů z patic (šrouby v desce slouží jen pro vytažení hlavní desky – při demontáži)*

![Připraveno k použití](<pictures/Ready to run.jpg>)
*Připraveno k použití*

![Pohled z boku na uzavřený počítač](<pictures/side detail.jpg>)
*Pohled z boku na uzavřený počítač*


[![Přepínač v akci](pictures/hqdefault.jpg)](https://youtu.be/S7MdpSX_HaA)  
*Přepínač v akci*  

> **VYLOUČENÍ ODPOVĚDNOSTI**  
 Toto zařízení a software k němu jsou poskytovány „TAK, JAK JE“, bez jakékoli záruky, výslovné nebo předpokládané, mimo jiné včetně záruk prodejnosti, vhodnosti pro určitý účel a neporušování práv.
> 
> Autor, přispěvatelé ani držitelé autorských práv v žádném případě neodpovídají za jakékoli nároky, škody nebo jinou odpovědnost, vzniklou z používání nebo v souvislosti s používáním tohoto zařízení a softwaru, mimo jiné včetně:
> 
>    * Selhání nebo poruchy hardwaru či softwaru,
>    * Ztráty nebo poškození dat,
>    * Fyzického nebo estetického poškození jakéhokoli zařízení,
>    * Ztráty záruky poskytované výrobcem.
> 
> Použití je zcela na vaše vlastní riziko. Jste výhradně odpovědní za jakékoli poškození vašeho zařízení, systému nebo dat, které vznikne v důsledku použití tohoto zařízení.
