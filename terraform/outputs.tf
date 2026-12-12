output "elastic_ip" {
  description = "IP publica fija (Elastic IP) del broker. Usa esta en el ESP32 y el dashboard."
  value       = aws_eip.radar_eip.public_ip
}

output "public_dns" {
  description = "DNS publico de la instancia EC2"
  value       = aws_instance.radar_broker.public_dns
}

output "ssh_command" {
  description = "Comando para conectarte por SSH a la instancia"
  value       = "ssh ubuntu@${aws_eip.radar_eip.public_ip}"
}

output "dashboard_url" {
  description = "URL del dashboard una vez desplegado el docker"
  value       = "http://${aws_eip.radar_eip.public_ip}:8080"
}
