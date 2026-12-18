/*
  SICK S3000 - Paso 6: salida continua para visualizador Python, protocolo 1.03.
  ESP32-WROOM-32: UART2 RX GPIO16, TX GPIO17 en reposo.
  RS-422 a 38400 8N1 mediante la cadena de conversores ya ensayada.
  USB / monitor serie a 230400. No envia comandos al S3000.
  Emite DIST_CM y FLAGS de cada barrido con CRC valido, sin comandos.
  Solo adquisicion experimental. No usar para funciones de seguridad.
*/
#include <Arduino.h>
#include <driver/uart.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#if defined(__has_include)
  #if __has_include(<esp_idf_version.h>)
    #include <esp_idf_version.h>
  #endif
#endif

static const uart_port_t PORT = UART_NUM_2;
static const int RX_PIN = 16, TX_PIN = 17;
static const uint32_t BAUD = 38400, USB_BAUD = 230400;
static const size_t FRAME_LEN = 1548, POINTS = 761;
static const uint8_t HEADER[] = {0,0,0,0,0,0,0x03,0x04};
static uint8_t stream[FRAME_LEN + 512];
static size_t used = 0;
static QueueHandle_t events = nullptr;
static bool ready = false;
// Dos filas: 761 distancias (0..8191) y 761 flags (0..7).
// Maximo: 761*(5+2) + cabeceras + LF; 5500 bytes son suficientes.
static char usbLine[5500];
static uint32_t good = 0, badCRC = 0, badFormat = 0;
static uint32_t breaks = 0, uartErrors = 0;

uint16_t le16(const uint8_t *p) {
  return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}
uint32_t le32(const uint8_t *p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
         (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= uint16_t(*p++) << 8;
    for (int k = 0; k < 8; k++)
      crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
  }
  return crc;
}

bool startReceiver() {
  uart_config_t cfg = {};
  cfg.baud_rate = BAUD;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
#if defined(ESP_IDF_VERSION_MAJOR) && ESP_IDF_VERSION_MAJOR >= 4
  cfg.source_clk = UART_SCLK_APB;
#endif
  esp_err_t rc = uart_param_config(PORT, &cfg);
  if (rc == ESP_OK) rc = uart_set_pin(PORT, TX_PIN, RX_PIN,
                                      UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  if (rc == ESP_OK) rc = uart_driver_install(PORT, 8192, 0, 128, &events, 0);
  if (rc != ESP_OK) {
    Serial.printf("Error instalando UART2: %d\n", int(rc));
    return false;
  }
  uart_flush_input(PORT);
  xQueueReset(events);
  return true;
}

void countEvents() {
  uart_event_t e;
  while (xQueueReceive(events, &e, 0) == pdTRUE) {
    switch (e.type) {
      case UART_DATA: break;
      case UART_BREAK: ++breaks; break;
      case UART_FIFO_OVF:
      case UART_BUFFER_FULL:
        ++uartErrors;
        uart_flush_input(PORT);
        xQueueReset(events);
        used = 0;
        break;
      default: ++uartErrors; break;
    }
  }
}

void removeBytes(size_t n) {
  memmove(stream, stream + n, used - n);
  used -= n;
}

uint16_t pointWord(const uint8_t *p, size_t i) {
  return le16(p + 24 + 2 * i);
}

void showScan(const uint8_t *p) {
  const uint32_t scan = le32(p + 14);
  const uint16_t a = pointWord(p, 0);
  const uint16_t b = pointWord(p, 380);
  const uint16_t c = pointWord(p, 760);
  Serial.printf("scan=%lu N=761 inicio=%u cm centro=%u cm final=%u cm flags=%u/%u/%u estado=%04X CRC=OK OK=%lu CRCerr=%lu FMTerr=%lu BREAK=%lu UARTerr=%lu\n",
    (unsigned long)scan, unsigned(a & 0x1FFF), unsigned(b & 0x1FFF),
    unsigned(c & 0x1FFF), unsigned(a >> 13), unsigned(b >> 13), unsigned(c >> 13),
    unsigned(le16(p + 12)), (unsigned long)good, (unsigned long)badCRC,
    (unsigned long)badFormat, (unsigned long)breaks, (unsigned long)uartErrors);
  // Construye las dos filas en RAM para evitar cientos de escrituras USB.
  size_t pos = 0;
  int n = snprintf(usbLine, sizeof(usbLine), "DIST_CM,%lu", (unsigned long)scan);
  if (n < 0 || size_t(n) >= sizeof(usbLine)) return;
  pos = size_t(n);
  for (size_t i = 0; i < POINTS; ++i) {
    n = snprintf(usbLine + pos, sizeof(usbLine) - pos, ",%u",
                 unsigned(pointWord(p, i) & 0x1FFF));
    if (n < 0 || size_t(n) >= sizeof(usbLine) - pos) return;
    pos += size_t(n);
  }
  n = snprintf(usbLine + pos, sizeof(usbLine) - pos, "\nFLAGS,%lu", (unsigned long)scan);
  if (n < 0 || size_t(n) >= sizeof(usbLine) - pos) return;
  pos += size_t(n);
  for (size_t i = 0; i < POINTS; ++i) {
    n = snprintf(usbLine + pos, sizeof(usbLine) - pos, ",%u",
                 unsigned(pointWord(p, i) >> 13));
    if (n < 0 || size_t(n) >= sizeof(usbLine) - pos) return;
    pos += size_t(n);
  }
  if (pos >= sizeof(usbLine)) return;
  usbLine[pos++] = '\n';
  Serial.write(reinterpret_cast<const uint8_t *>(usbLine), pos);
}

void parseStream() {
  while (used >= sizeof(HEADER)) {
    size_t pos = 0;
    while (pos + sizeof(HEADER) <= used &&
           memcmp(stream + pos, HEADER, sizeof(HEADER)) != 0) ++pos;
    if (pos) removeBytes(pos);
    if (used < sizeof(HEADER)) return;
    if (used >= 24) {
      const bool fmt = stream[8] == 0xFF && le16(stream + 10) == 0x0103 &&
                       le16(stream + 20) == 0xBBBB && le16(stream + 22) == 0x1111;
      if (!fmt) { ++badFormat; removeBytes(1); continue; }
    }
    if (used < FRAME_LEN) return;
    const uint16_t received = le16(stream + FRAME_LEN - 2);
    const uint16_t calculated = crc16(stream + 4, FRAME_LEN - 6);
    if (received != calculated) { ++badCRC; removeBytes(1); continue; }
    ++good;
    showScan(stream);
    removeBytes(FRAME_LEN);
  }
}

void setup() {
  Serial.begin(USB_BAUD);
  delay(1000);
  Serial.println("S3000 - Paso 6 - visualizador - 761 puntos");
  Serial.println("UART2 RX16 TX17 (reposo) - 38400 8N1");
  if (crc16((const uint8_t *)"123456789", 9) != 0x29B1) {
    Serial.println("CRC self-test: ERROR");
    return;
  }
  Serial.println("CRC self-test: OK");
  ready = startReceiver();
  Serial.println("USB 230400 - salida automatica DIST_CM y FLAGS");
}

void loop() {
  if (!ready) { delay(1000); return; }
  countEvents();
  // parseStream deja menos de 1548 bytes pendientes, por lo que caben 512 mas.
  const int n = uart_read_bytes(PORT, stream + used, 512, pdMS_TO_TICKS(10));
  if (n > 0) { used += size_t(n); parseStream(); }
  else if (n < 0) { ++uartErrors; delay(1); }
  else delay(1);
}
