#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

// ESP A: crea la red Wi-Fi y recibe los datos del volante.
const char* SSID = "ESP_LAB";
const char* CLAVE = "12345678";
const uint16_t PUERTO = 4210;

WiFiUDP udp;
char mensaje[256];

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_AP);

  IPAddress ip(192, 168, 4, 1);
  IPAddress mascara(255, 255, 255, 0);
  WiFi.softAPConfig(ip, ip, mascara);
  if (!WiFi.softAP(SSID, CLAVE)) {
    Serial.println("ERROR: no se pudo crear la red Wi-Fi");
    return;
  }

  if (!udp.begin(PUERTO)) {
    Serial.println("ERROR: no se pudo iniciar UDP");
  }
  Serial.println("ESP A - RECEPTOR DEL VOLANTE");
  Serial.print("Red: "); Serial.println(SSID);
  Serial.print("IP: "); Serial.println(WiFi.softAPIP());
  Serial.println("Esperando datos...");
}

void loop() {
  int tamano = udp.parsePacket();
  if (tamano > 0) {
    int n = udp.read(mensaje, sizeof(mensaje) - 1);
    if (n > 0) {
      mensaje[n] = '\0';
      Serial.print("RX: ");
      Serial.println(mensaje);
    }
  }
}
