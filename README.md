# Giro en el eje Z con el giroscopio del MPU-6050

El giroscopio del **MPU-6050** mide cuántos grados gira el sensor sobre su eje vertical; la medida se comprueba en un banco giratorio impreso en 3D y se grafica en vivo con **Python**.

Práctica de Tópicos de Sensores, Ingeniería Mecatrónica, IPN UPIIH. Hecha con Aldo Andrés Herrera de la Cruz.

## Cómo funciona

<p align="center">
  <img src="imagenes/banco_cad.jpg" width="32%" alt="Banco giratorio diseñado en CAD"/>
  <img src="imagenes/banco_montado.jpg" width="32%" alt="MPU-6050 montado en el banco impreso"/>
  <img src="imagenes/grafica_tiempo_real.jpg" width="32%" alt="Gráfica en tiempo real: 118.8°"/>
</p>

El acelerómetro no ve un giro sobre el eje vertical, porque ahí la gravedad no cambia; el giroscopio sí. El Arduino le quita el offset y acumula la velocidad angular en el tiempo para obtener el ángulo, y `tiempo_real_z.py` grafica ángulo y velocidad en vivo. Para comprobar la medida diseñamos e imprimimos en 3D un **banco giratorio con escala de 0 a 360°**.

## Archivos

| Archivo | Qué es |
|---|---|
| [`MPU6050_angulo_Z.ino`](MPU6050_angulo_Z.ino) | Arduino: quita el offset del giroscopio e integra la velocidad angular |
| [`tiempo_real_z.py`](tiempo_real_z.py) | Python: gráfica en tiempo real del ángulo y la velocidad |

## Documentación

El [reporte técnico](Reporte_MPU6050_Giro_EjeZ.pdf) explica el principio del sensor, las conexiones, el código y las pruebas.

Más prácticas de sensores en mi perfil: [JosuePacheco05](https://github.com/JosuePacheco05).
