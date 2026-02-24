// wifi_setup.h
#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>

// Variables configurables
String dispositivoNombre = "EMeteo_W";
String ciudad = "Berazategui";
float LAT = -34.7875;   // Coordenadas iniciales por defecto
float LON = -58.1850;

// Declaración de función
void obtenerCoordenadas(String ciudad);

// Inicializa WiFi Manager y parámetros personalizados
void configurarWiFiManager() {
  WiFiManager wifiManager;

  // Parámetros personalizados
  WiFiManagerParameter custom_nombre("nombre", "Dispositivo", dispositivoNombre.c_str(), 40);
  WiFiManagerParameter custom_ciudad("ciudad", "Ciudad (Arg)", ciudad.c_str(), 40);

  wifiManager.addParameter(&custom_nombre);
  wifiManager.addParameter(&custom_ciudad);

  // Inicia portal si no hay credenciales guardadas
  if (!wifiManager.autoConnect("Setup_EMeteo_W", "12345678")) {
    Serial.println("[WiFiManager] Fallo en conexión, reiniciando...");
    ESP.restart();
  }

  // Guardar valores configurados
  dispositivoNombre = custom_nombre.getValue();
  ciudad = custom_ciudad.getValue();

  Serial.printf("[WiFiManager] Nombre: %s\n", dispositivoNombre.c_str());
  Serial.printf("[WiFiManager] Ciudad: %s\n", ciudad.c_str());

  // Resolver coordenadas de la ciudad
  obtenerCoordenadas(ciudad);
}

// Definición de función para obtener coordenadas desde Open-Meteo Geocoding API
void obtenerCoordenadas(String ciudad) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    String url = "https://geocoding-api.open-meteo.com/v1/search?name=" + ciudad + "&country=Argentina";
    Serial.print("[Geo] Solicitando: ");
    Serial.println(url);

    if (http.begin(client, url)) {
      int httpCode = http.GET();
      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        StaticJsonDocument<2048> doc;
        DeserializationError error = deserializeJson(doc, payload);
        if (!error) {
          LAT = doc["results"][0]["latitude"];
          LON = doc["results"][0]["longitude"];
          Serial.printf("[Geo] Coordenadas: %.5f, %.5f\n", LAT, LON);
        } else {
          Serial.println("[Geo] Error parseando JSON");
        }
      } else {
        Serial.printf("[Geo] Error HTTP: %d\n", httpCode);
      }
      http.end();
    }
  }
}

#endif