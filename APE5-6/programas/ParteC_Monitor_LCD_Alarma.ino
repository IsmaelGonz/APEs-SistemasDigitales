/*
  AP05-AP06 - Parte C: Monitor de temperatura con LCD 16x2 I2C y alarma
  Placa: ESP32 DevKit V1 (30 pines)
  Librería: "LiquidCrystal I2C" de Frank de Brabander

  Conexiones:
    LM35 +Vs / Vout / GND        -> VIN / D34 (GPIO34) / GND
    Condensador 100 nF           -> entre +Vs y GND del LM35
    LED ánodo (con 330 ohm) / cátodo -> D19 (GPIO19) / GND
    LCD I2C GND / VCC / SDA / SCL    -> GND / VIN / D21 / D22

  Requisitos:
    1. Fila 0: "Temp:" + temperatura filtrada con un decimal + ° + "C"
    2. Fila 1: "Alarma:" + SI o NO. El LED del GPIO19 sigue a la alarma.
    3. Histéresis: se enciende a 28 °C y se apaga a 26 °C.
    4. LCD cada 500 ms, sin lcd.clear() en loop() y sin restos de texto.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- Configuración ----------------
const uint8_t DIR_LCD = 0x27;         // Cambiar por la dirección de la Tabla B (0x27 o 0x3F)

const int PIN_LM35 = 34;
const int PIN_LED  = 19;
const int PIN_SDA  = 21;
const int PIN_SCL  = 22;

const int N = 10;                     // Tamaño de la media móvil
const unsigned long TS_MS  = 100;     // Muestreo cada 100 ms
const unsigned long LCD_MS = 500;     // Refresco de la LCD cada 500 ms

const float T_ON  = 28.0;             // Umbral de encendido (usar 27.0 si no llega a 28)
const float T_OFF = 26.0;             // Umbral de apagado   (usar 25.0 en ese caso)

// ---------------- Objetos y variables ----------------
LiquidCrystal_I2C lcd(DIR_LCD, 16, 2);

// Carácter propio para el símbolo de grado (°)
byte simboloGrado[8] = {
  0b00110,
  0b01001,
  0b01001,
  0b00110,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

float buffer[N];
int indice = 0;
int cantidad = 0;
float suma = 0.0;

float tCruda = 0.0;
float tFiltrada = 0.0;
bool alarma = false;

unsigned long tMuestra = 0;
unsigned long tLcd = 0;

// ---------------- Funciones ----------------
float leerTemperatura() {
  uint32_t mV = analogReadMilliVolts(PIN_LM35);
  return mV / 10.0;                   // LM35: 10 mV por °C
}

float mediaMovil(float muestra) {
  if (cantidad == N) {
    suma -= buffer[indice];           // Sale la muestra más antigua
  } else {
    cantidad++;
  }
  buffer[indice] = muestra;
  suma += muestra;
  indice = (indice + 1) % N;
  return suma / cantidad;
}

// Alarma con histéresis: entre T_OFF y T_ON conserva su estado anterior
void actualizarAlarma(float t) {
  if (!alarma && t >= T_ON) {
    alarma = true;
  } else if (alarma && t <= T_OFF) {
    alarma = false;
  }
  digitalWrite(PIN_LED, alarma ? HIGH : LOW);
}

// Escribe ambas filas con ancho fijo para no dejar restos de texto
void actualizarLCD() {
  char numero[8];
  snprintf(numero, sizeof(numero), "%5.1f", tFiltrada);   // Ej.: " 23.4"

  // Fila 0: "Temp: 23.4°C" (se rellena con espacios hasta 16 columnas)
  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(numero);
  lcd.write((uint8_t)0);              // Símbolo °
  lcd.print("C    ");

  // Fila 1: "Alarma: SI" / "Alarma: NO"
  lcd.setCursor(0, 1);
  lcd.print("Alarma: ");
  lcd.print(alarma ? "SI" : "NO");
  lcd.print("      ");
}

void setup() {
  Serial.begin(115200);
  analogSetAttenuation(ADC_0db);      // Rango útil 10 a 95 °C

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, simboloGrado);
  lcd.clear();                        // Solo una vez, en setup()
}

void loop() {
  unsigned long ahora = millis();

  // Muestreo y filtrado cada 100 ms
  if (ahora - tMuestra >= TS_MS) {
    tMuestra = ahora;
    tCruda = leerTemperatura();
    tFiltrada = mediaMovil(tCruda);
    actualizarAlarma(tFiltrada);

    Serial.print("T_cruda:");
    Serial.print(tCruda, 1);
    Serial.print(",T_filtrada:");
    Serial.println(tFiltrada, 1);
  }

  // Refresco de la pantalla cada 500 ms
  if (ahora - tLcd >= LCD_MS) {
    tLcd = ahora;
    actualizarLCD();
  }
}
