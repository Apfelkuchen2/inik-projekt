/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display

  Bauteile am I2C-Bus und ihre Adressen
  BMP280   0x76   Luftdruck und Temperatur
  AHT20    0x38   Luftfeuchte und Temperatur
  Display  0x3C   OLED, 64 x 48 Pixel

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit AHTX0, Adafruit BMP280 Library
  WiFi und WebServer gehoeren zum ESP32-Boardpaket und muessen nicht
  installiert werden.

  WLAN-Name und Passwort stehen in der Datei zugangsdaten.h, nicht hier.
  Trag dort dein WLAN ein. Damit die Datei nicht in dein Repository kommt,
  traegst du zugangsdaten.h in die Datei .gitignore deines Repositorys ein.

  Aufbau nach dem EVA-Prinzip:
  messen()          Eingabe      - Werte vom Sensor holen
  zeigeAufDisplay() Ausgabe 1    - Werte auf das Display
  sendeSeite()      Ausgabe 2    - Werte als Webseite an den Browser

  Vorgegeben ist nur die Temperatur. Luftfeuchte und Luftdruck ergaenzt
  du selbst - an den drei Stellen, die mit AUFGABE markiert sind.

  Fuer die Zusatzaufgabe (Warnung per Blinken): Die RGB-LED sitzt an
  GPIO 7 und wird mit der Bibliothek Adafruit NeoPixel angesteuert -
  wie im Sketch inikBoxBlinkTaster aus Uebungszettel 05.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

float temperatur = 0;        // Grad Celsius
float luftfeuchtigkeit = 0;        // Prozent relative Luftfeuchte - noch nicht gemessen
float luftdruck      = 0;        // Hektopascal                  - noch nicht gemessen

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 500;   // alle 2 Sekunden messen
const int TASTER_SCHWARZ = 5;   // weiter
const int TASTER_ROT     = 4;   // zurueck

int menuIndex   = 0;
int letzterIndex = -1;
String texteingabe;
// ---------- Eingabe ----------
sensors_event_t f, t;

void messen() {
  aht.getEvent(&f, &t);
  temperatur = bmp.readTemperature();
  luftdruck = bmp.readPressure()*0.01;
  luftfeuchtigkeit = f.relative_humidity;
}

//void zeigeWert (int i){
  //Serial.print(i);
  //}
// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay(int i) {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);
  switch(i){
  case 0:
    display.print("Temperatur: ");
    display.setCursor(0, 21);
    display.print(temperatur, 1);
    display.print(" C");
    break;

  case 1:
    display.print("Feuchtigkeit: ");
    display.setCursor(0, 21);
    display.print(luftfeuchtigkeit, 1);
    display.print(" %");
    break;

  case 2:
    display.print("Luftdruck: ");
    display.setCursor(0, 21);
    display.print(luftdruck, 1);
    display.print(" hPa");
    break;
  case 3:
    display.print("Text: ");
    display.setCursor(0, 21);
    display.print(texteingabe);
    break;
  }

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("kein WLAN");
  }
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
void nimmNachricht(){
  menuIndex = 3;
  texteingabe = server.arg("text");
  server.sendHeader("Location", "/");
  server.send(303);
}
void weiter() {
  menuIndex = (menuIndex + 1) % 4;

  server.sendHeader("Location", "/");
  server.send(303);
}
void reset() {
  menuIndex = 0;
  server.sendHeader("Location", "/");
  server.send(303);
}
void sendeUeber(){
  String seite = "<!DOCTYPE html><html><head><style> body { background: #f3ece1; font-family: sans-serif; } h1 { color: #c8102e; }</style>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += R"(<h1>Über diese Box</h1><p><h1>Foto meiner Box</h1></p><img src="data:image/webp;base64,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" width="240" alt="Meine IniK-Box">
  <p><h1>Steckbrief</h1></p>
  <p>Meine Box soll meinem Haushalt dabei helfen, Raumgegebenheiten im Blick zu behalten, 
  um beispielsweise eine ungünstige Luftfeuchtigkeit frühzeitig bzw. überhaupt zu erkennen. 
  Dafür misst sie primär Temperatur und Luftfeuchtigkeit und stellt die Werte auf einem Display und einer Webseite dar. 
  Durch zusätzliche Warnfunktionen, beispielsweise mithilfe eines Lautsprechers, sollen kritische Messwerte auch erkennbar werden, 
  wenn man gerade nicht aufs Display oder die Website schaut. 
  Im Gegensatz zu einer herkömmlichen Wetterstation aus dem Kaufhaus bietet meine Box die Möglichkeit, 
  Messwerte online und von verschiedenen Geräten aus abzurufen, sowie diese Daten langfristig zu speichern.</p>
  <p><h1>Ziele</h1></p>
  <p>Ziel [noch benötigte Bauteile, falls nicht erfüllt]
  <p>Temperatur messen</p>
  <p>Temperatur anzeigen</p>
  <p>Luftfeuchtigkeit messen</p>
  <p>Luftfeuchtigkeit anzeigen</p>
  <p>Messwerte auf einer Website darstellen</p>
  <p>Messwerte einzelnd auf dem Display darstellen und dazwischen tauschen können</p>
  <p>Displayseiten über die Website steuern</p>
  <p>Warnung auf der Website bei zu hoher/niedriger Luftfeuchtigkeit</p>
  <p>Akustisches Warnsignal bei zu hoher/niedriger Luftfeuchtigkeit	[Lautsprecher]</p>
  <p>CO2 Gehalt messen und anzeigen	[CO2 Sensor]</p>)";
  seite += "<p><a href='/'>Zurück zu den Messwerten</a></p>";
  server.send(200, "text/html", seite);
}
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head><style> body { background: #f3ece1; font-family: sans-serif; } h1 { color: #c8102e; }</style>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<meta http-equiv='refresh' content='60'>";   // alle 60 s neu laden
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchtigkeit: " + String(luftfeuchtigkeit, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(luftdruck, 1) + " hPa</p>";
  seite += "</body></html>";
  seite += "<p><a href='/weiter'>Nächste Seite</a></p>";
  seite += "<p><a href='/reset'>RESET</a></p>";
  seite += "<form action='/nachricht' method='post'><input name='text'maxlength='40'><button>Senden</button></form>";
  seite += "<p>Zuletzt eingegeben: " + texteingabe + "</p>";
  seite += "<p><a href='/ueber'>Über diese Box</a></p>";


  if (luftfeuchtigkeit < 30 ) {
    seite += "<p>OBACHT: DIE LUFTFEUCHTIGKEIT IST ZU GERING!!!";
  }
  if (luftfeuchtigkeit > 60 ) {
    seite += "<p>OBACHT: DIE LUFTFEUCHTIGKEIT IST ZU HOCH!!!";
  }
  server.send(200, "text/html", seite);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);
  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.enableUTF8Print();
  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");
  

  // ---------- ins WLAN ----------
  //WiFi.mode(WIFI_AP);
  //WiFi.softAP("IniK-Box-Arthur", "Luisaistganzsüß");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  // Verbindet sich deine Box nicht, entferne die beiden // vor der
  // naechsten Zeile. Sie senkt die Sendeleistung; bei manchen C3-Mini-
  // Platinen klappt die Verbindung erst dann.
  // WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite); // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", weiter);
  server.on("/reset", reset);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/ueber", sendeUeber);
  server.begin();

  messen();
  zeigeAufDisplay(menuIndex);
}

void loop() {
  server.handleClient();       // Hat ein Browser angefragt? Dann antworten.
    //Menü switch
  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 4;
    delay(200);
  }

  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }
  if (menuIndex != letzterIndex) {
    zeigeAufDisplay(menuIndex);
    letzterIndex = menuIndex;
  }
  //Messung
  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay(menuIndex);
  }
}
