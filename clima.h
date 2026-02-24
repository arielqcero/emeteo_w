// clima.h
#ifndef CLIMA_H
#define CLIMA_H

#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// Usar las coordenadas definidas en wifi_setup.h
extern float LAT;
extern float LON;

// Variables globales de clima
float temperatura = 0.0;
float humedad = 0.0;
int weatherCode = 0;

// Función para actualizar datos de clima desde Open-Meteo
void actualizarClima() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(LAT, 5)
               + "&longitude=" + String(LON, 5)
               + "&current_weather=true"
               + "&hourly=relativehumidity_2m"
               + "&forecast_days=1"
               + "&timezone=America%2FArgentina%2FBuenos_Aires";

    if (http.begin(client, url)) {
      int httpCode = http.GET();
      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        DynamicJsonDocument doc(8192);
        DeserializationError error = deserializeJson(doc, payload);
        if (!error) {
          // Temperatura y código de clima
          temperatura = doc["current_weather"]["temperature"];
          weatherCode = doc["current_weather"]["weathercode"];

          // Hora actual reportada por current_weather
          String horaActualStr = doc["current_weather"]["time"].as<String>(); // ej. "2026-02-24T16:45"
          String horaBase = horaActualStr.substring(0, 13); // "2026-02-24T16"
          int minutos = horaActualStr.substring(14, 16).toInt();

          // Redondeo inteligente
          String horaRedondeada;
          if (minutos >= 30) {
            // usar la hora siguiente
            int horaInt = horaBase.substring(11, 13).toInt();
            horaInt++;
            char buffer[6];
            sprintf(buffer, "%02d:00", horaInt);
            horaRedondeada = horaBase.substring(0, 11) + String(buffer);
          } else {
            // usar la hora anterior
            horaRedondeada = horaBase + ":00";
          }

          // Buscar humedad en el bloque horario redondeado
          JsonArray horas = doc["hourly"]["time"];
          JsonArray hums = doc["hourly"]["relativehumidity_2m"];

          humedad = 0.0;
          for (size_t i = 0; i < horas.size(); i++) {
            if (horaRedondeada.equals(horas[i].as<String>())) {
              humedad = hums[i];
              break;
            }
          }

          Serial.printf("[Clima] Temp: %.1f°C, Hum: %.1f%%, Code: %d\n", temperatura, humedad, weatherCode);
        } else {
          Serial.print("[Clima] Error parseando JSON: ");
          Serial.println(error.c_str());
        }
      }
      http.end();
    }
  }
}

#endif