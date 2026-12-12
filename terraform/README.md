# Despliegue del broker MQTT en AWS EC2 (Terraform)

Crea una instancia EC2 (capa gratis) con **Elastic IP fija**, firewall con los
puertos del broker, y Docker ya instalado. Luego subes la carpeta `mqtt/` y
levantas Mosquitto + el dashboard.

## Requisitos previos

1. **Cuenta AWS** con la capa gratis.
2. **Terraform** instalado (`terraform -version`).
3. **AWS CLI** configurado con tus credenciales:
   ```bash
   aws configure
   ```
   (Access Key, Secret Key, región `us-east-1`.)
4. **Clave SSH**. Si no tienes:
   ```bash
   ssh-keygen -t rsa -b 4096
   ```
   (Deja la ruta por defecto `~/.ssh/id_rsa`.)

## 1. Crear la infraestructura

Desde esta carpeta (`terraform/`):

```bash
terraform init
terraform plan
terraform apply
```

Al terminar, Terraform imprime:
- **elastic_ip**  -> la IP publica fija (usala en el ESP32 y el dashboard)
- **ssh_command** -> como conectarte: `ssh ubuntu@<IP>`
- **dashboard_url** -> `http://<IP>:8080`

## 2. Subir el proyecto MQTT a la instancia

Desde la carpeta `final/` (la que contiene `mqtt/`):

```bash
# copia la carpeta mqtt/ a la instancia (usa la Elastic IP que te dio terraform)
scp -r mqtt ubuntu@<ELASTIC_IP>:/home/ubuntu/
```

## 3. Levantar Mosquitto + dashboard en la instancia

```bash
ssh ubuntu@<ELASTIC_IP>
cd mqtt
docker compose up -d
docker compose ps
```

(La primera vez, Docker tarda un poco en instalarse por el user_data; si
`docker` no responde al conectar, espera 1-2 minutos y reintenta.)

## 4. Apuntar los ESP32 y el dashboard a la Elastic IP

- **ESP32 del radar** (`mqtt/esp32_radar_mqtt/`): pon `MQTT_HOST = "<ELASTIC_IP>"`.
- **ESP32 suscriptor** (`mqtt/esp32_subscriber/`): pon `MQTT_HOST = "<ELASTIC_IP>"`.
- **Dashboard**: se conecta solo al host desde el que se abre; entra a
  `http://<ELASTIC_IP>:8080`.

## 5. Destruir todo (para no gastar)

```bash
terraform destroy
```

## Notas de costos (capa gratis)

- **EC2 t3.micro**: gratis 12 meses (750 h/mes).
- **Elastic IP**: gratis **mientras este asociada a una instancia encendida**.
  Si paras la instancia pero mantienes la EIP reservada, AWS la cobra.
- **Disco 30 GB gp3**: dentro de la capa gratis.

## Seguridad

- El Security Group abre MQTT (1883) a `0.0.0.0/0`. Para produccion:
  - Activa **usuario/contraseña** en Mosquitto (ver `mqtt/README.md`).
  - Mejor aun, usa **TLS (8883)** con un dominio (DuckDNS) + Certbot.
- Restringe SSH a tu IP: cambia `ssh_allowed_cidr` en `variables.tf` a `TU_IP/32`.
