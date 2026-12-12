/*
 * TEST MINIMO - Solo serial, sin WiFi, sin MQTT, sin radar.
 * --------------------------------------------------------
 * Sirve para descartar problemas: si esto corre estable (sin resets ni
 * brownout), el ESP32 y su alimentacion basica estan OK.
 *
 * Imprime un latido con contador y tiempo cada segundo.
 * Si ves que el contador se reinicia a 0 o aparece "Brownout", hay un
 * problema de alimentacion/arranque del propio ESP32.
 */

#include <Arduino.h>

unsigned long bootCount = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("==============================================");
  Serial.println("  TEST MINIMO ESP32  (solo serial)");
  Serial.println("  Sin WiFi / sin MQTT / sin radar");
  Serial.println("==============================================");
  Serial.printf("Motivo de arranque (reset reason): %d\n",
                (int)esp_reset_reason());
  Serial.println("Si el contador reinicia a 0 solo = hubo un reset.");
}

void loop() {
  static unsigned long n = 0;
  n++;
  Serial.printf("[latido %lu]  t=%lu ms  heap libre=%u bytes\n",
                n, millis(), (unsigned)ESP.getFreeHeap());
  delay(1000);
}
