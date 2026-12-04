# 💧 Práctica: Sistema automatizado de control de nivel de agua (Ciclo continuo con histéresis) en ESP32

---

## 📋 Descripción

En esta práctica se desarrolla un sistema embebido automatizado basado en **ESP32** para el monitoreo y control de nivel de agua dentro de un tanque cilíndrico mediante un ciclo continuo de llenado y vaciado con **histéresis configurable**.

El sistema mide la distancia al espejo de agua utilizando un sensor ultrasónico **HC-SR04** (protegido mediante un divisor de voltaje), calcula el porcentaje de capacidad (`ALL`) y el volumen en litros (`L`), despliega la información en tiempo real en una **pantalla LCD 16×2 I2C** y acciona dos **bombas de diafragma de 12 V** a través de módulos de relevadores según los límites superior (`HL`) e inferior (`LL`) ajustados por el usuario mediante pulsadores.

La práctica integra:
- 📏 Medición ultrasónica de nivel sin contacto (`HC-SR04`).
- ⚡ Acondicionamiento de señal (divisor de voltaje de 5 V a 3.33 V).
- 🧮 Cálculo geométrico de volumen cilíndrico en litros y mapeo porcentual.
- 🔄 Control automático *On/Off* con histéresis (`HL` y `LL`) y enclavamiento de seguridad.
- 📟 Visualización de variables e interfaz de menú en **LCD 16×2 I2C**.
- 🔘 Navegación y ajuste de parámetros mediante 3 pulsadores (`SELECT`, `UP`, `DOWN`).
- 🔌 Conmutación de potencia mediante módulos de relevadores optoacoplados (bombas de 12 V).
- ⏱️ Temporización no bloqueante con `millis()`.
- 🧪 Simulación mediante **Wokwi**.

---

## 🎯 Objetivo

Implementar un sistema de control de nivel de líquido en lazo cerrado utilizando un **ESP32**, un sensor ultrasónico **HC-SR04**, una pantalla **LCD 16×2 I2C**, pulsadores de interfaz y dos módulos de relevadores para el accionamiento alternado de bombas de llenado y vaciado.

Al finalizar la práctica, el estudiante será capaz de:
1. Acondicionar señales digitales de 5 V hacia entradas de 3.3 V del ESP32 mediante divisores resistivos.
2. Adquirir distancias mediante pulsos ultrasónicos y convertirlas en porcentaje de nivel y volumen en litros.
3. Implementar una máquina de estados con histéresis (`HL` / `LL`) para evitar conmutaciones erráticas en las bombas.
4. Diseñar una interfaz humano-máquina (HMI) básica con pulsadores y pantalla LCD I2C con candados lógicos entre límites.
5. Controlar cargas inductivas de 12 V DC (bombas de diafragma) mediante relevadores con lógica activa en bajo (*Active-Low*).
6. Ejecutar tareas periódicas de medición y control sin bloquear la lectura de botones mediante `millis()`.

---

## 🧰 Material requerido

### Hardware

| Componente | Especificación | Cantidad |
| :--- | :--- | :---: |
| **ESP32 DevKit** | Módulo ESP32-WROOM-32 (38 pines) | 1 |
| **Sensor Ultrasónico** | Módulo HC-SR04 (5 V) | 1 |
| **Pantalla LCD 16×2** | Con módulo adaptador I2C (Dirección `0x27`) | 1 |
| **Módulos de Relevador** | 1 canal (5 V, disparo *Active-Low*) | 2 |
| **Bombas de Diafragma** | 12 V DC (1 para llenado, 1 para vaciado) | 2 |
| **Fuente de Poder Externa** | 12 V DC para alimentación de las bombas | 1 |
| **Pulsadores (*Pushbuttons*)** | Azul (`SELECT`), Amarillo (`UP`), Rojo (`DOWN`) | 3 |
| **Resistencia R1** | 1 kΩ (Divisor de voltaje para pin `ECHO`) | 1 |
| **Resistencia R2** | 2 kΩ (Divisor de voltaje para pin `ECHO`) | 1 |
| **Protoboard** | Tablero de pruebas | 2 |
| **Cables Dupont** | Macho-Macho / Macho-Hembra | Varios |

---

## 🔌 Diagrama de conexión

### 📏 Sensor Ultrasónico HC-SR04 y Divisor de Voltaje

El sensor **HC-SR04** opera a **5 V**, por lo que su pin `ECHO` entrega un pulso de salida de 5 V que podría dañar los pines del ESP32 (tolerantes únicamente a 3.3 V). Para proteger el microcontrolador se implementa un **divisor de voltaje** con resistencias de **1 kΩ** y **2 kΩ**:

$$V_{\text{salida}} = V_{\text{entrada}} \times \frac{R_2}{R_1 + R_2} = 5\text{ V} \times \frac{2\text{ k}\Omega}{1\text{ k}\Omega + 2\text{ k}\Omega} = 3.33\text{ V}$$

| Pin HC-SR04 | Conexión | Observación |
| :--- | :--- | :--- |
| **VCC** | **5 V** (`VIN`) | Alimentación del módulo ultrasónico |
| **TRIG** | **GPIO 5** | Disparo ultrasónico (3.3 V compatibles con entrada HC-SR04) |
| **ECHO** | Nodo divisor ($R_1$ / $R_2$) → **GPIO 18** | Señal reducida de 5 V a **3.33 V** |
| **GND** | **GND** | Tierra común del sistema |

```text
HC-SR04 ECHO (5 V) ────[ R1: 1 kΩ ]────┬────► ESP32 GPIO 18 (3.33 V)
                                       │
                                 [ R2: 2 kΩ ]
                                       │
                                      GND
```

### 📟 Pantalla LCD 16×2 con interfaz I2C

El adaptador I2C reduce las 16 líneas de control del LCD a un bus de 2 hilos de comunicación (`SDA` y `SCL`) más alimentación:

| Pin LCD I2C | Conexión ESP32 | Función |
| :--- | :--- | :--- |
| **GND** | **GND** | Referencia de tierra |
| **VCC** | **5 V** (`VIN`) | Alimentación de luz de fondo y controlador |
| **SDA** | **GPIO 21** | Datos seriales I2C (pin nativo SDA) |
| **SCL** | **GPIO 22** | Reloj serial I2C (pin nativo SCL) |

### 🔌 Módulos de Relevadores y Bombas de Diafragma (12 V)

Se utilizan los pines **GPIO 26** y **GPIO 27** (pines de propósito general sin conflictos durante el arranque) para excitar los optoacopladores de los módulos de relevadores. En la etapa de potencia, el común (`COM`) de ambos relevadores recibe **12 V** y las bombas se conectan al contacto **Normalmente Abierto (`NO`)**, activándose cuando el ESP32 envía un estado `LOW`.

| Relevador | Pin de Control (`IN`) | Etapa de Potencia (`COM` / `NO`) | Función |
| :--- | :--- | :--- | :--- |
| **Relevador 1** | **GPIO 26** | `COM`: +12 V \| `NO`: Bomba Llenado (+) | Activa llenado (`LOW` = ON) |
| **Relevador 2** | **GPIO 27** | `COM`: +12 V \| `NO`: Bomba Vaciado (+) | Activa vaciado (`LOW` = ON) |

```text
ESP32 GPIO 26 ───► [ IN  Relevador 1 ] ──► COM (+12 V) / NO ───► Bomba Llenado ───► GND (12 V)
ESP32 GPIO 27 ───► [ IN  Relevador 2 ] ──► COM (+12 V) / NO ───► Bomba Vaciado ───► GND (12 V)
```

### 🔘 Pulsadores de Interfaz (`INPUT_PULLUP`)

Los tres botones utilizan las resistencias *pull-up* internas del ESP32, conectándose directamente entre su GPIO asignado y `GND`:

| Pulsador | Color (Wokwi) | Pin ESP32 | Función en el Menú |
| :--- | :--- | :--- | :--- |
| **B_SELECT** | Azul | **GPIO 19** | Alterna la selección entre `HL` (techo) y `LL` (fondo) |
| **B_UP** | Amarillo | **GPIO 32** | Incrementa (+1%) el límite seleccionado |
| **B_DOWN** | Rojo | **GPIO 33** | Decrementa (-1%) el límite seleccionado |

---

## 🔗 Conexión completa

```text
                                      ESP32
                             ┌─────────────────────┐
                             │                     │
  HC-SR04 TRIG ◄─────────────┤ GPIO 5              │
  HC-SR04 ECHO ──[1kΩ]─┬────►┤ GPIO 18             │
                     [2kΩ]   │                     │
                      GND    │                     │
                             │             GPIO 21 ├────────► LCD SDA
                             │             GPIO 22 ├────────► LCD SCL
                             │                     │
  Relé 1 (Llenado) ◄─────────┤ GPIO 26             │
  Relé 2 (Vaciado) ◄─────────┤ GPIO 27             │
                             │                     │
  Btn SELECT (Azul) ────┬───►┤ GPIO 19             │
  Btn UP (Amarillo) ────┼───►┤ GPIO 32             │
  Btn DOWN (Rojo) ──────┼───►┤ GPIO 33             │
                       GND   │                 GND ├────────► Tierra Común
                             └─────────────────────┘
```

---

## 📚 Librerías

### PlatformIO (`platformio.ini`)

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    marcoschwartz/LiquidCrystal_I2C
```

---

## 💻 Código

Archivo: `src/main.cpp`

```cpp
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
const float ZONA_CIEGA = 4.0;         // Los 4 cm donde el agua llega al 100%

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
```

---

## 🖥️ Resultado esperado

### Pantalla LCD 16×2

El cursor `>` indica qué límite está activo para ser modificado con los botones `UP` y `DOWN`:

```text
┌────────────────┐
│>HL:90% ALL:45% │
│ LL:10%  L:0.905│
└────────────────┘
```

- **`HL` (*High Level*):** Límite máximo configurado para detener el llenado e iniciar el vaciado (por defecto `90%`).
- **`LL` (*Low Level*):** Límite mínimo configurado para detener el vaciado e iniciar el llenado (por defecto `10%`).
- **`ALL` (*Actual Level*):** Porcentaje real de llenado del tanque (`0%` a `100%`).
- **`L` (Litros):** Volumen calculado de agua contenida en el cilindro con precisión de 3 decimales.

### Comportamiento del ciclo continuo
1. **Fase de Llenado (`llenando = true`):** Se enciende el Relevador 1 (`GPIO 26 = LOW`) y el nivel sube hasta alcanzar `ALL >= HL`.
2. **Transición Superior:** Al tocar `HL`, se apaga la bomba de llenado y se activa el Relevador 2 (`GPIO 27 = LOW`) para vaciar el tanque.
3. **Fase de Vaciado (`llenando = false`):** El nivel desciende continuamente hasta alcanzar `ALL <= LL`, reiniciando el ciclo automáticamente.

---

## 🧪 Simulación en Wokwi

La práctica puede simularse utilizando los siguientes componentes en Wokwi:
- `board-esp32-devkit-c-v4`
- `wokwi-hc-sr04`
- `wokwi-lcd1602` (`pins: "i2c"`)
- `wokwi-relay-module` (x2)
- `wokwi-pushbutton` (x3: azul, amarillo, rojo)
- `wokwi-resistor` (x2, divisor de voltaje)
- `wokwi-breadboard` y `wokwi-breadboard-half`

### Estructura de archivos recomendada

```text
control-nivel-agua-esp32/
│
├── include/
├── lib/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
└── README.md
```

### Archivo `diagram.json` (Wokwi)

```json
{
  "version": 1,
  "author": "Uri Shaked",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-breadboard-half",
      "id": "bb1",
      "top": -60.1,
      "left": 176.5,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-breadboard",
      "id": "bb2",
      "top": -222.6,
      "left": -187.6,
      "rotate": 270,
      "attrs": {}
    },
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": -18, "left": 188.84, "attrs": {} },
    {
      "type": "wokwi-pushbutton",
      "id": "btn1",
      "top": -22.6,
      "left": -105.6,
      "attrs": { "color": "blue", "xray": "1" }
    },
    {
      "type": "wokwi-pushbutton",
      "id": "btn2",
      "top": 54.2,
      "left": -105.6,
      "attrs": { "color": "yellow", "xray": "1" }
    },
    {
      "type": "wokwi-pushbutton",
      "id": "btn3",
      "top": 121.4,
      "left": -105.6,
      "attrs": { "color": "red", "xray": "1" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": 81.05,
      "left": 325,
      "rotate": 180,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-lcd1602",
      "id": "lcd1",
      "top": 236.8,
      "left": 341.6,
      "attrs": { "pins": "i2c" }
    },
    { "type": "wokwi-hc-sr04", "id": "ultrasonic1", "top": -257.7, "left": 264.7, "attrs": {} },
    { "type": "wokwi-relay-module", "id": "relay1", "top": -134.2, "left": -211.2, "attrs": {} },
    { "type": "wokwi-relay-module", "id": "relay2", "top": -249.4, "left": -211.2, "attrs": {} },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": -33.6,
      "left": 277.85,
      "rotate": 90,
      "attrs": { "value": "1000" }
    }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "esp:5V", "bb2:tp.1", "red", [ "h0" ] ],
    [ "esp:CMD", "bb2:tn.1", "green", [ "h0" ] ],
    [ "lcd1:GND", "bb2:tn.2", "black", [ "h-326.4", "v-48" ] ],
    [ "lcd1:VCC", "bb2:tp.3", "red", [ "h-336", "v0.1" ] ],
    [ "lcd1:SDA", "bb1:14t.c", "blue", [ "h0" ] ],
    [ "lcd1:SCL", "bb1:17t.d", "purple", [ "h-28.8", "v0.3" ] ],
    [ "ultrasonic1:VCC", "bb2:tp.27", "red", [ "v0" ] ],
    [ "ultrasonic1:GND", "bb2:tn.26", "black", [ "v38.4", "h-1.2" ] ],
    [ "ultrasonic1:TRIG", "bb1:10t.e", "gold", [ "v0" ] ],
    [ "ultrasonic1:ECHO", "bb1:11b.j", "limegreen", [ "v28.8", "h37.6" ] ],
    [ "bb1:26t.a", "bb2:tn.20", "green", [ "h0" ] ],
    [ "bb1:11t.b", "bb1:20t.b", "green", [ "h0" ] ],
    [ "relay2:VCC", "bb2:tp.28", "red", [ "h-38.4", "v85.6" ] ],
    [ "relay1:VCC", "bb2:tp.18", "red", [ "h-38.4", "v67.2" ] ],
    [ "relay2:GND", "bb2:tn.29", "black", [ "h-28.8", "v57.2" ] ],
    [ "btn1:1.r", "bb1:12t.e", "orange", [ "v-48", "h374.6", "v96" ] ],
    [ "btn2:1.r", "bb2:13b.i", "orange", [ "v0" ] ],
    [ "btn3:1.r", "bb2:12b.i", "orange", [ "h173", "v-57.6" ] ],
    [ "btn3:2.l", "bb2:tn.6", "black", [ "h-9.6", "v-38.2" ] ],
    [ "btn2:2.l", "bb2:tn.11", "black", [ "h-9.6", "v-47.8" ] ],
    [ "btn1:2.l", "bb2:tn.13", "black", [ "h-9.6", "v19.4" ] ],
    [ "bb2:10b.i", "relay1:IN", "green", [ "h0", "v-163.2", "h-336", "v0", "h-76.8", "v-28.8" ] ],
    [ "relay1:GND", "bb2:tn.19", "black", [ "h-28.8", "v57.2" ] ],
    [ "relay2:IN", "bb2:9b.i", "green", [ "h-19.2", "v47.8", "h374.4", "v9.6" ] ],
    [ "r2:1", "bb1:11b.i", "", [ "$bb" ] ],
    [ "r2:2", "bb1:11t.e", "", [ "$bb" ] ],
    [ "r3:1", "bb1:26t.c", "", [ "$bb" ] ],
    [ "r3:2", "bb1:20t.c", "", [ "$bb" ] ],
    [ "esp:0", "bb1:6t.a", "", [ "$bb" ] ],
    [ "esp:2", "bb1:5t.a", "", [ "$bb" ] ],
    [ "esp:4", "bb1:7t.a", "", [ "$bb" ] ],
    [ "esp:5", "bb1:10t.a", "", [ "$bb" ] ],
    [ "esp:15", "bb1:4t.a", "", [ "$bb" ] ],
    [ "esp:16", "bb1:8t.a", "", [ "$bb" ] ],
    [ "esp:17", "bb1:9t.a", "", [ "$bb" ] ],
    [ "esp:18", "bb1:11t.a", "", [ "$bb" ] ],
    [ "esp:19", "bb1:12t.a", "", [ "$bb" ] ],
    [ "esp:21", "bb1:14t.a", "", [ "$bb" ] ],
    [ "esp:22", "bb1:17t.a", "", [ "$bb" ] ],
    [ "esp:23", "bb1:18t.a", "", [ "$bb" ] ],
    [ "esp:GND.2", "bb1:19t.a", "", [ "$bb" ] ],
    [ "esp:TX", "bb1:16t.a", "", [ "$bb" ] ],
    [ "esp:RX", "bb1:15t.a", "", [ "$bb" ] ],
    [ "esp:GND.3", "bb1:13t.a", "", [ "$bb" ] ],
    [ "esp:D1", "bb1:3t.a", "", [ "$bb" ] ],
    [ "esp:D0", "bb1:2t.a", "", [ "$bb" ] ],
    [ "esp:CLK", "bb1:1t.a", "", [ "$bb" ] ],
    [ "esp:12", "bb2:7b.j", "", [ "$bb" ] ],
    [ "esp:13", "bb2:5b.j", "", [ "$bb" ] ],
    [ "esp:14", "bb2:8b.j", "", [ "$bb" ] ],
    [ "esp:25", "bb2:11b.j", "", [ "$bb" ] ],
    [ "esp:26", "bb2:10b.j", "", [ "$bb" ] ],
    [ "esp:27", "bb2:9b.j", "", [ "$bb" ] ],
    [ "esp:32", "bb2:13b.j", "", [ "$bb" ] ],
    [ "esp:33", "bb2:12b.j", "", [ "$bb" ] ],
    [ "esp:34", "bb2:15b.j", "", [ "$bb" ] ],
    [ "esp:35", "bb2:14b.j", "", [ "$bb" ] ],
    [ "esp:3V3", "bb2:19b.j", "", [ "$bb" ] ],
    [ "esp:EN", "bb2:18b.j", "", [ "$bb" ] ],
    [ "esp:VP", "bb2:17b.j", "", [ "$bb" ] ],
    [ "esp:VN", "bb2:16b.j", "", [ "$bb" ] ],
    [ "esp:GND.1", "bb2:6b.j", "", [ "$bb" ] ],
    [ "esp:D2", "bb2:4b.j", "", [ "$bb" ] ],
    [ "esp:D3", "bb2:3b.j", "", [ "$bb" ] ],
    [ "esp:CMD", "bb2:2b.j", "", [ "$bb" ] ],
    [ "esp:5V", "bb2:1b.j", "", [ "$bb" ] ]
  ],
  "dependencies": {}
}
```

---

## ⚠️ Problemas frecuentes

| Problema | Causa probable | Posible solución |
| :--- | :--- | :--- |
| **Lectura fija en `100%` o `0%`** | Distancia fuera de rango o zona ciega (< 4 cm) | Verificar que el sensor esté montado al menos 4 cm por encima del nivel máximo del agua (`ZONA_CIEGA`). |
| **El ESP32 se reinicia o daña el GPIO 18** | Señal `ECHO` de 5 V conectada directo | Confirmar que el divisor resistivo de **1 kΩ** y **2 kΩ** esté bien conectado a tierra y entregue ~3.33 V. |
| **Las bombas trabajan al revés (encienden cuando deben apagar)** | Módulo de relés con lógica inversa (*Active-HIGH*) | Invertir los estados `LOW`/`HIGH` en `digitalWrite(PUMP_..., ...)` o usar el contacto `NC`. |
| **El LCD enciende pero no muestra caracteres** | Dirección I2C distinta (`0x3F`) o contraste bajo | Cambiar `0x27` por `0x3F` en `LiquidCrystal_I2C lcd(...)` o girar el potenciómetro azul trasero. |
| **Caída de voltaje o reinicio al activar bombas** | Bombas conectadas a los 5 V del ESP32 | Alimentar las bombas exclusivamente desde una fuente externa de **12 V** aislada a través de los contactos del relé. |

---

## 🧠 Conceptos aprendidos

### 1. Modelo Matemático del Tanque Cilíndrico
A partir de la distancia medida por el tiempo de vuelo del pulso ultrasónico ($d = \frac{t \cdot 0.034}{2}$), se determina la columna de agua real:

$$h_{\text{agua}} = H_{\text{recipiente}} - d$$

Con el radio interno del cilindro ($r = 6.0\text{ cm}$), se obtiene el volumen en litros:

$$V_{\text{litros}} = \frac{\pi \cdot r^2 \cdot h_{\text{agua}}}{1000}$$

### 2. Control con Histéresis (*Banda Muerta*)
Para evitar que las bombas oscilen rápidamente (*chattering*) alrededor de un único punto de ajuste (*setpoint*), se emplea una banda de histéresis definida por `LL` y `HL`, protegida mediante candados por software (`LL < HL - 1` y `HL > LL + 1`):

```text
Nivel (%)
 100% ┼───────────────────────────────── (Zona Ciega: 4 cm)
  HL  ┼───────┐                 ┌───────► Apaga Llenado / Enciende Vaciado
      │       │                 │
      │   Llenando          Vaciando
      │  (Relé 1 ON)       (Relé 2 ON)
      │       │                 │
  LL  ┼───────┴─────────────────┴───────► Apaga Vaciado / Enciende Llenado
   0% ┼───────────────────────────────── (Fondo: 21.82 cm)
```

---

## 📊 Flujo del programa

```text
               INICIO
                 │
                 ▼
    Inicializar Serial y LCD I2C
                 │
                 ▼
  Configurar Pines (Sensor, Relés, Botones)
                 │
                 ▼
       Apagar Bombas (Relés HIGH)
                 │
                 ▼
  ┌──────► Leer Botones (SELECT / UP / DOWN)
  │              │
  │              ▼
  │     ¿Pasaron 500 ms (millis)? ── NO ──┐
  │              │                        │
  │             SÍ                        │
  │              │                        │
  │              ▼                        │
  │    Medir Distancia (HC-SR04)          │
  │              │                        │
  │              ▼                        │
  │    Calcular Porcentaje (ALL) y L      │
  │              │                        │
  │              ▼                        │
  │     Evaluar Histéresis (HL / LL)      │
  │              │                        │
  │         ┌────┴────┐                   │
  │         │         │                   │
  │     ¿Llenando?    │                   │
  │         │         │                   │
  │        SÍ        NO                   │
  │         │         │                   │
  │         ▼         ▼                   │
  │    Bomba 1 ON  Bomba 2 ON             │
  │    Bomba 2 OFF Bomba 1 OFF            │
  │         │         │                   │
  │         └────┬────┘                   │
  │              ▼                        │
  │     Actualizar Pantalla LCD           │
  │              │                        │
  └──────────────┴────────────────────────┘
```

---

## 📝 Actividad para el estudiante

Modifique el programa y el circuito para mejorar la seguridad y funcionalidad del sistema hidráulico:

### Nivel 1 — Básico
1. Agregar indicadores visuales con dos LEDs en el tablero (Verde para bomba de llenado activa, Rojo para bomba de vaciado activa).
2. Enviar por el **Monitor Serial** una trama de telemetría cada 500 ms con el formato: `Nivel: XX% | Volumen: X.XXX L | Estado: LLENANDO/VACIANDO`.

### Nivel 2 — Intermedio
1. Implementar un **botón de paro de emergencia / pausa** (o mantener presionado `SELECT` por 2 segundos) que apague ambas bombas (`HIGH`) y muestre `"SISTEMA PAUSADO"` en el LCD.
2. Guardar los valores ajustados de `HL` y `LL` en la memoria no volátil del ESP32 utilizando la librería `Preferences.h`, de modo que no se pierdan al desconectar la energía.

### Nivel 3 — Integración
1. Agregar un **filtro de media móvil** (promedio de 5 lecturas del HC-SR04) para eliminar picos de ruido provocados por las ondas en la superficie del agua al caer el chorro de llenado.
2. Implementar una alarma sonora con **buzzer** si el nivel supera `HL + 5%` (riesgo de desbordamiento) o baja de `LL - 5%` (protección contra trabajo en seco de la bomba de vaciado).

---

## 📈 Extensión: Sistema de control industrial SCADA / IoT

A partir de esta arquitectura de control de nivel con histéresis, el sistema puede escalarse hacia una estación de monitoreo remoto:

```text
  HC-SR04 ──► ESP32 (Control Histéresis + LCD) ──► Wi-Fi (MQTT / HTTP) ──► Dashboard Web / App
                    │
             ┌──────┴──────┐
             ▼             ▼
      Bomba Llenado  Bomba Vaciado
```

---

## 📌 Competencias desarrolladas

- Diseño e implementación de divisores de voltaje para acoplamiento lógico de sensores de 5 V a 3.3 V.
- Adquisición de variables físicas y modelado matemático de volumen en recipientes cilíndricos.
- Programación de lazos de control *On/Off* con histéresis e interbloqueo de seguridad.
- Desarrollo de interfaces de usuario locales mediante pantallas LCD I2C y pulsadores con detección de flanco.
- Control de potencia mediante módulos de relevadores optoacoplados.
- Programación concurrente no bloqueante mediante `millis()` en C/C++ para ESP32.

---

## 👨‍💻 Autor

**Ángel de Jesús Alaniz Guerrero**
**Astrid Atzin Vargas Torres**  
**Edgar Antonio Ramirez Torres**
Sistemas Embebidos — ESP32  
Práctica orientada al desarrollo de sistemas embebidos para automatización, instrumentación y control de procesos hidráulicos.
