#!/bin/bash
#############################################################
# setup-tls.sh  -  Ejecutar DENTRO del EC2 (Ubuntu)
# 1) Apunta DuckDNS a la IP publica del EC2
# 2) Genera el certificado TLS con Certbot (Let's Encrypt)
# 3) Crea el archivo .env para docker-compose
#############################################################
set -e

# ---------- CONFIG ----------
DUCKDNS_SUBDOMAIN="radarcorazon"
DUCKDNS_DOMAIN="radarcorazon.duckdns.org"
# El token NO se pone aqui (es secreto). Exportalo antes de ejecutar:
#   export DUCKDNS_TOKEN="tu-token"
#   bash setup-tls.sh
DUCKDNS_TOKEN="${DUCKDNS_TOKEN:?Define DUCKDNS_TOKEN con: export DUCKDNS_TOKEN=tu-token}"
CERT_EMAIL="admin@${DUCKDNS_DOMAIN}"
# ----------------------------

echo ">>> 1. Apuntando DuckDNS a la IP publica de este EC2..."
PUBLIC_IP=$(curl -s https://checkip.amazonaws.com)
echo "    IP publica: $PUBLIC_IP"
curl -s "https://www.duckdns.org/update?domains=${DUCKDNS_SUBDOMAIN}&token=${DUCKDNS_TOKEN}&ip=${PUBLIC_IP}"
echo ""
echo "    Esperando 30s a que propague el DNS..."
sleep 30

echo ">>> 2. Instalando Certbot..."
sudo apt-get update -y
sudo apt-get install -y certbot

echo ">>> 3. Generando certificado para ${DUCKDNS_DOMAIN}..."
echo "    (El puerto 80 debe estar abierto en el Security Group y libre.)"
sudo certbot certonly --standalone \
  -d "${DUCKDNS_DOMAIN}" \
  --non-interactive --agree-tos -m "${CERT_EMAIL}"

echo ">>> 4. Ajustando permisos de los certificados para Docker..."
sudo chmod -R 755 /etc/letsencrypt/live /etc/letsencrypt/archive

echo ">>> 5. Creando .env para docker-compose..."
cat > .env <<EOF
DUCKDNS_DOMAIN=${DUCKDNS_DOMAIN}
EOF

echo ""
echo "=============================================================="
echo " LISTO. Certificado para ${DUCKDNS_DOMAIN} generado."
echo " Siguiente paso:"
echo "   bash crear-usuario.sh <usuario> <contraseña>"
echo "   docker compose up -d"
echo "=============================================================="
