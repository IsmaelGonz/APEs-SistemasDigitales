/*
  AP05-AP06 - Parte A: Lectura del LM35 con filtro de media móvil
  Placa: ESP32 DevKit V1 (30 pines)

  Conexiones:
    LM35 +Vs  -> VIN (5 V)
    LM35 Vout -> D34 (GPIO34)
    LM35 GND  -> GND
    Condensador 100 nF entre +Vs y GND, junto al sensor

  Cada 100 ms se lee el LM35, se convierte a °C y se calcula la media
  móvil de las últimas N muestras (búfer circular). Se imprime en el
  formato del Serial Plotter:  T_cruda:valor,T_filtrada:valor

  Para llenar la Tabla A: cargar con N = 10, luego con N = 1 y N = 30.
*/

const int PIN_LM35 = 34;              // GPIO34 (solo entrada, ADC1)
const int N = 10;                     // Tamaño de la media móvil (1, 10 o 30)
const unsigned long TS_MS = 100;      // Periodo de muestreo: 100 ms (10 Hz)

float buffer[N];                      // Búfer circular con las últimas N muestras
int indice = 0;                       // Posición donde se guarda la próxima muestra
int cantidad = 0;                     // Muestras válidas en el búfer (hasta N)
float suma = 0.0;                     // Suma de las muestras del búfer

unsigned long tAnterior = 0;

// Lee el LM35 y devuelve la temperatura en °C (10 mV por °C)
float leerTemperatura() {
  uint32_t mV = analogReadMilliVolts(PIN_LM35);
  return mV / 10.0;
}

// Agrega una muestra al búfer circular y devuelve el promedio
float mediaMovil(float muestra) {
  if (cantidad == N) {
    suma -= buffer[indice];           // Se descarta la muestra más antigua
  } else {
    cantidad++;
  }
  buffer[indice] = muestra;           // La nueva reemplaza a la más antigua
  suma += muestra;
  indice = (indice + 1) % N;          // Avanza de forma circular
  return suma / cantidad;
}

void setup() {
  Serial.begin(115200);
  analogSetAttenuation(ADC_0db);      // Rango útil ~100 a 950 mV (10 a 95 °C)
}

void loop() {
  unsigned long ahora = millis();
  if (ahora - tAnterior >= TS_MS) {
    tAnterior = ahora;

    float tCruda = leerTemperatura();
    float tFiltrada = mediaMovil(tCruda);

    Serial.print("T_cruda:");
    Serial.print(tCruda, 1);
    Serial.print(",T_filtrada:");
    Serial.println(tFiltrada, 1);
  }
}
