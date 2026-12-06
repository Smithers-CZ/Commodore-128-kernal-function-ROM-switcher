#include <Arduino.h>
#include <Wifi_operations.h>
#include <settings.h>

String Client_SSID, Password_SSID, AP_SSID, Password_AP;
bool pripojeno = false;
String IPAddressDHCP;

void setupAP() // nastavení WiFi pro duální mód (přístupový bod + klient) + vytvoření přístupového bodu // WiFi settings for dual mode (access point + client) + creating an access point
{
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(ip, gateway, subnet);
    if (!WiFi.softAP(AP_SSID, Password_AP))
    {
        DebugTextln("Nepodarilo se vytvorit AP! / Failed to create the AP!");
    }
    DebugTextln("AP vytvoren, adresa je: ");
    DebugTextln(WiFi.softAPIP().toString());
}

void PripojWiFi(String ssid, String password) // připojení jako klient k zadané WiFi // connect as a client to the specified WiFi
{
    WiFi.begin(ssid, password);

    int pokus = 0;
    while (WiFi.status() != WL_CONNECTED && pokus < WiFiPocetPokusuPripojeni)
    {
        pokus++;
        DebugText(".");
        delay(500);
        WiFiConnectLED();
    }

    pripojeno = (WiFi.status() == WL_CONNECTED);

    if (pripojeno)
    {
        DebugTextln("Pripojeno / Connected");
        OneColor(RGB_Green);
        delay(RychlostLED);
    }
    else
    {
        DebugTextln("Nejde se spojit s WiFi / Can't connect to WiFi ");
        DebugTextln(Client_SSID);
    }
}

void WiFiDualMode() // připojí WiFi a vytvoří přístupový bod // connects WiFi and creates an access point
{
    setupAP();
    if (Client_SSID.length() > 0) // bez SSID se klient nepřipojuje (wifi.txt chybí/je neplatný) // without an SSID the client doesn't connect (wifi.txt missing/invalid)
    {
        PripojWiFi(Client_SSID, Password_SSID);
    }
    else
    {
        pripojeno = false;
    }
    if (pripojeno)
    {
        DebugTextln("Klient pripojen, adresa je / Client connected, address is: ");
        IPAddressDHCP=WiFi.localIP().toString();
        DebugTextln(IPAddressDHCP);
    }
    else
    {
        DebugTextln("WiFi nepripojena! / WiFi not connected!");
    }
    DebugTextln("009 WiFi Dual Mode");
}
