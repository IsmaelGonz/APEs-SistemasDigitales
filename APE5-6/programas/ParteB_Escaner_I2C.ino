/*
  AP05-AP06 - Parte B: Escáner de direcciones I2C
  Placa: ESP32 DevKit V1 (30 pines)

  Conexiones del módulo I2C de la LCD:
    GND -> GND
    VCC -> VIN
    SDA -> D21 (GPIO21)
    SCL -> D22 (GPIO22)

  Recorre las direcciones de 1 a 126 y muestra en el Monitor Serie
  (115200 baudios) las que responden. Anotar el resultado en la Tabla B.
  Normalmente: 0x27 (chip PCF8574T) o 0x3F (chip PCF8574AT).
*/

#include <Wire.h>

const int PIN_SDA = 21;
const int PIN_SCL = 22;

void setup() {
  Serial.begin(115200);
  delay(1000);                        // Tiempo para abrir el Monitor Serie
  Wire.begin(PIN_SDA, PIN_SCL);
  Serial.println("Escaner I2C - AP05-AP06");
}

void loop() {
  int encontrados = 0;
  Serial.println("Buscando dispositivos I2C...");

  for (uint8_t dir = 1; dir <= 126; dir++) {
    Wire.beginTransmission(dir);
    uint8_t error = Wire.endTransmission();   // 0 = el dispositivo respondió

    if (error == 0) {
      Serial.print("Dispositivo encontrado en la direccion 0x");
      if (dir < 16) Serial.print("0");
      Serial.println(dir, HEX);
      encontrados++;
    }
  }

  if (encontrados == 0) {
    Serial.println("No se encontraron dispositivos. Revisen SDA, SCL, VCC y GND.");
  } else {
    Serial.print("Total de dispositivos: ");
    Serial.println(encontrados);
  }
  Serial.println();
  delay(5000);                        // Repite la búsqueda cada 5 s
}
