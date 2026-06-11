#include <WiFi.h>
#include <HTTPClient.h>
#include "DHTesp.h"
#include "secrets.h"

// 1) Configuración de la red virtual de Wokwi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// 2) Credenciales de ThingSpeak
const char* THINGSPEAK_URL = "http://api.thingspeak.com/update";
const char* THINGSPEAK_WRITE_API_KEY = SECRET_WRITE_API_KEY;

// 3) Pines del prototipo
const int PIN_DHT = 15;
const int PIN_LED = 2;

DHTesp dhtSensor;
unsigned long ultimoEnvio = 0;
const unsigned long INTERVALO_ENVIO = 20000; // 20 segundos

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Conectando a WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi conectado correctamente");
  Serial.print("IP asignada: ");
  Serial.println(WiFi.localIP());
}

void enviarThingSpeak(float temperatura, float humedad, long rssi) {
  conectarWiFi();

  String url = String(THINGSPEAK_URL) +
               "?api_key=" + THINGSPEAK_WRITE_API_KEY +
               "&field1=" + String(temperatura, 2) + 
               "&field2=" + String(humedad, 2) + 
               "&field3=" + String(rssi);

  HTTPClient http;
  http.begin(url);
  int codigoHTTP = http.GET();
  String respuesta = http.getString();
  http.end();

  Serial.print("Código HTTP: ");
  Serial.println(codigoHTTP);
  Serial.print("Respuesta ThingSpeak: ");
  Serial.println(respuesta);

  if (codigoHTTP == 200 && respuesta.toInt() > 0) {
    digitalWrite(PIN_LED, HIGH);
    delay(250);
    digitalWrite(PIN_LED, LOW);
    Serial.println("Dato enviado correctamente a la plataforma.");
  } else {
    Serial.println("No se confirmó el envío. Revise API Key, intervalo o conexión.");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  dhtSensor.setup(PIN_DHT, DHTesp::DHT22);
  conectarWiFi();
  Serial.println("Sistema listo para enviar datos a ThingSpeak.");
}

void loop() {
  if (millis() - ultimoEnvio >= INTERVALO_ENVIO) {
    ultimoEnvio = millis();

    TempAndHumidity datos = dhtSensor.getTempAndHumidity();
    float temperatura = datos.temperature;
    float humedad = datos.humidity;
    long rssi = WiFi.RSSI();

    Serial.println("-------------------------");
    Serial.print("Temperatura: ");
    Serial.println(temperatura);
    Serial.print("Humedad: ");
    Serial.println(humedad);
    Serial.print("RSSI: ");
    Serial.println(rssi);

    enviarThingSpeak(temperatura, humedad, rssi);
  }
}