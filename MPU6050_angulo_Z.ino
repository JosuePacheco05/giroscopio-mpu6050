

#include <Wire.h>

// Selección del rango del giroscopio
// 0 = ±250 °/s
// 1 = ±500 °/s
#define GIRO_RANGO 1

// Corrección de escala
const float AJUSTE_ESCALA = 1.000;

#define USAR_SIMPSON 1 // Método de integración 1simsom 0 trape
#define MODO_MATLAB 1 
#define MPU6050 0x68// I2C

// Registros del MPU6050
#define PWR_MGMT_1   0x6B
#define CONFIG_REG   0x1A
#define SMPLRT_DIV   0x19
#define GYRO_CONFIG  0x1B
#define GYRO_Z_H     0x47
#define WHO_AM_I     0x75

// Configuración de sensibilidad
const byte CONFIG_GIRO[4] = {
  0x00,
  0x08,
  0x10,
  0x18
};

const float SENSIBILIDAD[4] = {
  131.0,
  65.5,
  32.8,
  16.4
};

const int LIMITE_GIRO[4] = {
  250,
  500,
  1000,
  2000
};

const float SENS_GZ = SENSIBILIDAD[GIRO_RANGO];

// ---------------------- MUESTREO ---------------------------------

const unsigned long PERIODO = 5000;  // 5 ms = 200 Hz
const byte MUESTRAS_SALIDA = 10;     // salida cada 10 muestras

// ---------------------- VARIABLES --------------------------------

// Lectura del giroscopio
int16_t lecturaZ = 0;

// Corrección del offset
float offsetZ = 0.0;

// Velocidades angulares
float velocidadActual = 0.0;
float velocidadAnterior = 0.0;

// Ángulo acumulado
float anguloAcumulado = 0.0;
float anguloZ = 0.0;

// Variables utilizadas por Simpson
float velocidadBase = 0.0;
float intervaloAnterior = 0.0;
float anguloSimpson = 0.0;

bool primerCalculo = true;

// Tiempo
unsigned long tiempoAnterior = 0;

// Contador para impresión
byte contadorSalida = 0;

// Indicador de saturación
bool huboSaturacion = false;



void escribirMPU(byte registro, byte dato)
{
  Wire.beginTransmission(MPU6050);
  Wire.write(registro);
  Wire.write(dato);
  Wire.endTransmission();
}


byte leerMPU(byte registro)  // Lectura de un registro de 8 bits
{
  Wire.beginTransmission(MPU6050);
  Wire.write(registro);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU6050, (byte)1);

  return Wire.read();
}

void obtenerGiroZ()   // Lectura de la velocidad angular del eje Z
{
  Wire.beginTransmission(MPU6050);
  Wire.write(GYRO_Z_H);
  Wire.endTransmission(false);

  Wire.requestFrom(MPU6050, (byte)2);

  byte parteAlta = Wire.read();
  byte parteBaja = Wire.read();

  lecturaZ = ((int16_t)parteAlta << 8) | parteBaja;
}


void iniciarMPU() //                    CONFIGURACIÓN DEL MPU6050
{

  escribirMPU(PWR_MGMT_1, 0x80);  // Reiniciar MPU6050
  delay(100);
  escribirMPU(PWR_MGMT_1, 0x03);  // Activar MPU 
  delay(10);
  escribirMPU(CONFIG_REG, 0x03);   // Filtro digital
  escribirMPU(SMPLRT_DIV, 0x04);  // 1000 Hz / (1 + 4) = 200 Hz
  escribirMPU(GYRO_CONFIG, CONFIG_GIRO[GIRO_RANGO]);  // Selección del rango del giroscopio

  delay(50);
}



void calcularOffset()   //  CALIBRACIÓN
{
  const int NUM_LECTURAS = 2000;

  double suma = 0;

  
  Serial.println("Calibrando sensor, mantener estatico");

 

  for (int i = 0; i < NUM_LECTURAS; i++)
  {
    obtenerGiroZ();

    suma += lecturaZ;

    delay(3);
  }

  offsetZ = suma / NUM_LECTURAS;

  Serial.print("Offset obtenido: ");
  Serial.println(offsetZ, 3);
}


//Sim
// Cuando los intervalos son iguales:
// Integral = h/3 * (f0 + 4f1 + f2)

float calcularSimpson(float f0,
                      float f1,
                      float f2,
                      float h1,
                      float h2)
{
  float intervaloTotal = h1 + h2;

  return (intervaloTotal / 6.0) *
         (
           (2.0 - h2 / h1) * f0
           +
           ((intervaloTotal * intervaloTotal) /
            (h1 * h2)) * f1
           +
           (2.0 - h1 / h2) * f2
         );
}



float limitarAngulo(float valor) // CONVERSIÓN A 0 - 360°
{
  valor = fmod(valor, 360.0);

  if (valor < 0)
  {
    valor += 360.0;
  }

  return valor;
}


void setup()  // SETUP
{
  Serial.begin(115200);

  Serial.println();
  Serial.println("Iniciando MPU6050...");

  Wire.begin();
  Wire.setClock(400000);

#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);
#endif

  delay(50);

  // Configurar sensor
  iniciarMPU();

  // Comprobar identificación
  byte identificacion = leerMPU(WHO_AM_I);

  Serial.print("WHO_AM_I = 0x");
  Serial.println(identificacion, HEX);

  if (identificacion != 0x68)
  {
    Serial.println("Advertencia: identificacion diferente a 0x68");
  }

  Serial.print("Rango seleccionado: ±");
  Serial.print(LIMITE_GIRO[GIRO_RANGO]);
  Serial.println(" deg/s");

  Serial.print("Sensibilidad: ");
  Serial.println(SENS_GZ, 2);

  Serial.print("Factor de escala: ");
  Serial.println(AJUSTE_ESCALA, 4);

  // Calibrar sensor
  calcularOffset();

  // Inicializar tiempo
  tiempoAnterior = micros();

  Serial.println("Sensor listo.");
  Serial.println();
}



void loop()
{
  unsigned long tiempoActual = micros();

  // Esperar hasta cumplir el periodo de muestreo
  if (tiempoActual - tiempoAnterior < PERIODO)
  {
    return;
  }

  // Obtener intervalo de tiempo real
  float deltaT =
      (tiempoActual - tiempoAnterior) * 0.000001;

  tiempoAnterior = tiempoActual;


  //lectura giro
  obtenerGiroZ();


  // Detectar posible saturación
  if (lecturaZ >= 32700 || lecturaZ <= -32700)
  {
    huboSaturacion = true;
  }

  velocidadActual =    // Convertir lectura del sensor a °/s
      ((float)lecturaZ - offsetZ)
      / SENS_GZ
      * AJUSTE_ESCALA;



#if USAR_SIMPSON  //   INTEGRACIÓN NUMÉRICA

  // Método de Simpson 1/3
  if (primerCalculo)
  {
    // Al inicio solamente tenemos dos puntos.
    // Utilizamos trapecio como aproximación inicial.

    anguloAcumulado =
        anguloSimpson
        +
        deltaT *
        (velocidadAnterior + velocidadActual)
        * 0.5;

    velocidadBase = velocidadAnterior;

    intervaloAnterior = deltaT;
  }
  else
  {
    // Ya tenemos tres puntos y podemos aplicar Simpson.

    anguloSimpson +=
        calcularSimpson(
          velocidadBase,
          velocidadAnterior,
          velocidadActual,
          intervaloAnterior,
          deltaT
        );

    anguloAcumulado = anguloSimpson;
  }

  // Alternar entre cálculo provisional y Simpson
  primerCalculo = !primerCalculo;


#else

  // Método del trapecio
  

  anguloAcumulado +=
      deltaT *
      (velocidadAnterior + velocidadActual)
      * 0.5;

#endif


  // Guardar velocidad actual para la siguiente iteración
  velocidadAnterior = velocidadActual;


  // Convertir ángulo a 0 - 360°
  anguloZ = limitarAngulo(anguloAcumulado);



  contadorSalida++;

  if (contadorSalida >= MUESTRAS_SALIDA)
  {
    contadorSalida = 0;


    // Aviso de saturación
    if (huboSaturacion)
    {
      Serial.println(
        "AVISO: saturacion detectada. "
        "Considere aumentar el rango."
      );

      huboSaturacion = false;
    }


#if MODO_MATLAB

    // Formato:
    // tiempo, velocidad angular, angulo

    Serial.print(millis());
    Serial.print(",");

    Serial.print(velocidadActual, 3);
    Serial.print(",");

    Serial.println(anguloZ, 3);


#else

    Serial.print("wz = ");
    Serial.print(velocidadActual, 3);

    Serial.print(" deg/s   ");

    Serial.print("thetaZ = ");
    Serial.print(anguloZ, 3);

    Serial.println(" deg");

#endif
  }
}
