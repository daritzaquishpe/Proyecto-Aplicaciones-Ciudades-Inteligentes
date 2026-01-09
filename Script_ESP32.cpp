#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <EmonLib.h>
#include <ZMPT101B.h>

EnergyMonitor emon1;
EnergyMonitor emon2;
EnergyMonitor emon3;             // Creamos instancia emon por cada sensor

// =================== CONFIGURACIÓN SOLO CORRIENTE ===================
#define CUR_ADC_INPUT1 34       // pin de conexion de los sensores
#define CUR_ADC_INPUT2 35
#define CUR_ADC_INPUT3 33

// Factores de calibración 
// Factor de corrección = 7.7 / 55.2 = 0.1395
#define CURRENT_CALIBRATION1 (8.635f * 0.1395f)   // ~1.205 - sensor 1
#define CURRENT_CALIBRATION2 (8.635f * 0.1395f)   // ~1.205 - sensor 2  
#define CURRENT_CALIBRATION3 (8.635f * 0.1395f)   // ~1.205 - sensor 3

// SENSIBILIDADES INDIVIDUALES CALIBRADAS FINAMENTE
// Ajustadas para lecturas exactas de 123.6-123.7V
#define SENSITIVITY1 352.0f    // Sensor 1: 345*(123.7/121) = 352 (para subir de ~121V a 123.7V)
#define SENSITIVITY2 422.0f    // Sensor 2: 402*(123.7/118) = 421 (para subir de ~118V a 123.7V)
#define SENSITIVITY3 433.0f    // Sensor 3: 436*(123.7/124) = 433 (para bajar ligeramente de ~124V a 123.7V)

#define NOISE_THRESHOLD 3.0f   // Umbral de ruido en voltios

// Definir pines ADC para los sensores de voltaje
#define VOL_ADC_INPUT1 32      // Pin analógico para sensor 1
#define VOL_ADC_INPUT2 36      // Pin analógico para sensor 2
#define VOL_ADC_INPUT3 39      // Pin analógico para sensor 3

// Sensores ZMPT101B conectados a pines analógicos
// Frecuencia de la fuente de voltaje es 60 Hz
ZMPT101B voltageSensor1(VOL_ADC_INPUT1, 60.0);  // Sensor 1 con frecuencia 60Hz
ZMPT101B voltageSensor2(VOL_ADC_INPUT2, 60.0);  // Sensor 2 con frecuencia 60Hz
ZMPT101B voltageSensor3(VOL_ADC_INPUT3, 60.0);  // Sensor 3 con frecuencia 60Hz

// Valores de calibracion de los sensores
const float v1calibracion = 74.5;
const float corr1calibracion = 0.60;

const float v2calibracion = 80.5;
const float corr2calibracion = 0.60;

const float v3calibracion = 122;
const float corr3calibracion = 0.60;

// Global variables to store sensor data
float voltage1 = 0.0;
float current1 = 0.0;
float power1 = 0.0;
float energy1 = 0.0;
float frequency1 = 0.0;
float pf1 = 0.0;

float voltage2 = 0.0;
float current2 = 0.0;
float power2 = 0.0;
float energy2 = 0.0;
float frequency2 = 0.0;
float pf2 = 0.0;

float voltage3 = 0.0;
float current3 = 0.0;
float power3 = 0.0;
float energy3 = 0.0;
float frequency3 = 0.0;
float pf3 = 0.0;

float Sens1 = 0;
float Sens2 = 0;
float Sens3 = 0;
float Voltaje = 0;

float W1 = 0;
float W2 = 0;
float W3 = 0;

/////////////////////////////////

float realPower =  0;
float apparentPower =  0;
float powerFactor =  0;
float supplyVoltage  = 0;
float Irms = 0;

float realPower2 =  0;
float apparentPower2 = 0;
float powerFactor2 =  0;
float supplyVoltage2 = 0;
float Irms2 =  0;

float realPower3 = 0;
float apparentPower3 = 0;
float powerFactor3 =  0;
float supplyVoltage3 = 0;
float Irms3 = 0;



// tomamos los valores con la funcion millis
unsigned long last_time = 0;
unsigned long current_time = 0;
unsigned long lastmillis = millis();

///////////////////////////   OLED    ////////////////////////////////////////
#define i2c_Address 0x3c //
#define SCREEN_WIDTH 128 // 
#define SCREEN_HEIGHT 64 // 
#define OLED_RESET -1   //   
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long previousMillis = 0;
const long interval = 3000; // Intervalo de cambio de texto (5 segundos)

// Contador para alternar entre textos
int textCounter = 0;
const int numTexts = 4; // Número de textos a mostrar (agregamos pantalla de info)


void setup() {
  ////////////////////////////  OLED //////////////////
  display.begin(i2c_Address, true); // Address 0x3C default
  display.clearDisplay();

  Serial.begin(9600);

  // Configuración de sensores
  emon1.voltage(VOL_ADC_INPUT1, v1calibracion, 1.72); // Voltage: pin de conexion, calibracion, desplazamiento de fase
  emon1.current(CUR_ADC_INPUT1, corr1calibracion);    // Corriente: pin de conexion, calibracion

  emon2.voltage(VOL_ADC_INPUT2, v2calibracion, 1.72); // 
  emon2.current(CUR_ADC_INPUT2, corr2calibracion);    // 

  emon3.voltage(VOL_ADC_INPUT3, v3calibracion, 1.72); // 
  emon3.current(CUR_ADC_INPUT3, corr3calibracion);    // 

  emon1.calcVI(20, 2000);
  emon2.calcVI(20, 2000);
  emon3.calcVI(20, 2000);

   pinMode(CUR_ADC_INPUT1, INPUT);
  pinMode(CUR_ADC_INPUT2, INPUT);
  pinMode(CUR_ADC_INPUT3, INPUT);

  pinMode(VOL_ADC_INPUT1, INPUT);
  pinMode(VOL_ADC_INPUT2, INPUT);
  pinMode(VOL_ADC_INPUT3, INPUT);

  // Configurar las sensibilidades individuales calibradas finamente
  voltageSensor1.setSensitivity(SENSITIVITY1);  // Sensor 1: 352 (ajustado)
  voltageSensor2.setSensitivity(SENSITIVITY2);  // Sensor 2: 422 (ajustado)
  voltageSensor3.setSensitivity(SENSITIVITY3);  // Sensor 3: 433 (ajustado)

  // Configurar sensores de corriente
  emon1.current(CUR_ADC_INPUT1, CURRENT_CALIBRATION1);
  emon2.current(CUR_ADC_INPUT2, CURRENT_CALIBRATION2);
  emon3.current(CUR_ADC_INPUT3, CURRENT_CALIBRATION3);


  // Configurar ADC
  analogSetPinAttenuation(CUR_ADC_INPUT1, ADC_11db);
  analogSetPinAttenuation(CUR_ADC_INPUT2, ADC_11db);
  analogSetPinAttenuation(CUR_ADC_INPUT3, ADC_11db);
  analogSetWidth(12);
}

void loop() {

  // Leer voltajes de los tres sensores directamente
  float voltage1 = voltageSensor1.getRmsVoltage();
  float voltage2 = voltageSensor2.getRmsVoltage();
  float voltage3 = voltageSensor3.getRmsVoltage();

  // Aplicar umbral de ruido (mostrar 0 si está por debajo del umbral)
  if (abs(voltage1) < NOISE_THRESHOLD) voltage1 = 0.0;
  if (abs(voltage2) < NOISE_THRESHOLD) voltage2 = 0.0;
  if (abs(voltage3) < NOISE_THRESHOLD) voltage3 = 0.0;

  // Imprimir todos los voltajes en el Monitor Serial
  Serial.print("Sensor 1 (Pin 32): ");
  Serial.print(voltage1, 2);
  Serial.print(" V | Sensor 2 (Pin 36): ");
  Serial.print(voltage2, 2);
  Serial.print(" V | Sensor 3 (Pin 39): ");
  Serial.print(voltage3, 2);
  Serial.println(" V");

  emon1.calcVI(20, 1000);
  emon2.calcVI(20, 1000);
  emon3.calcVI(20, 1000);

  realPower = emon1.realPower;          // Potencia Real
  apparentPower = emon1.apparentPower;  // Potencia Aparente
  powerFactor = emon1.powerFactor;      // Factor de potencia
  supplyVoltage = voltage1;             // Vrms
  Irms  = emon1.calcIrms(1000);         // Irms

  realPower2 = emon2.realPower;          // Potencia Real
  apparentPower2 = emon2.apparentPower;  // Potencia Aparente
  powerFactor2 = emon2.powerFactor;      // Factor de potencia
  supplyVoltage2 = voltage2;             // Vrms
  Irms2 = emon2.calcIrms(1000);          // Irms

  realPower3 = emon3.realPower;          // Potencia Real
  apparentPower3 = emon3.apparentPower;  // Potencia Aparente
  powerFactor3 = emon3.powerFactor;      // Factor de potencia
  supplyVoltage3 = voltage3;             // Vrms
  Irms3  = emon3.calcIrms(1000);         // Irms

  // Filtrar ruido (valores menores a 50mA = 0)
  if (current1 < 0.05) current1 = 0.0;
  if (current2 < 0.05) current2 = 0.0;
  if (current3 < 0.05) current3 = 0.0;


  // Serial output
  Serial.print("Voltage1: "); Serial.print(supplyVoltage); Serial.println("V");
  Serial.print("Corriente1: "); Serial.print(Irms); Serial.println("A");
  Serial.print("Potencia1: "); Serial.print(apparentPower); Serial.println("W");
  Serial.print("PF1: "); Serial.println(powerFactor);
  Serial.println("-------------------");

  Serial.print("Voltage2: "); Serial.print(supplyVoltage2); Serial.println("V");
  Serial.print("Corriente2: "); Serial.print(Irms2); Serial.println("A");
  Serial.print("Potencia2: "); Serial.print(apparentPower2); Serial.println("W");
  Serial.print("PF2: "); Serial.println(powerFactor2);
  Serial.println("-------------------");

  Serial.print("Voltage3: "); Serial.print(supplyVoltage3); Serial.println("V");
  Serial.print("Corriente3: "); Serial.print(Irms3); Serial.println("A");
  Serial.print("Potencia3: "); Serial.print(apparentPower3); Serial.println("W");
  Serial.print("PF3: "); Serial.println(powerFactor3);
  Serial.println("-------------------");

  
  ///////////////////////////////////////////////////////
  // Display OLED profesional con 4 pantallas
    unsigned long currentMillis = millis();
  display.clearDisplay();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);

    if (textCounter == 0) {
      // Header profesional
      display.drawRect(0, 0, SCREEN_WIDTH, 12, SH110X_WHITE);
      display.setCursor(2, 2);
      display.print("SENSOR 1");

      display.setCursor(0, 15);
      display.print("P.Real: "); display.print(realPower, 1); display.println("W");
      display.setCursor(0, 25);
      display.print("P.Apar: "); display.print(apparentPower, 1); display.println("VA");
      display.setCursor(0, 35);
      display.print("F.Pot:  "); display.println(powerFactor, 2);
      display.setCursor(0, 45);
      display.print("Voltaje:"); display.print(supplyVoltage, 1); display.println("V");
      display.setCursor(0, 55);
      display.print("Corr:   "); display.print(Irms, 2); display.println("A");
      display.display();
    }
    else if (textCounter == 1) {
      display.drawRect(0, 0, SCREEN_WIDTH, 12, SH110X_WHITE);
      display.setCursor(2, 2);
      display.print("SENSOR 2");

      display.setCursor(0, 15);
      display.print("P.Real: "); display.print(realPower2, 1); display.println("W");
      display.setCursor(0, 25);
      display.print("P.Apar: "); display.print(apparentPower2, 1); display.println("VA");
      display.setCursor(0, 35);
      display.print("F.Pot:  "); display.println(powerFactor2, 2);
      display.setCursor(0, 45);
      display.print("Voltaje:"); display.print(supplyVoltage2, 1); display.println("V");
      display.setCursor(0, 55);
      display.print("Corr:   "); display.print(Irms2, 2); display.println("A");
      display.display();
    }
    else if (textCounter == 2) {
      display.drawRect(0, 0, SCREEN_WIDTH, 12, SH110X_WHITE);
      display.setCursor(2, 2);
      display.print("SENSOR 3");

      display.setCursor(0, 15);
      display.print("P.Real: "); display.print(realPower3, 1); display.println("W");
      display.setCursor(0, 25);
      display.print("P.Apar: "); display.print(apparentPower3, 1); display.println("VA");
      display.setCursor(0, 35);
      display.print("F.Pot:  "); display.println(powerFactor3, 2);
      display.setCursor(0, 45);
      display.print("Voltaje:"); display.print(supplyVoltage3, 1); display.println("V");
      display.setCursor(0, 55);
      display.print("Corr:   "); display.print(Irms3, 2); display.println("A");
      display.display();
    }

    // Incrementa el contador y reinicia si es necesario
    textCounter++;
    if (textCounter >= numTexts) {
      textCounter = 0;
    }
  }

}