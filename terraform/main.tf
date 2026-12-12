#############################################
# Terraform: EC2 + Elastic IP para el broker
# MQTT (Mosquitto) + dashboard del radar.
#############################################

terraform {
  required_version = ">= 1.3"
  required_providers {
    aws = {
      source  = "hashicorp/aws"
      version = "~> 5.0"
    }
  }
}

provider "aws" {
  region = var.aws_region
}

# ---------- Red por defecto (usamos la VPC default) ----------
data "aws_vpc" "default" {
  default = true
}

# ---------- AMI de Ubuntu 22.04 (ultima, oficial de Canonical) ----------
data "aws_ami" "ubuntu" {
  most_recent = true
  owners      = ["099720109477"] # Canonical

  filter {
    name   = "name"
    values = ["ubuntu/images/hvm-ssd/ubuntu-jammy-22.04-amd64-server-*"]
  }
  filter {
    name   = "virtualization-type"
    values = ["hvm"]
  }
}

# ---------- Par de claves SSH ----------
# Usa tu clave publica local (~/.ssh/id_rsa.pub). Generala con:
#   ssh-keygen -t rsa -b 4096
resource "aws_key_pair" "radar_key" {
  key_name   = "${var.project_name}-key"
  public_key = file(var.ssh_public_key_path)
}

# ---------- Security Group (firewall) ----------
resource "aws_security_group" "radar_sg" {
  name        = "${var.project_name}-sg"
  description = "Puertos para SSH, MQTT, WebSocket y dashboard web"
  vpc_id      = data.aws_vpc.default.id

  # SSH (administracion)
  ingress {
    description = "SSH"
    from_port   = 22
    to_port     = 22
    protocol    = "tcp"
    cidr_blocks = [var.ssh_allowed_cidr] # restringe a tu IP si quieres
  }

  # MQTT nativo (ESP32)
  ingress {
    description = "MQTT"
    from_port   = 1883
    to_port     = 1883
    protocol    = "tcp"
    cidr_blocks = ["0.0.0.0/0"]
  }

  # MQTT sobre TLS (ESP32, cuando actives TLS)
  ingress {
    description = "MQTT TLS"
    from_port   = 8883
    to_port     = 8883
    protocol    = "tcp"
    cidr_blocks = ["0.0.0.0/0"]
  }

  # MQTT sobre WebSocket (dashboard en navegador)
  ingress {
    description = "MQTT WebSocket"
    from_port   = 9001
    to_port     = 9001
    protocol    = "tcp"
    cidr_blocks = ["0.0.0.0/0"]
  }

  # Dashboard web (HTTP)
  ingress {
    description = "Dashboard HTTP"
    from_port   = 8080
    to_port     = 8080
    protocol    = "tcp"
    cidr_blocks = ["0.0.0.0/0"]
  }

  # HTTP/HTTPS (para TLS/Certbot futuro)
  ingress {
    description = "HTTP"
    from_port   = 80
    to_port     = 80
    protocol    = "tcp"
    cidr_blocks = ["0.0.0.0/0"]
  }
  ingress {
    description = "HTTPS"
    from_port   = 443
    to_port     = 443
    protocol    = "tcp"
    cidr_blocks = ["0.0.0.0/0"]
  }

  # Salida: todo permitido
  egress {
    from_port   = 0
    to_port     = 0
    protocol    = "-1"
    cidr_blocks = ["0.0.0.0/0"]
  }

  tags = { Name = "${var.project_name}-sg" }
}

# ---------- Instancia EC2 ----------
resource "aws_instance" "radar_broker" {
  ami                    = data.aws_ami.ubuntu.id
  instance_type          = var.instance_type
  key_name               = aws_key_pair.radar_key.key_name
  vpc_security_group_ids = [aws_security_group.radar_sg.id]

  # Disco 30 GB gp3 (dentro de capa gratis)
  root_block_device {
    volume_size = 30
    volume_type = "gp3"
  }

  # Script de arranque: instala Docker y docker compose
  user_data = <<-EOF
    #!/bin/bash
    set -e
    apt-get update -y
    apt-get install -y ca-certificates curl gnupg
    install -m 0755 -d /etc/apt/keyrings
    curl -fsSL https://download.docker.com/linux/ubuntu/gpg | gpg --dearmor -o /etc/apt/keyrings/docker.gpg
    chmod a+r /etc/apt/keyrings/docker.gpg
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.gpg] https://download.docker.com/linux/ubuntu $(. /etc/os-release && echo $VERSION_CODENAME) stable" > /etc/apt/sources.list.d/docker.list
    apt-get update -y
    apt-get install -y docker-ce docker-ce-cli containerd.io docker-compose-plugin
    usermod -aG docker ubuntu
    systemctl enable docker
    systemctl start docker
    mkdir -p /home/ubuntu/mqtt
    chown ubuntu:ubuntu /home/ubuntu/mqtt
  EOF

  tags = { Name = "${var.project_name}-broker" }
}

# ---------- Elastic IP (IP publica fija) ----------
resource "aws_eip" "radar_eip" {
  domain   = "vpc"
  instance = aws_instance.radar_broker.id
  tags     = { Name = "${var.project_name}-eip" }
}
