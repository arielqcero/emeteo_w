# Estación Meteo ESP8266 v1.1

Proyecto de estación meteorológica portátil basada en **ESP8266** y pantalla **OLED SSD1306**, con sincronización de hora vía NTP y consulta de datos climáticos en tiempo real desde **Open-Meteo**.

## 🚀 Características principales
- Pantalla de inicio con nombre del proyecto, versión, fecha y autor.
- Dos pantallas de operación:
  - **Local (A)**: fecha y hora Argentina + temperatura y humedad.
  - **UTC (U)**: fecha y hora UTC + temperatura y humedad.
- Datos de clima obtenidos en tiempo real desde la API de Open-Meteo.
- Sincronización de hora vía NTP.
- LED indicador:
  - Encendido 3 segundos en la pantalla de inicio.
  - Encendido breve al cambiar de pantalla.
  - Encendido 2 segundos en cada actualización de clima o sincronización de hora.
- Modularización del código en archivos:
  - `wifi.h` → credenciales Wi-Fi.
  - `tiempo.h` → funciones de configuración y formato de hora.
  - `clima.h` → consulta de datos de Open-Meteo.

## 📂 Estructura del proyecto
estacionmeteoESP8266_v1_1/ 
├── estacionmeteoESP8266_v1_1.ino   # Código principal 
├── wifi.h                          # Credenciales Wi-Fi 
├── tiempo.h                        # Funciones de tiempo y formato 
└── clima.h                         # Consulta de API Open-Meteo

## ⚙️ Requisitos
- **Hardware**:
  - ESP8266 (NodeMCU o Wemos D1 mini).
  - Pantalla OLED SSD1306 (I2C).
  - Botón push (GPIO0 / D3).
  - LED indicador (GPIO14 / D5).
- **Software**:
  - Arduino IDE.
  - Librerías:
    - `ESP8266WiFi`
    - `Adafruit_SSD1306`
    - `ArduinoJson`
    - `ESP8266HTTPClient`

## 🔧 Configuración
1. Clonar este repositorio.
2. Editar `wifi.h` con tus credenciales Wi-Fi:
   ```cpp
   const char* ssid = "TU_SSID";
   const char* password = "TU_PASSWORD";
3. Compilar y subir el sketch al ESP8266.
4. Conectar la pantalla OLED, botón y LED según los pines definidos.
📊 Funcionamiento- El dispositivo se conecta a Wi-Fi y sincroniza la hora vía NTP.
- Consulta la API de Open-Meteo para obtener temperatura y humedad locales.
- Muestra la información en la pantalla OLED, centrada y compacta.
- Permite alternar entre pantalla Local (A) y UTC (U) mediante el botón.
📝 Notas- Esta versión depende de conexión Wi-Fi y de la API de Open-Meteo.
- Para uso en lugares sin internet, se recomienda integrar sensores locales (ej. BME280) en futuras versiones.
📌 Próximos pasos (v1.2)- Integración de Wi-Fi Manager para configuración sin recompilar.
- Parámetros configurables: nombre del dispositivo, latitud y longitud.
- Funcionamiento mixto: datos locales vía sensores + datos online vía API.
