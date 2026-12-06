#ifndef WEB_STRANY_H
#define WEB_STRANY_H

#include <Arduino.h>

#define WS_MAX_MESSAGE 512 // maximální délka přijaté zprávy // maximum length of a received message

String Strana();
void Webpages();
void notifyClients(String CteniHodnot);
void initserver();
void WebSocketCleanup();

#endif
