#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <stdlib.h>
#include <math.h>

// ==========================================
// CONFIGURACION WIFI Y UDP
// ==========================================

const char* ssid = "BALANZA_WIFI";
const char* password = "12345678";

const unsigned int puertoUDP = 4210;

WiFiUDP udp;

// ==========================================
// VARIABLES GLOBALES
// ==========================================

char mensaje[32];

float peso_kg = 0.0;
float peso_gr = 0.0;

bool lecturaValida = false;

unsigned long numeroMuestra = 0;
unsigned long ultimaLectura = 0;

const unsigned long TIMEOUT = 6000;

// ==========================================
// CONFIGURACION INICIAL
// ==========================================

void setup() {

  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("================================");
  Serial.println(" ESP32 - RECEPTOR UDP");
  Serial.println("================================");

  // Crear punto de acceso WiFi
  WiFi.mode(WIFI_AP);

  WiFi.softAP(ssid, password);

  Serial.print("Red WiFi: ");
  Serial.println(ssid);

  Serial.print("Direccion IP: ");
  Serial.println(WiFi.softAPIP());

  // Iniciar receptor UDP
  udp.begin(puertoUDP);

  Serial.print("Puerto UDP: ");
  Serial.println(puertoUDP);

  Serial.println("Esperando datos...");
}

// ==========================================
// RECIBIR PESO POR UDP
// ==========================================

void recibirPeso() {

  int cantidad = udp.parsePacket();

  if (cantidad <= 0) {

    return;
  }

  // Descartar paquetes demasiado largos
  if (cantidad >= sizeof(mensaje)) {

    while (udp.available()) {
      udp.read();
    }

    return;
  }

  int longitud = udp.read(
    mensaje, sizeof(mensaje) - 1
  );

  if (longitud <= 0) {

    return;
  }

  mensaje[longitud] = '\0';

  // Convertir texto a valor numerico
  char* fin;

  float valor = strtof(mensaje, &fin);

  // Validar dato recibido
  if (fin == mensaje ||
      *fin != '\0' ||
      !isfinite(valor) ||
      fabs(valor) > 70.0) {

    Serial.println("Dato no valido");
    return;
  }

  // Actualizar variables
  peso_kg = valor;
  peso_gr = peso_kg * 1000.0;

  lecturaValida = true;

  numeroMuestra++;

  ultimaLectura = millis();

  // Mostrar medicion
  Serial.print("Muestra: ");
  Serial.print(numeroMuestra);

  Serial.print(" | Peso recibido: ");
  Serial.print(peso_kg, 3);
  Serial.print(" kg");

  Serial.print(" | ");
  Serial.print(peso_gr, 0);
  Serial.println(" g");
}

// ==========================================
// VERIFICAR COMUNICACION
// ==========================================

void verificarComunicacion() {

  if (lecturaValida &&
      millis() - ultimaLectura > TIMEOUT) {

    lecturaValida = false;

    Serial.println("Comunicacion interrumpida");
  }
}

// ==========================================
// PROGRAMA PRINCIPAL
// ==========================================

void loop() {

  recibirPeso();

  verificarComunicacion();

  delay(1);
}