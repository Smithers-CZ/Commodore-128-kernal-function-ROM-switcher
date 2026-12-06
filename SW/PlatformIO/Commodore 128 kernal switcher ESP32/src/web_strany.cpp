#include <Arduino.h>
#include <web_strany.h>
#include <settings.h>

String RGBLEDbarva[8] = {"red", "green", "blue", "magenta", "yellow", "cyan", "lightgray", "black"};
const char *SelectImage;

// Vytvoření objektu Asynchronního webserveru na portu 80 // Creating an Asynchronous Web Server object on port 80
AsyncWebServer server(80);

// Vytvoření objektu WebSocket // Creating a WebSocket object
AsyncWebSocket ws("/ws");

void Webpages() // ovládání asynchronní webové stránky // asynchronous website control
{
  server.serveStatic("/", LittleFS, "/www/"); //  this must be here, do not deactivate!!!

  // definice obrázků // image definition
  server.serveStatic("/PetMe64.ttf", LittleFS, "/www/PetMe64.ttf");
  server.serveStatic("/favicon", LittleFS, "/www/favicon.png");
  if (U36Empty)
  {
    SelectImage = "/www/C128NEO board_noU36.png";
    DebugTextln("Obrazek s krizem na U36 / Picture with a cross on U36");
  }
  else
  {
    SelectImage = "/www/C128NEO board.png";
  }
  server.serveStatic(SelectImage, LittleFS, SelectImage);

  // definice webových stran - odkazy // website definition - links
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(LittleFS, "/www/index.html", "text/html"); });

  server.on("/C128HeadPage.html", HTTP_GET, [](AsyncWebServerRequest *request)
            { request->send(LittleFS, "/www/C128HeadPage.html", "text/html"); });

  server.onNotFound([](AsyncWebServerRequest *request)
                    { AsyncWebServerResponse* response = request->beginResponse(LittleFS, "/www/NotFound.html", "text/html");
                      request->send(response); });
  DebugTextln("011 Webpages done");
}

void notifyClients(String CteniHodnot) // odeslání dat přes websocket // sending data via websocket
{
  DebugTextln("Posilam data / Sending data:");
  DebugTextln(CteniHodnot);
  ws.textAll(CteniHodnot);
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) // vyřízení požadavků z PC // processing requests from a PC
{
  DebugTextln("Kontrola nacitani dat z webu / Checking data loading from the website");
  AwsFrameInfo *info = (AwsFrameInfo *)arg;

  if (!(info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT))
  {
    return;
  }
  if (len == 0 || len > WS_MAX_MESSAGE)
  {
    DebugTextln("Neplatna delka zpravy / Invalid message length");
    return;
  }

  // kopie do Stringu s explicitní délkou - nic se nezapisuje za konec bufferu (dřív data[len] = 0)
  // copy into a String with an explicit length - nothing is written past the end of the buffer (formerly data[len] = 0)
  String message;
  message.concat((const char *)data, len);
  DebugTextln("Prijat JSON / Received JSON:");
  DebugTextln(message);

  JsonDocument readings;
  DeserializationError error = deserializeJson(readings, message);
  if (error || !readings.is<JsonObject>())
  {
    // poškozená zpráva se zahodí - NESMÍ spustit reset Commodoru // a damaged message is dropped - it must NOT trigger a Commodore reset
    DebugTextln("Chyba deserializace JSON! / JSON deserialization error!");
    return;
  }
  if (readings["ID"].isNull())
  {
    DebugTextln("Zprava bez ID / Message without ID");
    return;
  }

  int MessageID = readings["ID"].as<String>().toInt();
  switch (MessageID)
  {
  case 2: // Strana // Page
  {
    notifyClients(Strana());
    break;
  }
  case 3: // hodnoty výběru // selection values
  {
    DebugTextln("Prijimam data / I am receiving data: ");
    int u32 = String((const char *)(readings["SELECT_U32"] | "")).toInt() - 20;
    int u35 = String((const char *)(readings["SELECT_U35"] | "")).toInt() - 50;
    int u36 = String((const char *)(readings["SELECT_U36"] | "")).toInt() - 60;
    DebugTextln(String(u32));
    DebugTextln(String(u35));
    DebugTextln(String(u36));

    // Zde se jen ověří a zařadí požadavek. Uložení, reset (2x delay 1 s) a přepnutí provede loop() v ProcessKernelChange(),
    // aby se neblokoval async_tcp task (watchdog) a I2C/LittleFS neběžely ze dvou tasků najednou.
    // Here the request is only validated and queued. Saving, the reset (2x 1 s delay) and the switch are done by loop() in
    // ProcessKernelChange(), so the async_tcp task is not blocked (watchdog) and I2C/LittleFS don't run from two tasks at once.
    if (!RequestKernelChange(u32, u35, u36))
    {
      DebugTextln("Neplatne hodnoty vyberu - zpravu zahazuji / Invalid selection values - message dropped");
    }
    break;
  }
  default: // neznámé ID - ignoruje se (dříve to spouštělo reset Commodoru) // unknown ID - ignored (formerly it triggered a Commodore reset)
  {
    DebugTextln("Neznama zprava / Unknown message ID");
    break;
  }
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) // ovládání Websocketu asynchronního webserveru // Websocket control of an asynchronous webserver
{
  DebugTextln("OnEvent");
  switch (type)
  {
  case WS_EVT_CONNECT:
  {
    DebugText("WebSocket klient #");
    DebugText(String(client->id()));
    DebugText(" connected from ");
    DebugTextln(String(client->remoteIP().toString().c_str()));
    break;
  }
  case WS_EVT_DISCONNECT:
  {
    DebugText("WebSocket klient #");
    DebugText(String(client->id()));
    DebugTextln(" disconnected");
    break;
  }
  case WS_EVT_DATA:
  {
    handleWebSocketMessage(arg, data, len);
    break;
  }
  case WS_EVT_PONG:
  {
    break;
  }
  case WS_EVT_ERROR:
  {
    break;
  }
  }
}

void initserver() // inicializace websocket a webserveru // websocket and webserver initialization
{
  ws.onEvent(onEvent);
  server.addHandler(&ws);
  server.begin();
  DebugTextln("012 Spusteni serveru hotovo / Server startup complete");
}

void WebSocketCleanup() // vyčištění obsahu websocketu // cleaning up websocket content
{
  ws.cleanupClients();
}

// Vygeneruje sadu radio-buttonů pro jeden okruh (U32/U35/U36) a zapíše je do JSON dokumentu. Platné pozice (0..count) dostanou název ROM, zbylé pozice 
// (count+1..maxIndex) budou "disabled".
//
// Generates the set of radio buttons for one socket (U32/U35/U36) and writes them into the JSON document. Valid positions (0..count) get the ROM name,
// the rest (count+1..maxIndex) are "disabled". 

// Escapování textu pro vložení do HTML (názvy ROM jsou ze souboru) // Escaping text for inserting into HTML (ROM names come from a file)
static String HtmlEscape(const String &in)
{
  String out;
  out.reserve(in.length() + 8);
  for (unsigned int i = 0; i < in.length(); i++)
  {
    char c = in.charAt(i);
    switch (c)
    {
    case '&': out += "&amp;"; break;
    case '<': out += "&lt;"; break;
    case '>': out += "&gt;"; break;
    case '"': out += "&quot;"; break;
    case '\'': out += "&#39;"; break;
    default: out += c; break;
    }
  }
  return out;
}

// Bezpečný index do pole barev (platné jsou 1-8) // Safe index into the colour array (valid values are 1-8)
static byte ColorIndex(byte sel)
{
  return (sel >= 1 && sel <= 8) ? sel - 1 : 7;
}

static void AddRomOptions(JsonDocument &readings, String names[], byte count, byte maxIndex, byte sel, char prefix)
{
  for (byte a = 0; a <= maxIndex; a++)
  {
    String vyber = (a > count) ? " disabled" : (sel == a + 1 ? " checked" : "");
    String key = String(prefix) + "-" + String(a + 1);
    String val = String(prefix) + String(a + 1);
    String html = "<input class='rt' type='radio' id='" + key + "' name='" + String(prefix) + "' value='" + val + "'" + vyber + ">";
    html += "<label for='" + key + "' class='btn btn1' >" + HtmlEscape(names[a]) + "</label>";
    readings["i_" + val] = html;
  }
}

String Strana() // Vytvoření webové strany včetně načtených hodnot a parametrů // Creating a web page including loaded values and parameters
{
  DebugTextln("Webová strana / Website");

  JsonDocument readings;

  // --------------------------- Background ---------------------------------
  readings["Background"] = "<img src='" + String(SelectImage) + "' alt='Board background'>";

  //---------------------------- U32 (C64 Kernel) ----------------------------
  AddRomOptions(readings, U32ROMName, U32ROMCount, 7, U32ROMSel, '2');

  //---------------------------- U35 (C128 Kernel) ---------------------------
  AddRomOptions(readings, U35ROMName, U35ROMCount, 3, U35ROMSel, '5');

  //---------------------------- U36 (Function ROM) --------------------------
  if (!U36Empty)
  {
    AddRomOptions(readings, U36ROMName, U36ROMCount, 7, U36ROMSel, '6');
  }
  else // pokud není U36 obsazen // if U36 is not socketed
  {
    for (byte a = 0; a < 8; a++)
    {
      String vyber = (a == 0) ? " checked disabled" : " disabled"; // všechna tlačítka neaktivní; první zůstává zaškrtnutá, aby JS stále našel hodnotu (U36 se při prázdné patici stejně ignoruje) // all buttons inactive; the first stays checked so the JS can still read a value (U36 is ignored anyway when the socket is empty)
      String key = "6-" + String(a + 1);
      String val = "6" + String(a + 1);
      String html = "<input class='rt' type='radio' id='" + key + "' name='6' value='" + val + "'" + vyber + ">";
      html += "<label for='" + key + "' class='btn btn1' >" + HtmlEscape(U36ROMName[a]) + "</label>";
      readings["i_" + val] = html;
    }
  }

  // podbarvení IO // IO undercoloring
  readings["i_U32"] = "<p class='u32' style='background-color: " + RGBLEDbarva[ColorIndex(U32ROMSel)] + "'></p>";
  readings["i_U35"] = "<p class='u35' style='background-color: " + RGBLEDbarva[ColorIndex(U35ROMSel)] + "'></p>";
  if (!U36Empty)
  {
    readings["i_U36"] = "<p class='u36' style='background-color: " + RGBLEDbarva[ColorIndex(U36ROMSel)] + "'></p>";
  }
  DebugTextln(String("Pred odeslanim JSON / Before sending JSON"));

  String jsonString;
  serializeJson(readings, jsonString);
  DebugTextln(String("Po serializaci JSON / After JSON serialization"));
  return jsonString;
}
