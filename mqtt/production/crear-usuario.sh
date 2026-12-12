#!/bin/bash
#############################################################
# crear-usuario.sh  -  Crea el archivo passwd de Mosquitto
# con usuario/contraseña, usando el contenedor de mosquitto.
# Uso:  bash crear-usuario.sh <usuario> <contraseña>
#############################################################
set -e

if [ $# -lt 2 ]; then
  echo "Uso: bash crear-usuario.sh <usuario> <contraseña>"
  exit 1
fi

USER="$1"
PASS="$2"
PASSWD_FILE="./mosquitto/passwd"

mkdir -p ./mosquitto

# Crea/añade el usuario usando mosquitto_passwd dentro de la imagen oficial.
docker run --rm -v "$(pwd)/mosquitto:/m" eclipse-mosquitto:2 \
  mosquitto_passwd -b -c /m/passwd "$USER" "$PASS"

# Permisos para que el contenedor (usuario mosquitto) pueda leer el archivo
sudo chmod 644 "$PASSWD_FILE" 2>/dev/null || chmod 644 "$PASSWD_FILE"

echo "Usuario '$USER' creado en $PASSWD_FILE"
echo "Reinicia el broker para aplicar:  docker compose restart mosquitto"
