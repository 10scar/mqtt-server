#!/bin/bash
#############################################################
# crear-usuario.sh  -  Crea DOS usuarios de Mosquitto:
#   - publicador (ESP32): puede publicar y suscribir
#   - lector (dashboard): SOLO puede suscribirse a radar/#
# y genera el archivo ACL que aplica esos permisos.
#
# Uso:
#   bash crear-usuario.sh <pub_user> <pub_pass> <sub_user> <sub_pass>
#
# Ejemplo:
#   bash crear-usuario.sh esp32pub claveEsp dashboard claveWeb
#############################################################
set -e

if [ $# -lt 4 ]; then
  echo "Uso: bash crear-usuario.sh <pub_user> <pub_pass> <sub_user> <sub_pass>"
  echo "  pub_user  -> usuario del ESP32 (publica)"
  echo "  sub_user  -> usuario del dashboard (solo lectura)"
  exit 1
fi

PUB_USER="$1"; PUB_PASS="$2"
SUB_USER="$3"; SUB_PASS="$4"
mkdir -p ./mosquitto

echo ">>> Creando usuario PUBLICADOR (ESP32): $PUB_USER"
docker run --rm -v "$(pwd)/mosquitto:/m" eclipse-mosquitto:2 \
  mosquitto_passwd -b -c /m/passwd "$PUB_USER" "$PUB_PASS"

echo ">>> Creando usuario LECTOR (dashboard): $SUB_USER"
docker run --rm -v "$(pwd)/mosquitto:/m" eclipse-mosquitto:2 \
  mosquitto_passwd -b /m/passwd "$SUB_USER" "$SUB_PASS"

echo ">>> Generando archivo ACL (permisos)..."
cat > ./mosquitto/acl <<EOF
# Publicador (ESP32): acceso total a radar/#
user $PUB_USER
topic readwrite radar/#

# Lector (dashboard): SOLO lectura de radar/#
user $SUB_USER
topic read radar/#
EOF

# Permisos para que el contenedor (usuario mosquitto) lea los archivos
sudo chmod 644 ./mosquitto/passwd ./mosquitto/acl 2>/dev/null || chmod 644 ./mosquitto/passwd ./mosquitto/acl

echo ""
echo "=============================================================="
echo " Usuarios creados:"
echo "   PUBLICADOR (ESP32)  : $PUB_USER   (publica y lee radar/#)"
echo "   LECTOR (dashboard)  : $SUB_USER   (SOLO lee radar/#)"
echo ""
echo " Pon el LECTOR en el .env del dashboard, y el PUBLICADOR en el ESP32."
echo " Reinicia el broker:  docker compose restart mosquitto"
echo "=============================================================="
