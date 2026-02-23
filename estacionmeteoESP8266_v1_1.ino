/*
  Proyecto: Estación Meteo OLED ESP8266
  Versión: 1.1
  Fecha: 23/02/2026
  Autor: arielqcero

  Descripción:
  - Pantalla de inicio con LED encendido 3 segundos.
  - Pantalla Local: fecha y hora Argentina + temperatura y humedad reales.
  - Pantalla UTC: fecha y hora UTC + temperatura y humedad reales.
  - Datos de clima obtenidos desde Open-Meteo (Berazategui).
  - Modularización: wifi.h, tiempo.h, clima.h.
  - Actualización de clima cada 15 minutos.
  - Sincronización NTP dos veces al día.
  - LED encendido 2 segundos en cada actualización.
  Hardware:
  -Esp8266, pantalla oled 0.96", boton push con su resistencia, un led.
*/

#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include "wifi.h"
#include "tiempo.h"
#include "clima.h"

// Configuración OLED
#define OLED_SDA 4   // GPIO4 = D2
#define OLED_SCL 5   // GPIO5 = D1
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Botón y LED
#define PIN_BOTON 0   // GPIO0 = D3
#define PIN_LED   14  // GPIO14 = D5
bool estadoAnterior = HIGH;
unsigned long ultimoCambio = 0;
const unsigned long ANTIRREBOTE_MS = 200;

// Pantallas
uint8_t pantallaActual = 0; // 0 = inicio, 1 = local, 2 = UTC

// Temporizadores
unsigned long ultimoUpdate = 0;
const unsigned long INTERVALO_UPDATE = 15UL * 60UL * 1000UL; // 15 minutos
unsigned long ultimoSync = 0;
const unsigned long INTERVALO_SYNC = 12UL * 60UL * 60UL * 1000UL; // 12 horas

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOTON, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);

  Wire.begin(OLED_SDA, OLED_SCL);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.display();

  // Conexión Wi-Fi
  WiFi.begin(ssid, password);
  Serial.println("[WIFI] Conectando...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[WIFI] Conectado");

  // Configuración inicial de tiempo
  configurarTiempo();

  // Pantalla de inicio
  digitalWrite(PIN_LED, HIGH);
  renderPantallaInicio();
  display.display();
  delay(3000);
  digitalWrite(PIN_LED, LOW);

  pantallaActual = 1; // Pasar a pantalla local

  // Primera actualización de clima
  actualizarClima();
}

void loop() {
  // Captura de botón
  bool estadoActual = digitalRead(PIN_BOTON);
  if (estadoAnterior == HIGH && estadoActual == LOW) {
    unsigned long ahora = millis();
    if (ahora - ultimoCambio > ANTIRREBOTE_MS) {
      pantallaActual++;
      if (pantallaActual > 2) pantallaActual = 1;
      Serial.printf("[BOTÓN] Cambio a pantalla %d\n", pantallaActual);
      ultimoCambio = ahora;
      digitalWrite(PIN_LED, HIGH);
      delay(200);
      digitalWrite(PIN_LED, LOW);
    }
  }
  estadoAnterior = estadoActual;

  // Actualización periódica de clima
  unsigned long ahora = millis();
  if (ahora - ultimoUpdate > INTERVALO_UPDATE) {
    ultimoUpdate = ahora;
    actualizarClima();
    digitalWrite(PIN_LED, HIGH);
    delay(2000); // LED encendido 2s
    digitalWrite(PIN_LED, LOW);
  }

  // Sincronización NTP dos veces al día
  if (ahora - ultimoSync > INTERVALO_SYNC) {
    ultimoSync = ahora;
    configurarTiempo();
    digitalWrite(PIN_LED, HIGH);
    delay(2000);
    digitalWrite(PIN_LED, LOW);
  }

  // Renderizar pantalla
  display.clearDisplay();
  switch (pantallaActual) {
    case 1: renderPantallaLocal(); break;
    case 2: renderPantallaUTC(); break;
  }
  display.display();
  delay(1000);
}

// 🟢 Pantalla de inicio
void renderPantallaInicio() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(10, 0);
  display.print("Estacion Meteo_W");
  display.setCursor(10, 16);
  display.print("Version: 1.1");
  display.setCursor(10, 32);
  display.print("Creado: 23/02/2026");
  display.setCursor(10, 48);
  display.print("Autor: arielqcero");
}

// 🕐 Pantalla local
void renderPantallaLocal() {
  struct tm localTm;
  obtenerHoraLocal(localTm);

  String fecha = formatearFecha(localTm);
  String hora  = formatearHora(localTm);
  char datos[20];
  snprintf(datos, sizeof(datos), "%.1fC %.0f%%", temperatura, humedad);

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1; uint16_t w, h;

  display.getTextBounds(fecha, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 1);
  display.print(fecha);

  display.getTextBounds(hora, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 25);
  display.print(hora);

  display.getTextBounds(datos, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 49);
  display.print(datos);

  display.setTextSize(1);
  display.setCursor(120, 23);
  display.print("A");
}

// 🌐 Pantalla UTC
void renderPantallaUTC() {
  struct tm utcTm;
  obtenerHoraUTC(utcTm);

  String fecha = formatearFecha(utcTm);
  String hora  = formatearHora(utcTm);
  char datos[20];
  snprintf(datos, sizeof(datos), "%.1fC %.0f%%", temperatura, humedad);

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  int16_t x1, y1; uint16_t w, h;

  display.getTextBounds(fecha, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 1);
  display.print(fecha);

  display.getTextBounds(hora, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 25);
  display.print(hora);

  display.getTextBounds(datos, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, 49);
  display.print(datos);

  display.setTextSize(1);
  display.setCursor(120, 23);
  display.print("U");
}