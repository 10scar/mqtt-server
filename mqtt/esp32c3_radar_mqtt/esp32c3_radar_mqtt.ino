/*
 * HLK-LD6002 + ESP32-C3  ->  MQTT
 * -------------------------------
 * Version para ESP32-C3 Super Mini.
 * Lee ritmo cardiaco, respiracion y distancia del radar por UART (115200)
 * y los publica en un broker MQTT por WiFi.
 *
 * Topics publicados:
 *   radar/vitals   -> JSON  {"heart":100,"breath":18,"distance":42,"flag":1}
 *   radar/heart    -> valor suelto (bpm)
 *   radar/breath   -> valor suelto (rpm)
 *   radar/distance -> valor suelto (cm)
 *   radar/status   -> "online" (retenido)
 *
 * LIBRERIAS NECESARIAS:
 *   - PubSubClient  (by Nick O'Leary)
 *   - LD6002        (phuongnamzz)
 *
 * PLACA: "ESP32C3 Dev Module" (o la Super Mini), con:
 *   - USB CDC On Boot: Enabled   <-- IMPRESCINDIBLE (libera GPIO20 y saca
 *                                    el monitor serie por el USB nativo)
 *
 * CABLEADO (ESP32-C3):
 *   LD6002 TX0 -> ESP32-C3 GPIO10 (RX)
 *   LD6002 RX0 -> ESP32-C3 GPIO20 (TX)
 *   LD6002 P19 -> GND
 *   LD6002 3V3 -> fuente 3.3V >=1.5A (GND comun con el C3)
 *
 * NOTA ALIMENTACION: el C3 Super Mini tiene un regulador pequeño; el pico
 * del WiFi puede causar brownout. Usa una fuente USB 5V/2A y un condensador
 * de 470-1000 uF entre 5V y GND del C3 (igual que en el S3).
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include "LD6002.h"
#include "esp_wifi.h"   // para esp_wifi_set_max_tx_power

// ====================== CONFIGURACION ======================
const char* WIFI_SSID = "TU_WIFI";
const char* WIFI_PASS = "TU_PASSWORD";   // vacio "" si la red es abierta

// IP del PC/servidor donde corre el broker Mosquitto.
const char* MQTT_HOST = "192.168.0.100"; // <-- cambia por tu IP
const int   MQTT_PORT = 1883;
const char* MQTT_CLIENT_ID = "esp32c3-radar";

// Pines y baud del radar (ESP32-C3)
static const int RADAR_RX_PIN = 10;  // C3 RX  <- TX0 radar
static const int RADAR_TX_PIN = 20;  // C3 TX  -> RX0 radar
static const uint32_t RADAR_BAUD = 115200;
// ===========================================================

WiFiClient   wifiClient;
PubSubClient mqtt(wifiClient);
LD6002 radar(Serial1);

float lastHeart = -1, lastBreath = -1, lastDist = -1;
unsigned long lastPublish = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Conectando a WiFi '%s'...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  // Red abierta si la contraseña esta vacia -> begin solo con SSID.
  if (strlen(WIFI_PASS) == 0)
    WiFi.begin(WIFI_SSID);
  else
    WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Limita la potencia de TX WiFi: 44 = 11 dBm (unidades de 0.25 dBm).
  // Reduce el pico de corriente del WiFi para ayudar con el brownout.
  esp_wifi_set_max_tx_power(44);

  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(400); Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("\nWiFi OK. IP: %s\n", WiFi.localIP().toString().c_str());
  else
    Serial.println("\nFallo WiFi (reintentara).");
}

void connectMQTT() {
  if (mqtt.connected()) return;
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  Serial.printf("Conectando a MQTT %s:%d ...\n", MQTT_HOST, MQTT_PORT);
  if (mqtt.connect(MQTT_CLIENT_ID, nullptr, nullptr,
                   "radar/status", 0, true, "offline")) {
    Serial.println("MQTT conectado.");
    mqtt.publish("radar/status", "online", true);
  } else {
    Serial.printf("MQTT fallo, rc=%d (reintenta)\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== HLK-LD6002 -> MQTT (ESP32-C3) ===");
  Serial.printf("UART radar: RX=GPIO%d  TX=GPIO%d  baud=%lu\n",
                RADAR_RX_PIN, RADAR_TX_PIN, (unsigned long)RADAR_BAUD);
  Serial1.begin(RADAR_BAUD, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
  connectWiFi();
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
    if (v > 0 && v != lastHeart) {
      lastHeart = v; changed = true;
      char b[16]; dtostrf(v, 0, 0, b);
      mqtt.publish("radar/heart", b);
      Serial.printf("Corazon: %.0f bpm\n", v);
    }
    radar.clearHeartRateFlag();
  }

  if (radar.hasNewBreathRate()) {
    float v = radar.getBreathRate();
    if (v >= 0 && v != lastBreath) {
      lastBreath = v; changed = true;
      char b[16]; dtostrf(v, 0, 0, b);
      mqtt.publish("radar/breath", b);
      Serial.printf("Respiracion: %.0f rpm\n", v);
    }
    radar.clearBreathRateFlag();
  }

  if (radar.hasNewDistance()) {
    float v = radar.getDistance();
    if (v > 0 && v != lastDist) {
      lastDist = v; changed = true;
      char b[16]; dtostrf(v, 0, 1, b);
      mqtt.publish("radar/distance", b);
      Serial.printf("Distancia: %.1f cm\n", v);
    }
    radar.clearDistanceFlag();
  }

  if (changed && millis() - lastPublish > 250) {
    lastPublish = millis();
    char json[128];
    int flag = (lastDist > 0) ? 1 : 0;
    snprintf(json, sizeof(json),
      "{\"heart\":%.0f,\"breath\":%.0f,\"distance\":%.1f,\"flag\":%d}",
      lastHeart > 0 ? lastHeart : 0,
      lastBreath >= 0 ? lastBreath : 0,
      lastDist > 0 ? lastDist : 0, flag);
    mqtt.publish("radar/vitals", json);
  }
}
