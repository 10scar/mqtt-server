/*
 * ESP32 SUSCRIPTOR  (segundo ESP32, SIN radar)
 * --------------------------------------------
 * Se conecta al broker MQTT y se SUSCRIBE a radar/#.
 * Imprime por serial todos los datos que publica el ESP32 del radar.
 * No necesita radar ni ningun hardware extra: solo recibe y muestra.
 *
 * LIBRERIA: PubSubClient (Nick O'Leary)
 * PLACA: ESP32S3 (o C3), "USB CDC On Boot: Enabled".
 */

#include <WiFi.h>
#include <PubSubClient.h>

// ==================== CONFIGURA ESTO ====================
const char* WIFI_SSID = "UNAL";
const char* WIFI_PASS = "";              // vacio = red abierta

// Broker: pon la Elastic IP del EC2 (o la IP local del PC para pruebas).
const char* MQTT_HOST = "CAMBIA_POR_LA_ELASTIC_IP";
const int   MQTT_PORT = 1883;            // 1883 = MQTT normal (sin TLS)
const char* MQTT_USER = "";              // vacio si el broker es anonimo
const char* MQTT_PASS = "";
const char* MQTT_CLIENT_ID = "esp32-subscriber";
// =======================================================

WiFiClient   wifiClient;
PubSubClient mqtt(wifiClient);

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Conectando a WiFi '%s'...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  if (strlen(WIFI_PASS) == 0) WiFi.begin(WIFI_SSID);
  else                        WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(400); Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("\nWiFi OK. IP: %s\n", WiFi.localIP().toString().c_str());
  else
    Serial.println("\nFallo WiFi (reintentara).");
}

// Callback: se ejecuta cada vez que llega un mensaje de un topic suscrito.
void onMessage(char* topic, byte* payload, unsigned int len) {
  char msg[256];
  unsigned int n = (len < sizeof(msg) - 1) ? len : sizeof(msg) - 1;
  memcpy(msg, payload, n);
  msg[n] = '\0';
  Serial.printf("[%s] %s\n", topic, msg);
}

void connectMQTT() {
  if (mqtt.connected()) return;
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  Serial.printf("Conectando a MQTT %s:%d ...\n", MQTT_HOST, MQTT_PORT);

  bool ok;
  if (strlen(MQTT_USER) == 0)
    ok = mqtt.connect(MQTT_CLIENT_ID);
  else
    ok = mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS);

  if (ok) {
    Serial.println("MQTT conectado. Suscribiendo a radar/#");
    mqtt.subscribe("radar/#");
  } else {
    Serial.printf("MQTT fallo, rc=%d (reintenta)\n", mqtt.state());
    delay(1500);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== ESP32 SUSCRIPTOR (muestra datos del radar por serial) ===");
  connectWiFi();
  connectMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();
}
