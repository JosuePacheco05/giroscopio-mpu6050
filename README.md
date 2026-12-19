# Giro en el eje Z con el giroscopio del MPU-6050

Un Arduino lee el giroscopio del MPU-6050 a 200 Hz, le quita el offset e integra la velocidad angular para saber cuántos grados giró el sensor sobre su eje vertical. Un script de Python lo grafica en vivo.

Práctica de Tópicos de Sensores, Ingeniería Mecatrónica, IPN UPIIH. Hecha con Aldo Andrés Herrera de la Cruz.

<p align="center">
  <img src="imagenes/banco_montado.jpg" width="40%" alt="MPU-6050 montado en el banco giratorio impreso en 3D"/>
  <img src="imagenes/grafica_tiempo_real.jpg" width="48%" alt="Gráfica en tiempo real: 118.8°"/>
</p>

## Requisitos

**Hardware**

- Arduino (Uno, Nano o Mega) y módulo MPU-6050 (I2C, dirección `0x68`)
- Opcional: el banco giratorio con escala de 0 a 360° para comprobar la medida (el diseño está en el reporte)

**Software**

- Arduino IDE (solo usa `Wire.h`, que ya viene incluida)
- Python 3 con `pyserial` y `matplotlib`:
  ```
  pip install pyserial matplotlib
  ```

## Conexiones

| MPU-6050 | Arduino Uno / Nano |
|---|---|
| VCC | 5 V |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

En el Mega, SDA y SCL son los pines 20 y 21.

## Cómo correrlo

1. Sube `MPU6050_angulo_Z.ino` al Arduino.
2. Deja el sensor **quieto** al encender: durante unos 6 s promedia 2000 lecturas para sacar el offset.
3. Para la gráfica, cierra el monitor serie y corre:
   ```
   python tiempo_real_z.py
   ```
   El script busca solo el puerto del Arduino y muestra el ángulo y la velocidad de los últimos 20 s.

## Qué manda el Arduino

A 115200 baudios, una línea cada 10 muestras (20 por segundo). Con `MODO_MATLAB 1`, que es lo que lee el script:

```
12345,35.210,118.842
```

tiempo en ms, velocidad angular en °/s y ángulo en grados (0 a 360). Con `MODO_MATLAB 0` las líneas salen en texto para leerlas en el monitor serie (`wz = ... deg/s   thetaZ = ... deg`).

## Configuración

Al inicio de `MPU6050_angulo_Z.ino`:

| Constante | Para qué |
|---|---|
| `GIRO_RANGO` | Rango del giroscopio: 0 = ±250 °/s, 1 = ±500 °/s (2 y 3 = ±1000 y ±2000) |
| `AJUSTE_ESCALA` | Factor para corregir la escala si una vuelta completa no marca 360° |
| `USAR_SIMPSON` | 1 = integra con Simpson 1/3, 0 = con trapecio |
| `MODO_MATLAB` | 1 = salida en CSV para graficar, 0 = salida en texto |

## Si algo no funciona

- **`Advertencia: identificacion diferente a 0x68`:** el sensor no responde bien; revisa SDA y SCL.
- **El ángulo se va moviendo con el sensor quieto (deriva):** se movió durante la calibración; reinicia el Arduino sin tocarlo.
- **Aviso de saturación:** giraste más rápido que el rango; sube `GIRO_RANGO`.
- **`No encontre el Arduino`:** el script no reconoce el puerto; revisa el cable o cambia `buscar_arduino()` en `tiempo_real_z.py`.

## Estructura

```
MPU6050_angulo_Z.ino           offset, integración (Simpson o trapecio) y salida por serie
tiempo_real_z.py               gráfica en vivo del ángulo y la velocidad
imagenes/                      banco giratorio y capturas
Reporte_MPU6050_Giro_EjeZ.pdf
```

## Documentación

El [reporte técnico](Reporte_MPU6050_Giro_EjeZ.pdf) explica el principio del giroscopio, los métodos de integración, el diseño del banco giratorio y las pruebas.
