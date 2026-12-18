# Grafica en tiempo real del giro en el eje Z del MPU-6050
# Lee del Arduino lineas "tiempo_ms,velocidad,angulo" (MODO_MATLAB = 1)
# Requisitos:  pip install pyserial matplotlib

import serial
from serial.tools import list_ports
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

BAUD = 115200
VENTANA = 20          # segundos visibles en la grafica


def buscar_arduino():
    for p in list_ports.comports():
        texto = (p.description + " " + str(p.manufacturer)).lower()
        if "arduino" in texto or "ch340" in texto or "usb" in texto:
            return p.device
    raise SystemExit("No encontre el Arduino. Revisa el cable USB.")


PUERTO = buscar_arduino()
print("Usando", PUERTO)
arduino = serial.Serial(PUERTO, BAUD, timeout=0.1)

tiempos, velocidades, angulos = [], [], []

fig, (ax_ang, ax_vel) = plt.subplots(2, 1, sharex=True, figsize=(9, 6))
fig.suptitle("MPU-6050 · giro en el eje Z")
linea_ang, = ax_ang.plot([], [], color="tab:red")
linea_vel, = ax_vel.plot([], [], color="black", lw=0.8)
valor = ax_ang.text(0.98, 0.85, "", transform=ax_ang.transAxes, ha="right",
                    fontsize=14, color="tab:red")

ax_ang.set_ylabel("Angulo [grados]")
ax_ang.set_ylim(0, 360)
ax_ang.set_yticks(range(0, 361, 45))
ax_vel.set_ylabel("Velocidad [grados/s]")
ax_vel.set_xlabel("Tiempo [s]")
for ax in (ax_ang, ax_vel):
    ax.grid(True)


def actualizar(frame):
    # lee todo lo que haya llegado desde el ultimo cuadro
    while arduino.in_waiting:
        texto = arduino.readline().decode(errors="ignore").strip()
        datos = texto.split(",")
        if len(datos) != 3:
            continue                     # salta los mensajes de calibracion
        try:
            t = float(datos[0]) / 1000   # ms -> s
            w = float(datos[1])
            ang = float(datos[2])
        except ValueError:
            continue
        tiempos.append(t)
        velocidades.append(w)
        angulos.append(ang)

    if tiempos:
        linea_ang.set_data(tiempos, angulos)
        linea_vel.set_data(tiempos, velocidades)
        fin = max(VENTANA, tiempos[-1])
        ax_vel.set_xlim(fin - VENTANA, fin)
        visibles = [v for t, v in zip(tiempos, velocidades) if t >= fin - VENTANA]
        limite = max(25, max(abs(v) for v in visibles) * 1.1)
        ax_vel.set_ylim(-limite, limite)
        valor.set_text(f"{angulos[-1]:.1f}°")
    return linea_ang, linea_vel, valor


animacion = FuncAnimation(fig, actualizar, interval=50, cache_frame_data=False)
plt.show()
arduino.close()
