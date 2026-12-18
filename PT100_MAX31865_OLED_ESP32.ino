#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MAX31865.h>

//--------------------------------------------------
// Pantalla OLED SSD1306 128x64 por I2C
//--------------------------------------------------
#define ANCHO_PANTALLA 128
#define ALTO_PANTALLA  64
#define OLED_RESET     -1
#define DIRECCION_OLED 0x3C

Adafruit_SSD1306 pantalla(
  ANCHO_PANTALLA,
  ALTO_PANTALLA,
  &Wire,
  OLED_RESET
);

//--------------------------------------------------
// MAX31865 -> ESP32
//--------------------------------------------------
// Si tu CS fisico sigue conectado a P27, deja MAX_CS = 27.
#define MAX_CS    27
#define MAX_MOSI  23
#define MAX_MISO  19
#define MAX_CLK   18

// SPI por software
Adafruit_MAX31865 max31865 =
  Adafruit_MAX31865(MAX_CS, MAX_MOSI, MAX_MISO, MAX_CLK);

//--------------------------------------------------
// PT100
//--------------------------------------------------
#define RNOMINAL 100.0
#define RREF     431.0

void mostrarErrorOLED(uint8_t fault) {
  pantalla.clearDisplay();
  pantalla.setTextColor(SSD1306_WHITE);

  pantalla.setTextSize(1);
  pantalla.setCursor(0, 0);
  pantalla.println("PT100 / MAX31865");

  pantalla.setTextSize(2);
  pantalla.setCursor(8, 22);
  pantalla.println("ERROR");

  pantalla.setTextSize(1);
  pantalla.setCursor(0, 50);
  pantalla.print("Fallo: 0x");
  pantalla.println(fault, HEX);

  pantalla.display();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("=== ESP32 + MAX31865 + PT100 + OLED ===");

  // I2C de la OLED
  // SDA = GPIO21
  // SCL = GPIO22
  Wire.begin(22, 21);

  // Iniciar OLED
  if (!pantalla.begin(SSD1306_SWITCHCAPVCC, DIRECCION_OLED)) {
    Serial.println("ERROR: no se detecta la pantalla OLED.");

    while (true) {
      delay(1000);
    }
  }

  pantalla.clearDisplay();
  pantalla.setTextColor(SSD1306_WHITE);

  pantalla.setTextSize(1);
  pantalla.setCursor(0, 0);
  pantalla.println("ESP32 + PT100");

  pantalla.setCursor(0, 20);
  pantalla.println("Iniciando MAX31865...");

  pantalla.display();

  // PT100 de 3 hilos
  max31865.begin(MAX31865_3WIRE);
  max31865.clearFault();

  delay(1200);
}

void loop() {
  //------------------------------------------------
  // Leer MAX31865
  //------------------------------------------------
  uint16_t rtd = max31865.readRTD();

  float ratio = (float)rtd / 32768.0;
  float resistencia = RREF * ratio;
  float temperatura = max31865.temperature(RNOMINAL, RREF);

  //------------------------------------------------
  // Verificar fallos
  //------------------------------------------------
  uint8_t fault = max31865.readFault();

  if (fault) {
    Serial.print("FALLO MAX31865: 0x");
    Serial.println(fault, HEX);

    if (fault & MAX31865_FAULT_HIGHTHRESH)
      Serial.println("RTD High Threshold");

    if (fault & MAX31865_FAULT_LOWTHRESH)
      Serial.println("RTD Low Threshold");

    if (fault & MAX31865_FAULT_REFINLOW)
      Serial.println("REFIN- > 0.85 x Bias");

    if (fault & MAX31865_FAULT_REFINHIGH)
      Serial.println("REFIN- < 0.85 x Bias - FORCE- abierto");

    if (fault & MAX31865_FAULT_RTDINLOW)
      Serial.println("RTDIN- < 0.85 x Bias - FORCE- abierto");

    if (fault & MAX31865_FAULT_OVUV)
      Serial.println("Sobre/subtension");

    mostrarErrorOLED(fault);

    max31865.clearFault();
    delay(1000);
    return;
  }

  //------------------------------------------------
  // Monitor Serie
  //------------------------------------------------
  Serial.print("RTD raw: ");
  Serial.print(rtd);

  Serial.print(" | Resistencia: ");
  Serial.print(resistencia, 2);
  Serial.print(" ohm");

  Serial.print(" | Temperatura: ");
  Serial.print(temperatura, 2);
  Serial.println(" C");

  //------------------------------------------------
  // Pantalla OLED
  //------------------------------------------------
  pantalla.clearDisplay();
  pantalla.setTextColor(SSD1306_WHITE);

  // Encabezado
  pantalla.setTextSize(1);
  pantalla.setCursor(0, 0);
  pantalla.println("PT100 - Temperatura");

  // Temperatura grande
  pantalla.setTextSize(2);
  pantalla.setCursor(5, 20);
  pantalla.print(temperatura, 1);
  pantalla.print(" C");

  // Resistencia
  pantalla.setTextSize(1);
  pantalla.setCursor(0, 48);
  pantalla.print("R: ");
  pantalla.print(resistencia, 2);
  pantalla.print(" ohm");

  pantalla.display();

  delay(1000);
}
