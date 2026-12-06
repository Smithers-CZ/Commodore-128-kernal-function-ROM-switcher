# Kernel switcher for the C128 = U32 (C64 kernel), U35 (C128 kernel) and U36 (function ROM – optional)  

You can find the project website [here](http://c128rs.eschranka.cz)

![LED indication in action](<pictures/Test LED board.jpg>)

## Description
While browsing the internet I found switchers for kernels and for function ROMs, but they were either for kernels only or for function ROMs only. Most of them were controlled from the keyboard and needed a large number of wires inside the computer.
I needed something that could be controlled simply by commands from the keyboard or through a web interface. The idea of a large number of wires (and therefore potential problems) inside the computer scared me. That is why I decided to build my own kernel switcher.
I started to realise my idea and wrote down the requirements for the control:
- control from the keyboard using a command
- control through a web interface
- minimum of wires inside the computer
- the smallest possible impact on the outer appearance of the computer  

![Verifying the idea on a breadboard](<pictures/Prototyping on breadboard.jpg>)  
*Verifying the idea on a breadboard*

In the end I managed to create a control board that is connected to the computer only through the IC sockets, which are conveniently placed close together on the board. For status indication I designed a second board, which is connected to the control board with four wires. All communication with the computer takes place only through signals on the control board, using suitable interconnections of the ICs. Using the control board does not affect any usual function of the computer. It works with any kernels (including JiffyDOS etc.) and function ROMs, in both C128 mode and C64 mode. The switcher is powered from the computer through the IC sockets. And how does it all work? Here is a description of the individual parts:

> ### **Software**

After the Commodore is switched on, the following happens:
* The switcher holds RESET on the Commodore
* A green – red – blue sequence runs on all LEDs
* While connecting to WiFi, a blue “running light” is shown. The IP address is assigned by DHCP.
* If the connection fails (after 10 attempts 1 s apart), the program continues without the green flash and the switcher will work only through the AP (see Note 2).
* After connecting to WiFi, all LEDs briefly light up green, then the colours of the selected ROMs are shown.
* In case of an error, all three LEDs blink red at the same time (see Note 1).

#### Control program in the ESP32
This software is created in [PlatformIO](https://platformio.org/). It should also work in other IDEs for development platforms, into which you have to install the necessary libraries. PlatformIO downloads the necessary libraries from the repository by itself, except for the [IECDevice](https://github.com/dhansel/IECDevice) library, but if you have the [Git](https://git-scm.com/install/windows) program installed, this one is downloaded as well. If you prefer different IDE software, you will also need these libraries: [AsyncTCP](https://github.com/esphome/AsyncTCP), [ESP Async Web Server](https://github.com/esphome/ESPAsyncWebServer), [Arduino Json](https://github.com/bblanchon/ArduinoJson), [Adafruit MCP23017 Arduino Library](https://github.com/adafruit/adafruit-mcp23017-arduino-library) and the previously mentioned [IECDevice](https://github.com/dhansel/IECDevice).  

Before compiling and uploading to the ESP32, you need to change the values in the individual configuration files in the “data” folder. After changing the values, you first need to upload the configuration files to the internal flash memory of the ESP32 using the LittleFS file system, together with the files for the web interface (in the folder `/data/www/`).  
Then upload the main program to the ESP32. If you reverse the order, nothing bad happens, the program just stops immediately and the Commodore stays in permanent reset.
The names of the configuration files are fixed and cannot be changed (unless you also change these names in the program itself)!  
The set values (selected kernels and ROMs) are kept even after the computer is switched off, so the C128 stays in the last selected configuration the next time it is started.

By default the program is set without debug mode (no data about the program’s progress appear on the serial output of the ESP32). If the program does not work for some reason and diagnostic data from the program run are needed, you need to uncomment line 44 (DebugON) in the file “settings.h”.

| Configuration file (name) | description |
| ------------------ | -------------------------------------------------------- |
| devicenr.txt | This file contains the device number (DEVICE ID) for changing kernels using the LOAD command. The default value in the file is 12. Except for the forbidden values, the range 1–30 applies, otherwise an error occurs |
| U32ROM.txt, U35ROM.txt | Number and names of the kernels.<br>  ***File structure:***<br> Number of kernels <br>  Individual kernel names (see the rules below) | 
| U36ROM.txt | Number and names of the function ROMs. If you are not going to use U36, write 0 into the file instead of the number of ROMs (the presence of a chip in the socket cannot be detected in any way, so this entry is necessary). <br> ***File structure:***<br> Number of function ROMs<br>  Names of the function ROMs (see the rules below) | 
| U32stav.txt, U35stav.txt, U36stav.txt | The files contain only the number of the kernel or ROM that is started first (after every LittleFS upload to the ESP32). If the value is out of range, it is set to 1. |  
| wifi.txt | Parameters for connecting to WiFi <br>  ***File structure:***<br> WiFi name (SSID)<br> Password for this WiFi |
| wifi_AP.txt | Parameters for creating the WiFi access point (AP)<br>  ***File structure:***<br> AP name (SSID), 1–32 characters (default is “Commodore 128”) <br> Password for this WiFi – 8–63 characters (default is “Commodore”) |
| switcher_control.prg | Switcher control program in BASIC 7.0 for loading the program directly from the ESP32. The file name is fixed, the maximum size is 48 kB. If the file is missing (or was not uploaded to LittleFS), the command `LOAD"*", ID` prints the message `?FILE NOT FOUND ERROR.` |  

**Rules for U32ROM.txt, U35ROM.txt, U36ROM.txt:** 
The number of kernels is 1–8 for U32 and 1–4 for U35, for U36 it is 0–8. The file must have exactly one line with the count and one line for each name, otherwise it is an invalid configuration file. Names may contain only printable ASCII characters (32–126), i.e. no diacritics, otherwise it is an error. A longer name is cut to 26 characters.

> **Note 1:** The files wifi.txt and wifi_AP.txt are not critical. If they are missing or invalid, the switcher carries on: without wifi.txt it does not connect to WiFi (see Note 2), and with a wrong wifi_AP.txt it uses the default AP name and password. 
> In case of any other error (in the configuration, in the software or due to missing hardware) the switcher stops working and holds the Commodore in permanent reset; the LEDs blink red meanwhile. <br> Possible configuration errors (to find the problem, turn on DebugON and read the error from the ESP32 log):  
> 1. DEVICE ID error (these IDs are forbidden: 0, 1, 2, 4, 8, 9, 10, 11)  
> 2. Missing (not found) or empty configuration files: devicenr.txt, the ROM files and the state files  
> 3. Wrong number of lines in the ROM configuration files, invalid characters in a ROM name, empty file, LittleFS connection error
> 4. MCP23017 circuit not found (on the control board or on the LED indication board)
> 

> 
> If the configuration files contain fewer ROMs than the maximum (e.g. only 4 for U36), the unused positions automatically get the name “NONE” and cannot be selected. 

> **Note 2:** If the switcher cannot connect to the WiFi stored in the file wifi.txt, or this file is missing, control through the web interface will work only through the AP. The default IP address for the AP is 10.10.10.10. If you want to change it, edit lines 4 to 8 in src/settings.cpp (only if it conflicts with other WiFi networks).

> **WARNING!** The switcher cannot be operated without the indication board (a missing MCP23017 circuit is an error that stops the switcher – see Note 1)! If you nevertheless do not need the indication, you have to change the control software of the switcher.  

---

### Building in Arduino IDE

---

The Switcher folder contains the same program modified so that it can also be compiled in Arduino IDE 2.x.

#### What is in the folder

The `Switcher/` folder contains:

- `Switcher.ino` – an empty project “anchor” (Arduino IDE requires an `.ino` with the same name as the folder). `setup()` and `loop()` remain in `main.cpp`.
- all `.cpp` and `.h` files from `src/`, placed directly in the folder (without the `src/` subfolder).

The `data/` folder is **not** in the package. Copy it from the PlatformIO project (see step 4).

#### 1. Arduino IDE and ESP32 support

1. Install Arduino IDE 2.x.
2. In `File → Preferences → Additional boards manager URLs` enter:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. In `Tools → Board → Boards Manager`, search for **esp32 by Espressif Systems** and install it. PlatformIO takes the newest core, so I recommend the current stable version of the 3.x series. If errors appear in the `AsyncTCP` or `ESPAsyncWebServer` libraries, try the older core 2.0.17.

#### 2. Libraries

In `Sketch → Include Library → Manage Libraries` install:

- **ArduinoJson** (author Benoit Blanchon), version 7.x
- **Adafruit MCP23017 Arduino Library** (it also installs the Adafruit BusIO dependency)

The other three libraries are not available in the Library Manager in the right version. On GitHub choose `Code → Download ZIP` for each and install via `Sketch → Include Library → Add .ZIP Library…`:

- https://github.com/esphome/AsyncTCP
- https://github.com/esphome/ESPAsyncWebServer
- https://github.com/dhansel/IECDevice

AsyncTCP and ESPAsyncWebServer are from ESPHome, the same as in `platformio.ini`. Do not install other libraries with the same name next to them (e.g. the version by “ESP32Async”), otherwise a message about multiple libraries appears and a conflict may occur.

#### 3. Program folder

1. Copy the `Switcher/` folder from the package to the Arduino IDE sketchbook folder (e.g. `Documents/Arduino/`).
2. Open `Switcher/Switcher.ino`. All the files appear in the IDE as tabs.

#### 4. The data folder

Copy the whole `data/` folder from your project to `Switcher/data/`. It must contain the configuration files (`devicenr.txt`, `U32ROM.txt`, `U35ROM.txt`, `U36ROM.txt`, the `*stav.txt` files, `wifi.txt`, `wifi_AP.txt`), the `www/` folder and `switcher_control.prg`.

#### 5. Board settings

In the `Tools` menu set:

- **Board:** ESP32 Arduino → *ESP32 Dev Module*
- **Partition Scheme:** *Default 4MB with spiffs* (LittleFS uses the same partition)
- **Upload Speed:** 921600 (115200 if there are problems)
- **Port:** the port the ESP32 is connected to

#### 6. Compiling and uploading the program

1. The **Verify** button (check mark) compiles the program and shows any errors.
2. The **Upload** button (arrow) uploads the program to the ESP32. On some boards you need to hold the BOOT button when the upload starts.

#### 7. Uploading the data folder (LittleFS)

Uploading the program itself does not upload the `data/` folder. Arduino IDE 2.x can do this only through a plugin:

1. Download the **arduino-littlefs-upload** plugin (author earlephilhower, github.com/earlephilhower/arduino-littlefs-upload), the `.vsix` file.
2. Copy it to the `~/.arduinoIDE/plugins/` folder (on Windows `C:\Users\<name>\.arduinoIDE\plugins\`) and restart the IDE.
3. Close the Serial Monitor (otherwise the port is busy).
4. Press `Ctrl+Shift+P` and run the command **Upload LittleFS to Pico/ESP8266/ESP32**.

The upload overwrites the whole file system, including the files `U32stav.txt`, `U35stav.txt` and `U36stav.txt` with the last kernel selection. After every change of a file in the `data/` folder (including a new `switcher_control.prg`) you need to upload LittleFS again.

#### 8. Debugging

- **Serial Monitor:** `Tools → Serial Monitor`, speed **115200 baud**.
- Diagnostic texts are printed only if `#define DebugON` is uncommented in `settings.h`.
- After start-up, messages about loading the configuration and connecting to WiFi should appear. Red blinking of the LEDs means a configuration error. Details are in the description of the device.

#### Common problems in Arduino IDE

| Error | Possible cause |
|---|---|
| `fatal error: settings.h: No such file` | The `.cpp` and `.h` files are not directly in the `Switcher/` folder, or they still contain the original `<settings.h>` |
| `fatal error: ESPAsyncWebServer.h` or `AsyncTCP.h` | The ZIP libraries from step 2 are not installed |
| `Multiple libraries were found for "AsyncTCP.h"` | Two different AsyncTCP libraries are installed, keep only the one from ESPHome |
| `IECDevice.h: No such file` | The IECDevice library is not installed |
| Errors inside `AsyncTCP` or `ESPAsyncWebServer` | Mismatch with the ESP32 core version, try core 2.0.17 (or the other way round, 3.x) |
| Red LED blinking after start | A configuration file in `data/` is missing or invalid, or LittleFS was not uploaded |  

---


> #### **Operating the switcher**

##### Control from the Commodore  
Kernels can be changed directly from the Commodore using the LOAD or DLOAD command (the disadvantage, however, is that you need to write down or remember the positions of the individual kernels for each EPROM), or with the SWITCHER CONTROL program, which switches the kernels as well.  

Changing kernels and function ROMs using the LOAD or DLOAD command:  

*Syntax:*  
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

The key expressions are **U32#X, U35#X, U36#X,** where X is the number of the ROM to which the respective EPROM should be switched. ID is the number set in the configuration file devicenr.txt. If these numbers are outside the limit given in the configuration file, no change occurs. The order of the switches does not matter, nor does the correctness of the entered text; if no key expression is found, nothing happens.  

The ROM number is a single digit (1–8) immediately after the # character. The command is evaluated about 1 s after the last character arrives on the IEC bus, so the kernels are switched (and the Commodore resets) with a short delay. The command may have at most 64 characters, the rest is discarded. If the function ROM U36 is not fitted (the number of ROMs in U36ROM.txt is 0), the expression U36#X is ignored.  

Example: ```LOAD "JER**U32#3**GR**U36#5**", 12```  
This is a correct expression, U32 is switched to kernel no. 3 and U36 to function ROM no. 5  
After ```LOAD "U32#…", ID``` the C128 always prints ?FILE NOT FOUND ERROR, whether the switcher recognised the sent data or not, so it is not a software error. It works the same way with the ```DLOAD``` command.


**Note:** If one of the kernels or function ROMs is changed in any way, an immediate RESET is performed! If the ROM numbers are the same, the computer does not reset.

##### Changing kernels using the program and the web interface  

The program “SWITCHER CONTROL.PRG”, written in BASIC 7.0, is used to obtain the IP addresses, so it can be used only in C128 mode, both in the 40-column and in the 80-column mode - although with limited colours there. The program can be loaded into the computer in several ways:
* a program loaded from the disk image *switch.D64*
* with the command ```LOAD"*", ID``` or ```LOAD"SWITCHER CONTROL", ID``` directly from the switcher 
* with the command ```DLOAD"*", D0,UID``` or ```DLOAD"SWITCHER CONTROL", D0,UID``` directly from the switcher 
* the name can be shortened with an asterisk (e.g. ```LOAD"SWITCHER*", ID```), the ? character stands for any single character, and the prefix “0:” can also be used (e.g. ```LOAD"0:*", ID```)

The command ```LOAD"$", ID``` and the following ```LIST``` or ```DIRECTORY D0,UID``` does not list the contents of LittleFS; the device sends a fake directory showing ```"DIRECTORY LISTING IS NOT SUPPORTED"```. This also applies to any name starting with "\$".   

The program “SWITCHER CONTROL.PRG” communicates through the User port. The User port is controlled through optocouplers, which also act as a level converter. The program reads the IP addresses, the current ROM numbers, their names and the device ID from the switcher. If the switcher has not connected to the WiFi router and has no IP address from it, "Not connected!" is shown next to the IP. 
The pull-down menu shows the currently selected ROMs, which can be changed further with the arrow keys and the Return key using another pull-down menu. The square shows the colour that corresponds to the individual kernels or ROMs in the switcher (including the colour of the status LEDs). If the function ROM U36 is not fitted, the menu offers only U32 and U35. 
The last item in the menu is “Confirm selected choice”. After confirmation, the selected numbers are sent to the switcher, which finds out whether a change has occurred. The program then shows one of these messages:
* the numbers do not differ from the current ones: NOTHING CHANGED - NO RESET IS NEEDED (nothing happens),
* the switcher rejected the numbers (they are out of range): a rejection message,
* the numbers differ: a warning about an immediate reset and a request for confirmation. After pressing Y the ROMs are switched and the Commodore resets.

In the first two cases the program ends after any key is pressed. If the switcher sends not a single character for about 10 s, the program prints TIMEOUT - NO DATA FROM THE SWITCHER, recommends checking the debug output on the switcher (see DebugON) and ends. The waiting time is in the variable TJ on line 645 of the program (600 = 10 s at 60 Hz, 500 = 10 s at 50 Hz).  

![Loading the Switcher Control program](<pictures/screen1.png>)  
*Loading the Switcher Control program from the switcher - the command*  

![Loading the Switcher Control program from the switcher](<pictures/screen2.png>)  
*Loading the Switcher Control program from the switcher*  

![Start of the Switcher Control program – data are being loaded from the switcher](<pictures/screen3.png>)  
*Start of the Switcher Control program – data are being loaded from the switcher*  

![Main menu – display of the current kernels and ROMs](<pictures/screen4.png>)  
*Main menu – display of the current kernels and ROMs (example)*

![Kernel selection for C64 mode (example)](<pictures/screen5.png>)  
*Kernel selection for C64 mode (example)*

![Kernel selection for C128 mode (example)](<pictures/screen6.png>)  
*Kernel selection for C128 mode (example)*

![Function ROM selection (example)](<pictures/screen7.png>)  
*Function ROM selection (example)*  

![Writing the selected ROMs to the switcher](<pictures/screen8.png>)  
*Writing the selected ROMs to the switcher*

![Computer reset warning](<pictures/screen9.png>)  
*Computer reset warning*

Kernels can also be changed using a simple web interface on a PC or smartphone (even at the same time). A single screen shows a picture of the board, where the ICs are coloured in a shade according to the selected kernel (the colours are the same on the RGB LEDs in the Commodore and in the web interface). 
If the number of ROMs in U36ROM.txt is set to 0, U36 is crossed out in the picture of the board and no ROM can be selected (the buttons will be inactive). The third RGB LED, intended for the ROM value, will not light up (as if kernel no. 8 were selected). 
After selecting the ROMs you need to press the **OK** button. Only then are the kernels switched and the computer reset.  

Enter the IP address of the switcher in the address bar of the browser (it is shown by the SWITCHER CONTROL program or by the ESP32 in the serial monitor when DebugON is on). If you enter a non-existent page, a Commodore-style 404 error page is shown.  
The web interface works in asynchronous mode, so a change is shown on all connected devices without the need to refresh manually. 

![Web interface](<pictures/web main screen.png>)  
*Web interface from a browser on a PC*  

![Web interface](<pictures/Phone connected via AP.jpg>)  
*Web interface on a mobile phone connected through the AP.*

![Web interface](<pictures/Phone connected via network.jpg>)  
*Web interface on a mobile phone connected through the local network.*

##### Communication through the User port *(for developers)*
The SWITCHER CONTROL program communicates serially at 1200 baud. The computer sends the line `REQUEST <command>` and then repeatedly the line `RTS`. To every `RTS` the switcher replies with one value terminated by a CR character (when the queue is empty, it sends just CR). Texts are sent with swapped letter case so that they are displayed correctly on the Commodore.

| Command | Reply |
| ------ | ------- |
| IP | IP address assigned by the router, or “Not connected!” |
| AP | IP address of the access point |
| NR | three values: the current ROM numbers for U32, U35 and U36 |
| U32<br>U35<br>U36 | number of ROMs and then their names (for an empty U36 just 0) |
| ID | device number |
| SET u32 u35 u36 | only checks and remembers the numbers, switches nothing: 0 = no change, 1 = change (the reset is performed only by GO), 2 = invalid numbers |
| GO | performs the remembered switch: 1 = I switch and reset (after the reply is sent), 0 = nothing left to change, 2 = SET must come first |

### Programming the E(E)PROMs  
Programming an EPROM, or better an EEPROM, depends purely on your needs. You can find plenty of kernels for C64 mode, only a few for the C128 and enough files for function ROMs. Kernels for the C64 and C128 can be found e.g. at [myoldcomputer.nl](https://myoldcomputer.nl/technical-info/commodore-8-bit-roms/computer-roms/) or [mhv.bplaced.net](http://mhv.bplaced.net/cbmroms/cbmroms.php). JiffyDOS is best bought from [Go4Retro](https://store.go4retro.com/products/JiffyDOS-128DCR-ROM-Overlay-Image-Set.html). To verify any ROMs for the C128 for both modes, I recommend the [VICE](https://vice-emu.sourceforge.io/) emulator, which also includes working factory kernels and lets you test the functionality of downloaded kernels.  
For the function ROM in socket U36 you can find some ROMs on [Zimmers.net](https://www.zimmers.net/anonftp/pub/cbm/firmware/computers/c128/other/index.html). If you would like to have access to some of your own programs right after start-up, you can use the program [StartApps](https://pastbytes.com/startapps/) to create your own function ROM. Modifying and compiling it for your own programs is not difficult. You can also use ready-made StartApps ROMs, which can be found on the web. If you decide on your own programs, keep in mind that they all have to fit into 32 kB including the service program.  
I recommend testing every StartApps ROM in the emulator (VICE).

#### *Structure of kernels for the C64:*
Each slot consists of a kernel for BASIC (8 kB) and another kernel (e.g. JiffyDOS) (8 kB), so one slot is 16 kB. All the selected kernels need to be joined into a single *.bin file (you can use e.g. [BIN Wizard](https://github.com/r1me/BINWizard)) and then programmed into the E(E)PROM. I chose an EEPROM for easier changing of kernels (if needed).

<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>kernel no.</th><th>BIN</th><th>size (kB)</th></tr>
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

#### *Structure of kernels for the C128:*
Ready-made kernels can be found, which are 16 kB. 

<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>kernel no.</th><th>BIN</th><th>size (kB)</th></tr>
  </thead>
  <tbody>
    <tr><td style="text-align: center;">1</td><td>C128 kernel (318020-06)</td><td style="text-align: center;">16</td></tr>
    <tr><td style="text-align: center;">2</td><td>kernel 2</td><td style="text-align: center;">16</td></tr>
    <tr><td style="text-align: center;">3</td><td>kernel 3</td><td style="text-align: center;">16</td></tr>
    <tr><td style="text-align: center;">4</td><td>kernel 4</td><td style="text-align: center;">16</td></tr>
  </tbody>
</table>

#### *Structure for function ROMs:*
Each function ROM is 32 kB. There are quite a lot of them.  


<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>ROM no.</th><th>BIN</th><th>size (kB)</th></tr>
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

> **IMPORTANT NOTICE:** Do not insert into the switcher any E(E)PROM types other than those given in the parts list. Do not insert E(E)PROMs with a different structure (programming) than the one stated! It will not work and the computer could be damaged!  
###  

> ### **Hardware**  

#### **Design and realisation**
For the control I chose the [ESP32](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#) because of compatibility with the libraries I wanted to use. 

![ESP32 pin layout](<pictures/esp32_devkitC_v4_pinlayout.png>)
*ESP32 pin layout*

![The ESP32 used](<pictures/used ESP32.jpg>)  
*The ESP32 used*  

> **WARNING!**
> Make sure that the ESP32 has 38 pins and the same pin assignment as in the picture above. Also check that the spacing between the individual pin headers is 25.4 mm (otherwise it will be problematic to place the ESP32 on the main board). 

For control through the web interface, any computer or smartphone connected to the same WiFi as the switcher can be used. You can also connect directly to the ESP32 – the switcher creates its own AP.  
To indicate which ROM is currently set, a trio of RGB LEDs is used, placed instead of the LED that signalled that the computer was switched on. The LEDs indicate the number of the active ROM by colour in the order U32 – U35 – U36.  

<table border="1" cellpadding="4" cellspacing="0">
  <thead>
    <tr><th>kernel / ROM number</th><th>colour</th></tr>
  </thead>
  <tbody>
    <tr><td style="text-align: center;">1</td><td>red</td></tr>
    <tr><td style="text-align: center;">2</td><td>green</td></tr>
    <tr><td style="text-align: center;">3</td><td>blue</td></tr>
    <tr><td style="text-align: center;">4</td><td>magenta</td></tr>
    <tr><td style="text-align: center;">5</td><td>yellow</td></tr>
    <tr><td style="text-align: center;">6</td><td>cyan</td></tr>
    <tr><td style="text-align: center;">7</td><td>white</td></tr>
    <tr><td style="text-align: center;">8</td><td>black (off)</td></tr>
  </tbody>
</table>

![Main board and LED indication board](<pictures/Main board and LED board.jpg>)  
*Main board and LED indication board*

## **Bill of Materials**

| Symbol | value | quantity (pcs) |
| ------ | :---: | ---: |
| **CONTROL BOARD** | 
| U32 (C64 kernels) | W27C010 | 1 |
| U35 (C128 kernels) | W27C512 | 1 |
| U36 (function ROMs) | W27C020 | 1 |
| U30 | 7406 (if needed) | 1 |
| MCU1 | [ESP32](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#) 38 pin<br>(according to the specification above) | 1 |
| LVL1 | level converter for 8 signals | 1 |
| U1 | KB846 (4× optocoupler) | 1 |
| U2 | MCP23017 | 1 |
| U3 | UA78M33 (or a similar 3V3 regulator, TO-220) | 1 |
| R10 | 10k | 1 |
| R1, R4, R5 | 4k7 | 3 |
| R2 | 2k2 | 1 |
| R3, R8, R9 | 180R | 3 |
| R6 | 330R | 1 |
| PIN header M-M precision** | 14 pins | 14 |
| PIN header M-M precision | 20 pins | 2 |
| PIN header M-M precision | 7 pins | 2 |
| PIN header F-M precision | for MCU1 19 pins | 2 |
| PIN header F-M precision | for level converter 8 pins | 2 |
| IC socket, precision** | 28 pins, wide | 7 |
| IC socket, precision | 32 pins, wide | 1 |
| IC socket, precision | 40 pins, wide | 1 |
| IC socket, precision | 28 pins, narrow | 1 |
| IC socket, precision | 16 pins, narrow | 1 |
| IC socket, precision | 14 pins, narrow | 1 |
| **JST connectors 2.54 mm** |
| Power* | 2 pins | 1 |
| Output for the LED board | 4 pins | 1 |
| **Pin headers\*** |
| Output for Serial + RESET* | 5 pins | 1 |
| Output for Serial IEC* | 4 pins | 1 |
| **Other material\*\*\*** | 
| Brass threaded nut | M3 (for easier removal of the switcher from the Commodore motherboard sockets) | 6 |
| Plastic pad | with double-sided adhesive tape (approx. 5×5 mm) | 6 | 
| Long screw*** | M3x25 mm | 6 |

> \* = for diagnostic purposes only, no need to fit  
> \*\* = U33 and U34 are designed to be fitted on the board, but they do not have to be fitted. To handle these ICs, the switcher will always have to be pulled out of the sockets!  
> \*\*\* = it is good to have M3 screws long enough to lift the whole board out of the sockets  
> *Precision pin headers were chosen for smoother insertion into the sockets and the optimal height.*   

![EEPROMs used in the project](<pictures/IO compare.jpg>)  
*EEPROMs used in the project*

| Symbol | value | quantity (pcs) |
| ------ | :---: | ---: |
| **LED BOARD** |
| U1 | MCP23017 | 1 |
| IC socket, precision | 28 pins, narrow | 1 |
| R1, R2, R4, R5, R7, R8 | 220R | 6 |
| R3, R6, R9 | 130R | 3 |
| R10 | 10k | 1 |
| D1, D2, D3 | RGB LED 5×2 mm, common cathode (BGKR) | 3 |
| **JST connector:** |
| Input for connection | 4 pins | 1 |
| **Other material** |
| spacer pillars | M3, 10 mm | 2 |  

After complete assembly I recommend testing everything “on the bench”, with debug switched on, to see whether everything works as it should (e.g. non-working communication through the serial port). Use an external power supply. Only after a successful test would I install the switcher into the computer.  
> **To install the switcher, the ICs U32, (U33, U34), U35, U36, U4 and U30 must have sockets on the C128 board (preferably ordinary ones, not precision).**

## Assembly details

### Assembling the LED board

![Removing the Power LED](<pictures/keyboard power led.jpg>)
*Removing the Power LED*

![Power LED removed](<pictures/Power led dismounted.jpg>)
*Power LED removed*

![Complete LED board](<pictures/Complete LED board.jpg>)
*Complete LED board*

![Detail of the spacer pillars](<pictures/detail of spacer pillars.jpg>)
*Detail of the spacer pillars*

![Detail of the LED bending](<pictures/LED board - installing LED.jpg>)
*Detail of the LED bending*

![Detail of the LEDs placed in the case](<pictures/RGB LED detail.jpg>)
*Detail of the LEDs placed in the case*

![Assembled LED board in place](<pictures/LED board mounted on place.jpg>)
*Assembled LED board in place*

![LEDs in operation](<pictures/Switcher in action.jpg>)
*LEDs in operation*

### Assembling the main board

![Space for placing the main board](<pictures/Place for switcher main board on C128 board.jpg>)
*Space for placing the main board*

![C128 board prepared for the main board](<pictures/C 128 board prepared for inserting switcher board.jpg>)
*C128 board prepared for the main board: socket for U30 added, pins for the original Power LED desoldered*

![Detail of the socket for U30](<pictures/Installed socket for U30.jpg>)
*Detail of the socket for U30*

![Detail of the desoldered Power LED pins](<pictures/removed pins for power led.jpg>)
*Detail of the desoldered Power LED pins*

![Main board placed in position](<pictures/Switcher 2.0 board on place.jpg>)
*Main board placed in position*

![Positioning with a pin header](<pictures/Positioning board.jpg>)
*Positioning with a pin header, preferably in four places*

![Marking the places for the plastic pads](<pictures/plastic pad marks on C128 board.jpg>)
*Marking the places for the plastic pads*

![M3 nuts before soldering](<pictures/M3 nuts before soldering.jpg>)
*M3 nuts before soldering, centred using a screw*

![M3 nuts soldered to the main board](<pictures/Soldered M3 nuts.jpg>)
*M3 nuts soldered to the main board*

![Recommended procedure for soldering pin headers](<pictures/Aligning pins with IO socket as helper.jpg>)
*Recommended procedure for soldering pin headers – the pin headers aligned using a standard socket*

![Detail of the soldered pin header](<pictures/Detail of soldered pins - top.jpg>)
*Detail of the soldered pin header – top side*

![Detail of the soldered pin header](<pictures/Detail of soldered pins.jpg>)
*Detail of the soldered pin header – bottom side*

![Soldering the pins for U32 using an ordinary socket](<pictures/Soldering 2x14 pins - bottom.jpg>)
*Soldering the pins for U32 using an ordinary socket*

![Recommended procedure for soldering the pin headers for U32](<pictures/Soldered 2x14 pins - bottom.jpg>)
*Recommended procedure for soldering the pin headers for U32 – viewed from the top side of the main board, from left to right (solder the pin headers first, then the precision sockets)*

![Socket for U32](<pictures/Soldered IC socket 2x14 pins - top.jpg>)
*Soldered EPROM socket for U32 (in the picture at the back right)*

![Pins for U33](<pictures/Soldering procedure - 1 bottom.jpg>)  
*Pins for U33 (front)*

![Socket for U33](<pictures/Soldering procedure -1 top.jpg>)  
*Socket for U33 (back)*

![Pins for U34](<pictures/Soldering procedure -2 bottom.jpg>)  
*Pins for U34 (front)*

![Socket for U34](<pictures/Soldering procedure -2 top.jpg>)  
*Socket for U34 (back)*

![Completely assembled main board without ICs](<pictures/Completed main board without IC.jpg>)
*Completely assembled main board with sockets, without ICs*

![Recommended pins for the ESP32 and the level converter](<pictures/Recommended pins for MCU and level converter.jpg>)
*Recommended pins for the ESP32 and the level converter*

![Fitting the ESP32 and the level converter on the main board](<pictures/Almost completed main board.jpg>)
*Fitting the ESP32 and the level converter on the main board*

![Completely assembled main board with ICs](<pictures/Completed main board with IC.jpg>)
*Completely assembled main board with ICs*

![Completely assembled main board – bottom side](<pictures/Completed main board - bottom.jpg>)
*Completely assembled main board – bottom side*

![Main board seated on the C128 board](<pictures/main board on place.jpg>)
*Main board seated on the C128 board*

![Detail of the pins in the socket](<pictures/pins in socket detail.jpg>)
*Detail of the pins in the socket*

![Detail of the pull-out mechanism](<pictures/detail of the pull-out mechanism.jpg>)
*Detail of the pull-out mechanism – a plastic pad glued to the board; a long screw intended for pulling the pins out of the sockets (the screws in the board serve only for pulling out the main board – during disassembly)*

![Ready to use](<pictures/Ready to run.jpg>)
*Ready to use*

![Side view of the closed computer](<pictures/side detail.jpg>)
*Side view of the closed computer*


[![The switcher in action](<pictures/hqdefault.jpg>)](https://youtu.be/S7MdpSX_HaA)  
*The switcher in action*  

> ### Disclaimer  
>
> This device and the software for it are provided “AS IS”, without any warranty, express or implied, including but not limited to warranties of merchantability, fitness for a particular purpose and non-infringement.
> 
> In no event shall the author, contributors or copyright holders be liable for any claim, damages or other liability arising from the use of, or in connection with the use of, this device and software, including but not limited to:
> 
>    * Failure or malfunction of hardware or software,
>    * Loss or damage of data,
>    * Physical or cosmetic damage to any device,
>    * Loss of the warranty provided by the manufacturer.
> 
> Use is entirely at your own risk. You are solely responsible for any damage to your device, system or data resulting from the use of this device.
