// clima.h
#ifndef CLIMA_H
#define CLIMA_H

#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// Coordenadas Berazategui
const float LAT = -34.7875;
const float LON = -58.1850;

// Variables globales
float temperatura = 0.0;
float humedad = 0.0;

void actualizarClima() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure(); // Ignorar certificado SSL

    HTTPClient http;
    String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + String(LAT, 5)
               + "&longitude=" + String(LON, 5)
               + "&current_weather=true"
               + "&hourly=relativehumidity_2m"
               + "&timezone=America%2FArgentina%2FBuenos_Aires";

    Serial.print("[CLIMA] Solicitando: ");
    Serial.println(url);

    if (http.begin(client, url)) {
      int httpCode = http.GET();
      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        StaticJsonDocument<2048> doc;
        DeserializationError error = deserializeJson(doc, payload);
        if (!error) {
          temperatura = doc["current_weather"]["temperature"];
          // Humedad: tomar el primer valor de la serie horaria
          humedad = doc["hourly"]["relativehumidity_2m"][0];
          Serial.printf("[CLIMA] Temp: %.1f°C, Humedad: %.0f%%\n", temperatura, humedad);
        } else {
          Serial.println("[CLIMA] Error parseando JSON");
        }
      } else {
        Serial.printf("[CLIMA] Error HTTP: %d\n", httpCode);
      }
      http.end();
    }
  }
}

#endif