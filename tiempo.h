// tiempo.h
#ifndef TIEMPO_H
#define TIEMPO_H

#include <time.h>
#include <ESP8266WiFi.h>

// Configuración inicial de NTP y zona horaria
inline void configurarTiempo() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  setenv("TZ", "ART3", 1); // Argentina UTC−3
  tzset();
}

// Obtener hora local
inline void obtenerHoraLocal(struct tm &localTm) {
  time_t now = time(nullptr);
  localtime_r(&now, &localTm);
}

// Obtener hora UTC
inline void obtenerHoraUTC(struct tm &utcTm) {
  time_t now = time(nullptr);
  gmtime_r(&now, &utcTm);
}

// Función para mostrar fecha en formato dd/mm/yyyy
inline String formatearFecha(struct tm &tmData) {
  char fecha[20];
  snprintf(fecha, sizeof(fecha), "%02d/%02d/%04d",
           tmData.tm_mday, tmData.tm_mon + 1, tmData.tm_year + 1900);
  return String(fecha);
}

// Función para mostrar hora en formato hh:mm:ss
inline String formatearHora(struct tm &tmData) {
  char hora[12];
  snprintf(hora, sizeof(hora), "%02d:%02d:%02d",
           tmData.tm_hour, tmData.tm_min, tmData.tm_sec);
  return String(hora);
}

#endif