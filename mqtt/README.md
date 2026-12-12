# HLK-LD6002 → MQTT → Dashboard web (Docker)

Sistema completo: el ESP32 lee el radar de vitales y publica los datos en un
broker MQTT (Mosquitto en Docker). Una página web se suscribe por
MQTT-WebSockets y muestra ritmo cardiaco, respiración y distancia en vivo.

```
 ESP32 + HLK-LD6002 ──MQTT(1883)──▶ Mosquitto ──WebSocket(9001)──▶ Navegador
                                     (Docker)         │
                                  nginx (web) ────────┘ sirve el dashboard (8080)
```

## Componentes

| Servicio | Puerto | Para qué |
|---|---|---|
| **mosquitto** | 1883 | MQTT nativo — lo usa el **ESP32** |
| **mosquitto** | 9001 | MQTT sobre WebSockets — lo usa el **navegador** |
| **web (nginx)** | 8080 | sirve la página del dashboard |

## 1. Levantar el broker y la web (Docker)

Desde esta carpeta (`mqtt/`):

```bash
docker compose up -d
```

Comprobar que corren:
```bash
docker compose ps
```

Parar todo:
```bash
docker compose down
```

Ver logs del broker:
```bash
docker compose logs -f mosquitto
```

## 2. Abrir el dashboard

En el navegador del PC:
```
http://localhost:8080
```
Desde otro dispositivo en la misma red (móvil, etc.):
```
http://10.203.166.109:8080
```
(La página se conecta al broker por WebSocket en el puerto 9001 del mismo host.)

## 3. Firmware del ESP32

Carpeta `esp32_radar_mqtt/`. Antes de subirlo:

1. Instala la librería **PubSubClient** (Arduino IDE → Library Manager → "PubSubClient" de Nick O'Leary).
2. La librería **LD6002** ya está instalada.
3. Verifica la config al inicio del `.ino`:
   - `WIFI_SSID = "TU_WIFI"`
   - `WIFI_PASS = "TU_PASSWORD"`
   - `MQTT_HOST = "192.168.0.100"`  ← IP de este PC (donde corre Docker)
4. Placa: **ESP32S3**, con **USB CDC On Boot: Enabled**.
5. Sube el sketch.

El ESP32, al arrancar, se conecta al WiFi, luego al broker MQTT, y empieza a
publicar los vitales del radar.

### Cableado del radar (recordatorio)
| LD6002 | ESP32-S3 |
|---|---|
| TX0 | GPIO4 |
| RX0 | GPIO5 |
| P19 | GND |
| 3V3 | fuente 3.3V **≥1.5A** (GND común) |

> IMPORTANTE: el radar necesita un pico de ~1.2A al arrancar. Usa una fuente de
> 3.3V con ≥1.5A y **GND común** con el ESP32. Evita condensadores grandes en la
> línea 3V3 (retrasan el arranque de la aplicación del radar).

## 4. Topics MQTT

| Topic | Contenido |
|---|---|
| `radar/vitals` | JSON: `{"heart":100,"breath":18,"distance":42,"flag":1}` |
| `radar/heart` | ritmo cardiaco (bpm) |
| `radar/breath` | respiración (rpm) |
| `radar/distance` | distancia (cm) |
| `radar/status` | `online` / `offline` (retenido) |

## 5. Probar el MQTT sin el ESP32 (opcional)

Publicar un valor de prueba y verlo en el dashboard:
```bash
docker exec -it mqtt-broker mosquitto_pub -t radar/vitals \
  -m '{"heart":88,"breath":16,"distance":50,"flag":1}'
```
Suscribirse para ver todo lo que llega:
```bash
docker exec -it mqtt-broker mosquitto_sub -t 'radar/#' -v
```

## Notas de seguridad

Este montaje usa `allow_anonymous true` (sin usuario/contraseña) porque es para
red local. Para exponerlo fuera de tu red, configura autenticación en
`mosquitto/config/mosquitto.conf` (directiva `password_file`) y usa TLS.
