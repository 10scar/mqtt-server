/*
 * PRODUCCION - HLK-LD6002 + ESP32-S3 -> broker MQTT en EC2 (TLS)
 * -------------------------------------------------------------
 * Publica los vitales por MQTT sobre TLS (8883) al broker en
 * radarcorazon.duckdns.org, con usuario/contraseña.
 *
 * LIBRERIAS: PubSubClient, LD6002  (WiFiClientSecure viene con el core)
 * PLACA: ESP32S3, "USB CDC On Boot: Enabled".
 *
 * CABLEADO: LD6002 TX0->GPIO4, RX0->GPIO5, P19->GND, 3V3->fuente 3.3V.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "LD6002.h"

// ==================== CONFIGURA ====================
const char* WIFI_SSID = "UNAL";
const char* WIFI_PASS = "";                 // vacio = red abierta

const char* MQTT_HOST = "radarcorazon.duckdns.org";
const int   MQTT_PORT = 8883;               // MQTT sobre TLS
const char* MQTT_USER = "TU_USUARIO";       // el que creaste con crear-usuario.sh
const char* MQTT_PASS = "TU_PASSWORD";
const char* MQTT_CLIENT_ID = "esp32-radar-prod";

static const int RADAR_RX_PIN = 4;
static const int RADAR_TX_PIN = 5;
static const uint32_t RADAR_BAUD = 115200;
// ==================================================

WiFiClientSecure secureClient;
PubSubClient mqtt(secureClient);
LD6002 radar(Serial1);

float lastHeart = -1, lastBreath = -1, lastDist = -1;
unsigned long lastPublish = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Conectando a WiFi '%s'...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  if (strlen(WIFI_PASS) == 0) WiFi.begin(WIFI_SSID);
  else                        WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) { delay(400); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("\nWiFi OK. IP: %s\n", WiFi.localIP().toString().c_str());
  else
    Serial.println("\nFallo WiFi.");
}

void connectMQTT() {
  if (mqtt.connected()) return;
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  Serial.printf("Conectando a %s:%d (TLS)...\n", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS,
                   "radar/status", 0, true, "offline")) {
    Serial.println("MQTT TLS conectado.");
    mqtt.publish("radar/status", "online", true);
  } else {
    Serial.printf("MQTT fallo rc=%d\n", mqtt.state());
    delay(1500);
  }
}

void setup() {
  Serial.begin(115200); delay(300);
  Serial.println("\n=== PRODUCCION: HLK-LD6002 -> EC2 (TLS) ===");
  Serial1.begin(RADAR_BAUD, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
  connectWiFi();
  secureClient.setInsecure();   // cifra sin validar CA (simple y funcional)
  connectMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  radar.update();
  bool changed = false;

  if (radar.hasNewHeartRate()) {
    float v = radar.getHeartRate();
    if (v > 0 && v != lastHeart) { lastHeart=v; changed=true;
      char b[16]; dtostrf(v,0,0,b); mqtt.publish("radar/heart",b);
      Serial.printf("Corazon: %.0f bpm\n", v); }
    radar.clearHeartRateFlag();
  }
  if (radar.hasNewBreathRate()) {
    float v = radar.getBreathRate();
    if (v >= 0 && v != lastBreath) { lastBreath=v; changed=true;
      char b[16]; dtostrf(v,0,0,b); mqtt.publish("radar/breath",b);
      Serial.printf("Respiracion: %.0f rpm\n", v); }
    radar.clearBreathRateFlag();
  }
  if (radar.hasNewDistance()) {
    float v = radar.getDistance();
    if (v > 0 && v != lastDist) { lastDist=v; changed=true;
      char b[16]; dtostrf(v,0,1,b); mqtt.publish("radar/distance",b);
      Serial.printf("Distancia: %.1f cm\n", v); }
    radar.clearDistanceFlag();
  }

  if (changed && millis() - lastPublish > 250) {
    lastPublish = millis();
    char json[128]; int flag = (lastDist > 0) ? 1 : 0;
    snprintf(json, sizeof(json),
      "{\"heart\":%.0f,\"breath\":%.0f,\"distance\":%.1f,\"flag\":%d}",
      lastHeart>0?lastHeart:0, lastBreath>=0?lastBreath:0, lastDist>0?lastDist:0, flag);
    mqtt.publish("radar/vitals", json);
  }
}
