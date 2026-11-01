#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
// Configuración de la pantalla LCD
LiquidCrystal_I2C lcd(0x27, 16, 2); 
// Pines de Sensor y Relés
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int PUMP_LLENADO = 26; 
const int PUMP_VACIADO = 27; 
// Pines para los Botones
const int B_SELECT = 19;
const int B_UP = 32;
const int B_DOWN = 33;
// ==========================================
// MEDIDAS DE TU RECIPIENTE
// ==========================================
const float ALTURA_RECIPIENTE = 21.82; // Distancia en cm desde el sensor hasta el fondo (0%)

const float RADIO_RECIPIENTE = 6.0;    // Radio del cilindro en cm

const float ZONA_CIEGA = 4.0;         // Los 4cm donde el agua llega al 100%

// Variables de Distancia, Porcentaje y Litros
long duracion;
float distancia;
int ALL = 0;   // Nivel actual en porcentaje (0-100%)
float L = 0.0; // Cantidad en Litros

// Variables de los límites ajustables (%)

int HL = 90; // High Level (Límite Superior en %)
int LL = 10; // Low Level (Límite Inferior en %)

// === VARIABLE DE MEMORIA PARA EL CICLO CONTINUO ===

bool llenando = true; // Inicia asumiendo que debe llenar



// Variables para el control de los botones

int variableSeleccionada = 1; // 1 = HL, 2 = LL

int estadoAnteriorSelect = HIGH;

int estadoAnteriorUp = HIGH;

int estadoAnteriorDown = HIGH;



unsigned long tiempoAnterior = 0;

const long intervaloMedicion = 500; 

// Prototipo de la función
void actualizarPantalla();

void setup() {

  Serial.begin(115200);



  lcd.init();

  lcd.backlight();

  lcd.setCursor(0, 0);

  lcd.print("Cargando...");

  delay(1500);

  lcd.clear();



  pinMode(TRIG_PIN, OUTPUT);

  pinMode(ECHO_PIN, INPUT);

  pinMode(PUMP_LLENADO, OUTPUT);

  pinMode(PUMP_VACIADO, OUTPUT);



  pinMode(B_SELECT, INPUT_PULLUP);

  pinMode(B_UP, INPUT_PULLUP);

  pinMode(B_DOWN, INPUT_PULLUP);



  // Módulo de Relés Inicia Apagado (Lógica activa en LOW)

  digitalWrite(PUMP_LLENADO, HIGH); 

  digitalWrite(PUMP_VACIADO, HIGH);

  

  actualizarPantalla();

}



void loop() {

  // ==========================================

  // BLOQUE 1: LECTURA DE BOTONES

  // ==========================================

  int estadoSelect = digitalRead(B_SELECT);

  int estadoUp = digitalRead(B_UP);

  int estadoDown = digitalRead(B_DOWN);



  if (estadoSelect == LOW && estadoAnteriorSelect == HIGH) {

    variableSeleccionada = (variableSeleccionada == 1) ? 2 : 1;

    actualizarPantalla();

    delay(50); 

  }

  estadoAnteriorSelect = estadoSelect;



  if (estadoUp == LOW && estadoAnteriorUp == HIGH) {

    if (variableSeleccionada == 1 && HL < 100) HL++;

    else if (variableSeleccionada == 2 && LL < (HL - 1)) LL++; // Candado: LL no puede alcanzar a HL

    actualizarPantalla();

    delay(50); 

  }

  estadoAnteriorUp = estadoUp;



  if (estadoDown == LOW && estadoAnteriorDown == HIGH) {

    if (variableSeleccionada == 1 && HL > (LL + 1)) HL--; // Candado: HL no puede bajar a LL

    else if (variableSeleccionada == 2 && LL > 0) LL--;

    actualizarPantalla();

    delay(50);

  }

  estadoAnteriorDown = estadoDown;



  // ==========================================

  // BLOQUE 2: SENSOR, MATEMÁTICAS Y CONTROL

  // ==========================================

  unsigned long tiempoActual = millis();

  

  if (tiempoActual - tiempoAnterior >= intervaloMedicion) {

    tiempoAnterior = tiempoActual; 



    // 1. Leer sensor

    digitalWrite(TRIG_PIN, LOW);

    delayMicroseconds(2);

    digitalWrite(TRIG_PIN, HIGH);

    delayMicroseconds(10);

    digitalWrite(TRIG_PIN, LOW);

    duracion = pulseIn(ECHO_PIN, HIGH);

    distancia = duracion * 0.034 / 2;



    // 2. Calcular Porcentaje (ALL)

    ALL = map(distancia, ZONA_CIEGA, ALTURA_RECIPIENTE, 100, 0);

    ALL = constrain(ALL, 0, 100);



    // 3. Calcular Litros (L)

    float altura_agua = ALTURA_RECIPIENTE - distancia;

    if (altura_agua < 0) altura_agua = 0; 

    L = (3.14159 * RADIO_RECIPIENTE * RADIO_RECIPIENTE * altura_agua) / 1000.0;



    // 4. CAMBIO DE ESTADO (MEMORIA DEL CICLO)

    if (ALL >= HL) {

      llenando = false; // Toca el techo: Cambia a modo vaciado

    } 

    else if (ALL <= LL) {

      llenando = true;  // Toca el fondo: Cambia a modo llenado

    }



    // 5. ACCIÓN SEGÚN EL ESTADO

    if (llenando) {

      // Fase de llenado: Mantiene encendida la bomba hasta llegar a HL

      digitalWrite(PUMP_LLENADO, LOW);  // ENCIENDE

      digitalWrite(PUMP_VACIADO, HIGH); // APAGA

    } else {

      // Fase de vaciado: Mantiene encendida la bomba hasta bajar a LL

      digitalWrite(PUMP_LLENADO, HIGH); // APAGA

      digitalWrite(PUMP_VACIADO, LOW);  // ENCIENDE

    }



    actualizarPantalla();

  }

}



// ==========================================

// FUNCIÓN AUXILIAR: ACTUALIZAR PANTALLA LCD

// ==========================================

void actualizarPantalla() {

  lcd.setCursor(0, 0);

  if (variableSeleccionada == 1) lcd.print(">"); else lcd.print(" ");

  lcd.print("HL:");

  lcd.print(HL);

  lcd.print("%  ");



  lcd.setCursor(8, 0);

  lcd.print("ALL:");

  lcd.print(ALL);

  lcd.print("%  ");



  lcd.setCursor(0, 1);

  if (variableSeleccionada == 2) lcd.print(">"); else lcd.print(" ");

  lcd.print("LL:");

  lcd.print(LL);

  lcd.print("%  ");



  lcd.setCursor(9, 1);

  lcd.print("L:");

  lcd.print(L, 3);

  lcd.print("  ");

}  