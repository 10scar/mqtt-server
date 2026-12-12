# PRODUCCION — Broker MQTT en EC2 con TLS (DuckDNS)

Broker Mosquitto con **TLS + usuario/contraseña**, accesible desde internet en
`radarcorazon.duckdns.org`, más el dashboard web. Para desplegar en el EC2
creado con Terraform (ver `../../terraform/`).

> **Local vs Producción:**
> - **Local** (sin TLS, sin auth): carpeta `mqtt/` raíz (`docker-compose.yml`,
>   `web/`, `esp32_radar_mqtt/`). No se toca, sigue funcionando en tu PC.
> - **Producción** (esta carpeta): TLS + auth, pensado para el EC2.

## Arquitectura

```
ESP32 ──MQTT+TLS(8883, user/pass)──► EC2 (radarcorazon.duckdns.org)
                                        │  Mosquitto
Navegador ──WSS(8884, user/pass)────────┘  + nginx (dashboard :8080)
```

## Pasos en el EC2

### 0. Subir esta carpeta al EC2
Desde tu PC (usa la Elastic IP que dio Terraform):
```bash
scp -r mqtt/production ubuntu@<ELASTIC_IP>:/home/ubuntu/
```

### 1. Apuntar DuckDNS + generar el certificado TLS
```bash
ssh ubuntu@<ELASTIC_IP>
cd production
bash setup-tls.sh
```
Esto actualiza `radarcorazon.duckdns.org` a la IP del EC2 y genera el
certificado Let's Encrypt. (El puerto 80 debe estar abierto — ya lo está en el
Security Group de Terraform.)

### 2. Crear los DOS usuarios del broker (publicador + lector)
```bash
# bash crear-usuario.sh <pub_user> <pub_pass> <sub_user> <sub_pass>
bash crear-usuario.sh esp32pub claveEsp dashboard claveWeb
```
- **esp32pub** (publicador): lo usa el ESP32. Puede publicar y leer `radar/#`.
- **dashboard** (lector): lo usa la web. SOLO puede leer `radar/#` (no publica).

Esto crea tambien el archivo `acl` con los permisos.

### 2b. Configurar el .env del dashboard (usuario LECTOR)
```bash
cp .env.example .env
nano .env      # pon DASH_USER=dashboard y DASH_PASS=claveWeb
```
El dashboard tomara esas credenciales automaticamente (no se piden en la UI).
Como es un usuario de SOLO lectura, aunque alguien las vea en el navegador,
solo podra mirar los datos, no publicar ni dañar nada.

### 3. Levantar el broker + dashboard
```bash
docker compose up -d
docker compose ps
```

## Conectar los dispositivos

### ESP32 del radar (`esp32_radar_prod/`)
Edita y pon tus credenciales:
```cpp
const char* MQTT_HOST = "radarcorazon.duckdns.org";
const int   MQTT_PORT = 8883;
const char* MQTT_USER = "miusuario";
const char* MQTT_PASS = "miclave_segura";
```
Sube el sketch (necesita WiFi con salida a internet).

### Dashboard web
- Local rápido: abre `http://<ELASTIC_IP>:8080`, escribe host
  `radarcorazon.duckdns.org`, puerto `8884`, tu usuario y clave, y "Conectar".
- Publicado en AWS Amplify: sube el contenido de `web/` a Amplify. Como Amplify
  sirve HTTPS, la conexion WSS (8884) con TLS valido funcionara sin avisos.

### ESP32 suscriptor (segundo ESP32)
Usa `../esp32_subscriber/` pero para TLS cambia a `WiFiClientSecure` + puerto
8883 + usuario/clave (mismo patron que `esp32_radar_prod`). Pídeme la version
TLS del suscriptor si la necesitas.

## Probar desde el EC2 (sin ESP32)
```bash
# publicar
docker exec mqtt-broker-prod mosquitto_pub --cafile /mosquitto/certs/fullchain.pem \
  -h radarcorazon.duckdns.org -p 8883 -u miusuario -P miclave \
  -t radar/vitals -m '{"heart":80,"breath":15,"distance":45,"flag":1}'

# suscribirse
docker exec mqtt-broker-prod mosquitto_sub --cafile /mosquitto/certs/fullchain.pem \
  -h radarcorazon.duckdns.org -p 8883 -u miusuario -P miclave -t 'radar/#' -v
```

## Renovacion del certificado
El servicio `certbot-renew` del compose renueva automaticamente cada 90 dias.

## Seguridad
- `allow_anonymous false` + `password_file`: nadie entra sin usuario/clave.
- TLS en 8883 (MQTT) y 8884 (WSS): trafico cifrado.
- El token de DuckDNS esta en `setup-tls.sh`: no subas este archivo a repos
  publicos.
