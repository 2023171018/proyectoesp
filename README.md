📱 Proyecto Touch

Aplicación que recibe datos desde un sensor táctil, los procesa y los almacena en una base de datos MongoDB. Ideal para proyectos de interacción física, IoT o monitoreo táctil.

🧩 Contenido del repositorio

Estructura sugerida (ajústala según tu proyecto real):

touch/
├── src/
│   ├── main.py                # Punto de entrada principal
│   ├── touch_sensor.py        # Lógica para leer el sensor táctil
│   ├── mongodb_client.py      # Conexión y operaciones con MongoDB
│   └── config.py              # Configuración (MongoDB, parámetros del sensor)
│
├── docs/                      # Documentación
├── tests/                     # Pruebas
├── requirements.txt           # Dependencias
├── README.md                  # Este archivo
└── LICENSE                    # Opcional

🚀 Cómo empezar
1️⃣ Clonar el repositorio
git clone https://github.com/2023171018/touch.git
cd touch

2️⃣ Instalar dependencias
pip install -r requirements.txt

3️⃣ Ejecutar la aplicación
python src/main.py


Si tu archivo principal tiene otro nombre, cámbialo ahí.

📡 ¿Qué hace el proyecto Touch?

Este proyecto puede incluir:

✔️ Lectura de datos desde un sensor táctil (touch sensor, capacitativo o pantalla táctil).
✔️ Procesamiento de los eventos táctiles (presión, coordenadas, duración, etc.).
✔️ Envío y almacenamiento de datos en MongoDB.
✔️ API opcional para consultar los datos almacenados.
✔️ Registro histórico para análisis (ID del evento, timestamp, intensidad, etc.).

🛢️ Estructura de datos en MongoDB (ejemplo)

Los documentos pueden verse así:

{
  "sensor_id": "touch01",
  "touched": true,
  "x": 105,
  "y": 240,
  "strength": 0.82,
  "timestamp": "2025-11-21T18:25:00Z"
}

🔧 Configuración

Dentro de config.py deberías tener algo como:

MONGO_URI = "mongodb://localhost:27017/"
DB_NAME = "touchDB"
COLLECTION_NAME = "touch_events"

SENSOR_PIN = 4            # Ejemplo
SENSITIVITY = 0.7         # Umbral de activación


⚠️ Si usas una Raspberry Pi, ESP32 o hardware real, revisa:

Pines correctos

Librerías del sensor

Calibración de valores táctiles

🧪 Ejecutar pruebas

Si tienes tests:

pytest


o

python -m unittest

📝 Buenas prácticas

Usa un entorno virtual (venv) para las dependencias.

Sigue PEP 8 para mantener un código limpio.

Documenta funciones con docstrings.

Si almacenas coordenadas o eventos de usuario, maneja los datos con responsabilidad.
