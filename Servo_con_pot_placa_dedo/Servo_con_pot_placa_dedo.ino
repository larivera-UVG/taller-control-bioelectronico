//============================================================================
// Universidad Del Valle de Guatemala
// Departamento de Ingeniería Electrónica
// Autor: Luis Alberto Rivera
//============================================================================

// Seleccionar la placa y el puerto (COM) adecuado, en "Herramientas".
// El sistema incluye un Arduino Nano ATmega328P (Old Bootloader).
// El puerto se puede verificar en el Administrador de dispositivos
// de Windows.

#include <Servo.h>

#define V_MAX_ADC         5.0  // Nivel máximo de los puertos ADC del Arduino Nano
#define Ts_MILI           1    // Período de muestreo en milisegundos
#define PIN_BUTTON_CALIB  3    // Para el botón de la calibración
#define PIN_BUTTON_MODO   2    // Para el botón de cambio de modo (ON/OFF)
#define PIN_SERVO         9    // Para el servo
#define PIN_DEL_LED       4    // Para el LED que indica ON u OFF
#define PIN_CALIB_LED     5    // Para el LED que indica estado de calibración
#define PROM_SIZE       100    // Número de muestras para el promedio móvil
#define BUFFER_SIZE   (PROM_SIZE+1) // Tamaño del buffer circular
#define ANG_MAX          50    // Definimos un ángulo máximo para el servo
#define ANG_MIN           5    // así como un ángulo mínimo, para no forzar al servo

// Variables
uint8_t ind = 0, modo = 0;
uint16_t cont = 0, cont_calib = 0;
int16_t ang_servo = ANG_MIN;
float buffer_pot[BUFFER_SIZE] = {0.0};
float prom_movil = 0.0, prom_max = 0.0, prom_min = V_MAX_ADC;
float voltaje_pot;
bool calib = false;

Servo miservo;  // Objeto para el servomotor


// Rutina de configuración
void setup()
{
  miservo.attach(PIN_SERVO);  // Asocia un pin al servo
  miservo.write(ang_servo);   // Posición inicial
  delay(15);
  
  Serial.begin(115200);   // Inicializa el puerto serial
  while (!Serial && millis() < 5000);
  delay(100);

  pinMode(PIN_CALIB_LED, OUTPUT); // configura el pin como salida
  pinMode(PIN_DEL_LED, OUTPUT);   // configura el pin como salida
  pinMode(PIN_BUTTON_CALIB, INPUT_PULLUP);  // configura el pin como entrada
  pinMode(PIN_BUTTON_MODO, INPUT_PULLUP);   // configura el pin como entrada

  digitalWrite(PIN_CALIB_LED, LOW);  // Modo de calibración apagado
  digitalWrite(PIN_DEL_LED, LOW);    // Modo apagado (no se mueve el servo
}


// Ciclo principal
void loop()
{
  muestreo();

  // Se determina el ángulo para el servo, según el promedio móvil y el rango calibrado.
  ang_servo = (int16_t)( (1.0*ANG_MAX-1.0*ANG_MIN)*(prom_movil-prom_min)/(prom_max-prom_min)+ANG_MIN );

  // Para evitar que el ángulo se salga del rango definido
  if(ang_servo < ANG_MIN)
     ang_servo = ANG_MIN;
  if(ang_servo > ANG_MAX)
     ang_servo = ANG_MAX;
    
  if((cont == 0) && (modo == 1))  // Para no modificar el ángulo del servo cada vez,
  {                               // lo cual sería innecesario (va muy rápido).
    miservo.write(ang_servo);
  }
  cont = (cont + 1) % 15;         // Cada 15 ciclos se modifica el ángulo.

  imprime();  // Para enviar los distintos valores de interés al puerto serial,
              // y que se logra una buena visualización de la señal, los valores
              // promedio de la señal rectificada, márgenes, y los valores
              // máximo y mínimo de la calibración.

  // Si se presiona el botón, cambiar de modo (ON/OFF)
  if(!digitalRead(PIN_BUTTON_MODO))
  {
    delay(500); // anti rebote

    if(calib)   // Sólo si ya se ha calibrado aunque sea una vez se puede pasar a ON.
      modo = (modo + 1) % 2;
    else
      modo = 0;
      
    digitalWrite(PIN_DEL_LED, modo);
  }

  if(!digitalRead(PIN_BUTTON_CALIB))
  {
    delay(500);
    calibrar();
  }

  delay(Ts_MILI);
}


// Función que toma una muestra, la convierte a valor de voltaje,
// y la guarda en un buffer circular. Luego, recalcula el promedio
// móvil (funciona como un filtro para la señal).
void muestreo()
{
  // Obtener la lectura y el promedio móvil
  // La lectura del ADC está entre 0 y 1023 (10 bits), por lo que se convierte
  voltaje_pot = analogRead(A0)*V_MAX_ADC/1023.0;    // a un valor de voltaje.
  buffer_pot[ind] = voltaje_pot;
  prom_movil = prom_movil + (buffer_pot[ind] - buffer_pot[(ind+1)%BUFFER_SIZE])/PROM_SIZE;
  ind = (ind + 1) % BUFFER_SIZE; // Incrementa el índice del buffer circular.
}


// Función para enviar distintos valores al puerto serial, lo que permite
// la visualización en el Serial Plotter.
void imprime()
{
  Serial.print(voltaje_pot);  // Señal en crudo
  Serial.print(" ");
  Serial.print(prom_movil);   // Señal filtrada
  Serial.print(" ");
  Serial.print(V_MAX_ADC);    // Valor máximo según el microcontrolador
  Serial.print(" ");
  Serial.print(0.0);          // Valor mínimo (0 V)
  Serial.print(" ");
  Serial.print(prom_max);     // Máximo obtenido en la calibración
  Serial.print(" ");
  Serial.println(prom_min);   // Mínimo obtenido en la calibración
}


// Función para el proceso de calibración. Se determina el máximo y mínimo
// del movimiento del potenciómetro, para mapear eso a los ángulos máximo
// y mínimo del servo.
void calibrar()
{
  digitalWrite(PIN_DEL_LED, LOW);     // Mientras se calibra, el modo es OFF
  digitalWrite(PIN_CALIB_LED, HIGH);  // Indica modo de calibración

  cont_calib = 0;
  // prom_movil = 0.0;
  prom_max = 0.0;
  prom_min = V_MAX_ADC;

   // Ciclo para calibración
  while(digitalRead(PIN_BUTTON_CALIB))
  {
    muestreo();
    
    if(prom_movil > prom_max)
      prom_max = prom_movil;

    if(cont_calib < PROM_SIZE)
      cont_calib++;
    else if(prom_movil < prom_min)
      prom_min = prom_movil;
    
    imprime();
    
    delay(Ts_MILI);
  }

  digitalWrite(PIN_CALIB_LED, LOW);  // Indica que la calibración terminó

  delay(500);
  modo = 1;   // Luego de calibrar, siempre se pasa al modo ON
  digitalWrite(PIN_DEL_LED, HIGH);  // Indica modo ON

  calib = true;
}
