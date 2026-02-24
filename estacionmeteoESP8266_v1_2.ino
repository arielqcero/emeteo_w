/*
  Proyecto: Estación Meteo_W + OLED + ESP8266
  Versión: 1.2
  Fecha: 24/02/2026
  Autor: arielqcero

  Descripción:
  - Pantalla de inicio con LED encendido 3 segundos.
  - Pantalla Local: fecha y hora Argentina + temperatura y humedad reales.
  - Pantalla UTC: fecha y hora UTC + temperatura y humedad reales.
  - Pantalla Estado: SSID, señal WiFi, ciudad configurada, tiempo desde última sincronización NTP y último weathercode recibido.
  - Pantalla Ayuda: instrucciones claras cuando no hay conexión WiFi.
  - Datos de clima obtenidos desde Open-Meteo (Berazategui).
  - Modularización: wifi.h, tiempo.h, clima.h.
  - Actualización de clima cada 15 minutos.
  - Sincronización NTP dos veces al día.
  - LED encendido 2 segundos en cada actualización.

  Hardware:
  - ESP8266
  - Pantalla OLED 0.96"
  - Botón push con resistencia
  - LED indicador
*/

#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include "wifi_setup.h"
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

  // 🔹 Configuración Wi-Fi con portal de WiFiManager
  configurarWiFiManager();   // Abre portal si no hay credenciales guardadas
                             // Guarda nombre del dispositivo y ciudad
                             // Resuelve coordenadas automáticamente

  // 🔹 Configuración inicial de tiempo
  configurarTiempo();

  // 🔹 Pantalla de inicio con nombre dinámico
  digitalWrite(PIN_LED, HIGH);
  renderPantallaInicio();    // Aquí ya podés mostrar "Dispositivo: " + dispositivoNombre
  display.display();
  delay(3000);
  digitalWrite(PIN_LED, LOW);

  pantallaActual = 1; // Pasar a pantalla local

  // 🔹 Primera actualización de clima usando coordenadas resueltas
  actualizarClima();
}

void loop() {
  // Captura de botón con antirrebote
  bool estadoActual = digitalRead(PIN_BOTON);
  if (estadoAnterior == HIGH && estadoActual == LOW) {
    unsigned long ahora = millis();
    if (ahora - ultimoCambio > ANTIRREBOTE_MS) {
      pantallaActual++;
      if (pantallaActual > 3) pantallaActual = 1; // ahora tenemos 3 pantallas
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

  // Renderizar pantalla según estado
  display.clearDisplay();
  if (WiFi.status() != WL_CONNECTED) {
    // Si no hay WiFi, mostrar pantalla de ayuda
    renderPantallaAyudaWiFi();
  } else {
    switch (pantallaActual) {
      case 1: renderPantallaLocal(); break;
      case 2: renderPantallaUTC(); break;
      case 3: renderPantallaEstado(); break;
    }
  }
  display.display();
  delay(1000);
}

//Informacion de wifi_setup
void renderPantallaAyudaWiFi() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print("Configuracion inicial");
  display.setCursor(0, 16);
  display.print("Conectese a WiFi:");
  display.setCursor(0, 28);
  display.print("SSID: Setup_EMeth_W");
  display.setCursor(0, 40);
  display.print("Clave: 12345678");
  display.setCursor(0, 52);
  display.print("Abra navegador: 192.168.4.1");
}

// 🟢 Pantalla de inicio
void renderPantallaInicio() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 0);
  display.print("EMeteo_w");
  display.setCursor(10, 16);
  display.print("Version: 1.2");
  display.setCursor(10, 32);
  display.print("Autor: arielqcero");
  display.setCursor(10, 48);
  display.print("Equipo: " + dispositivoNombre);
  display.setCursor(10, 56);
  display.print("Ciudad: " + ciudad);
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

//Pantalla estado wifi setup, ciudad
void renderPantallaEstado() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print("Sistema:");

  display.setCursor(0, 16);
  if (WiFi.status() == WL_CONNECTED) {
    display.print("WiFi: Conectado");
  } else {
    display.print("WiFi: No conectado");
  }

  display.setCursor(0, 28);
  display.print("Senal: ");
  display.print(WiFi.RSSI());
  display.print(" dBm");

  display.setCursor(0, 40);
  display.print("Ciudad: " + ciudad);

  display.setCursor(0, 52);
  display.print("IP: " + WiFi.localIP().toString());
}