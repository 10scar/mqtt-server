variable "aws_region" {
  description = "Region de AWS (usa una de capa gratis, ej. us-east-1)"
  type        = string
  default     = "us-east-1"
}

variable "project_name" {
  description = "Prefijo para nombrar los recursos"
  type        = string
  default     = "radar-mqtt"
}

variable "instance_type" {
  description = "Tipo de instancia (capa gratis: t2.micro o t3.micro)"
  type        = string
  default     = "t3.micro"
}

variable "ssh_public_key_path" {
  description = "Ruta a tu clave publica SSH"
  type        = string
  default     = "~/.ssh/id_rsa.pub"
}

variable "ssh_allowed_cidr" {
  description = "CIDR permitido para SSH. '0.0.0.0/0' = cualquiera (mejor pon TU_IP/32)"
  type        = string
  default     = "0.0.0.0/0"
}
