# Integración industrial asistida por inteligencia artificial generativa

**Grupo Universitario de Automatización (GUDA)**  
**Universidad Tecnológica Nacional – Facultad Regional Resistencia (UTN–FRRe)**  
Resistencia, Chaco, Argentina

## 1. Presentación

Este repositorio acompaña el trabajo de investigación *Integración industrial asistida por inteligencia artificial generativa*. Está dirigido a estudiantes, docentes, investigadores y profesionales que deseen reutilizar instrumentos industriales, construir sistemas de medición a medida e incorporar sus datos a aplicaciones informáticas.

En muchos laboratorios y empresas existen instrumentos que continúan funcionando, pero cuya integración con sistemas modernos resulta difícil por la falta de controladores, documentación accesible o interfaces compatibles. La propuesta consiste en utilizar la inteligencia artificial generativa como asistente durante el desarrollo de esas interfaces, aprovechando microcontroladores de bajo costo y herramientas de programación accesibles.

El objetivo no es incorporar IA dentro de cada sensor, sino ayudar al profesional a resolver la conexión eléctrica, interpretar el protocolo, elaborar el programa y verificar su funcionamiento. Una vez desarrollada la interfaz, la aplicación puede trabajar con las variables físicas sin tener que conocer todos los detalles internos del instrumento.

Los ejemplos pueden utilizarse sin instalar ROS o ROS 2 para las tareas de adquisición descritas. El enfoque es complementario a dichas plataformas y no pretende reemplazar sus funciones generales de integración robótica.

## 2. Desarrollos

| Caso | Equipamiento | Variable | Resultado y alcance |
| --- | --- | --- | --- |
| 1. Escáner láser | SICK S3000, ESP32-WROOM-32 y Jetson Nano | Distancia y perfil del entorno | Decodificación de telegramas y visualización 2D en Python; captura experimental documentada. |
| 2. Balanza industrial | Balanza con interfaz serie y ESP8266 | Masa | Adquisición ASCII y recepción inalámbrica UDP documentadas como módulos separados. |
| 3. Sensor de temperatura | PT100 de tres hilos, MAX31865, ESP32 y OLED | Temperatura y resistencia | Lectura local y diagnóstico de fallas documentados en el firmware. |

### Metodología común

```mermaid
flowchart LR
    A[Relevar el instrumento] --> B[Diseñar la interfaz con asistencia de IA]
    B --> C[Experimentar y verificar]
    C --> D[Documentar y reutilizar]
    C -->|Errores y observaciones| B
```

El procedimiento parte de una necesidad de medición, continúa con la interpretación de manuales y señales, la adaptación eléctrica y el desarrollo del software, y finaliza con pruebas físicas y documentación. La IA asiste al ingeniero durante estas etapas; los programas finales realizan operaciones deterministas y no requieren una conexión a ChatGPT para funcionar.

## 3. Organización propuesta del repositorio

Los nombres de los archivos corresponden a los programas identificados en los desarrollos. Las carpetas siguientes constituyen una propuesta de organización; deberán crearse y completarse al cargar el material definitivo en GitHub.

```text
integracion-industrial-ia/
├── README.md
├── sick-s3000/
│   ├── S3000_Paso6_Visualizador/
│   │   └── S3000_Paso6_Visualizador.ino
│   └── visualizador_s3000.py
├── balanza-industrial/
│   ├── balanza_1/
│   │   └── balanza_1.ino
│   └── balanza_2/
│       └── balanza_2.ino
├── pt100/
│   └── PT100_MAX31865_OLED_ESP32/
│       └── PT100_MAX31865_OLED_ESP32.ino
├── ejemplos/
│   └── ESP_A_Receptor_UDP/
│       └── ESP_A_Receptor_UDP.ino
└── docs/
    ├── diagramas de conexión
    └── capturas y documentación experimental
```

El firmware final del S3000 se identifica como `S3000_Paso6_Visualizador.ino` en la versión de código de referencia; en el manuscrito se menciona como `s3000_6.ino`. Verificar que el archivo publicado corresponda a la versión de salida automática a 230400 baudios. Los sketches de balanza y el ejemplo UDP se mencionan con los nombres del manuscrito; su incorporación y revisión son necesarias para completar el repositorio.

Cada sketch de Arduino debe estar dentro de una carpeta con el mismo nombre base que el archivo `.ino`. Esto permite abrirlo directamente desde Arduino IDE.

## 4. Requisitos generales

- Arduino IDE con el soporte para las placas ESP32 y ESP8266 instalado.
- Cable USB de datos y la placa correspondiente a cada ejemplo.
- Instrumentos, módulos adaptadores y fuentes de alimentación compatibles con el montaje.
- Para el visualizador del S3000: Python 3.6 o superior, con PySerial, NumPy y Matplotlib, en un equipo Linux con entorno gráfico (por ejemplo, Jetson Nano).

Para instalar el soporte de las placas, abrir el gestor de placas de Arduino IDE, buscar `esp32` (Espressif Systems) o `esp8266` (ESP8266 Community), según el caso, y seleccionar el modelo de placa utilizado. Si el paquete no aparece, seguir las instrucciones de instalación de su proyecto oficial:

- [Arduino-ESP32](https://github.com/espressif/arduino-esp32)
- [Arduino core for ESP8266](https://github.com/esp8266/Arduino)

Las versiones exactas de los núcleos, bibliotecas y sistema operativo empleados deben registrarse al publicar la versión reproducible. No se ha verificado la compatibilidad con todas sus versiones.

> **Importante:** verificar tensiones, polaridades, pinout y alimentación antes de energizar. Las entradas GPIO de ESP32 y ESP8266 utilizan lógica de 3,3 V. No conectar directamente señales industriales RS-232, RS-422 ni salidas de 24 V a estas entradas.

---

## 5. Caso 1. Recuperación de datos del escáner SICK S3000

### Objetivo

Recuperar las mediciones de un escáner láser disponible en el laboratorio y representar su perfil bidimensional en una computadora con Linux, sin depender de un controlador ROS para esta tarea.

### Materiales

- Escáner láser SICK S3000 con salida continua de mediciones configurada.
- ESP32-WROOM-32 (placa de 38 pines utilizada en el proyecto).
- Conversor RS-422 a RS-232.
- Módulo MAX3232 compatible con lógica de 3,3 V.
- Jetson Nano con Linux, o equipo Linux compatible con las dependencias del visualizador.
- Fuentes y cables apropiados para cada dispositivo.

### Arquitectura y configuración

```text
SICK S3000
    │ RS-422
    ▼
Conversor RS-422 / RS-232
    │ RS-232
    ▼
MAX3232
    │ UART, lógica de 3,3 V
    ▼
ESP32-WROOM-32
    │ USB serie (DIST_CM y FLAGS)
    ▼
Jetson Nano / Linux / Python
    │
    ▼
Perfil bidimensional del entorno
```

| Parámetro | Configuración |
| --- | --- |
| UART del ESP32 | UART2 |
| RX | GPIO16, desde la salida lógica del MAX3232 |
| TX | GPIO17, en reposo; el programa no transmite al escáner |
| Enlace con el escáner | 38400 baudios, 8N1, sin control de flujo |
| Enlace USB con Python | 230400 baudios |
| Formato reconocido | Telegrama versión 1.03, 1548 bytes |
| Identificadores | `0xBBBB`, `0x1111` |
| Puntos por barrido | 761 |
| Campo angular | 190° (−95° a +95°) |
| Separación angular | 0,25° |

Conectar la salida diferencial del escáner a la entrada del conversor RS-422, respetando las señales y polaridades según los manuales del escáner y del adaptador específico. Conectar el lado RS-232 al MAX3232 y la salida lógica de recepción de este último al GPIO16 del ESP32. Mantener la referencia de masa apropiada en el lado lógico y respetar cualquier aislamiento del adaptador. El GPIO17 no necesita conectarse al instrumento para esta aplicación de solo lectura. El diagrama anterior es funcional: no sustituye el pinout del conector industrial ni el esquema de alimentación.

### Paso 1. Cargar el firmware

1. Abrir `S3000_Paso6_Visualizador.ino` en Arduino IDE.
2. Seleccionar la placa ESP32 y su puerto USB.
3. Compilar y cargar el programa.
4. Abrir el monitor serie a **230400 baudios**.
5. Comprobar que aparece `CRC self-test: OK` y que comienzan a recibirse barridos con `CRC=OK`, siempre que el escáner esté configurado para transmitir el formato admitido.

El firmware busca la cabecera del telegrama, valida el formato y verifica el CRC-16 (polinomio `0x1021`, inicialización `0xFFFF`). A continuación extrae las distancias y los indicadores de cada punto, conservando el identificador del barrido. Contabiliza errores de formato, CRC y UART para facilitar el diagnóstico.

### Paso 2. Interpretar la salida del ESP32

Cada barrido aceptado produce un resumen de diagnóstico y dos líneas CSV:

```text
DIST_CM,<scan_id>,<d0>,<d1>,...,<d760>
FLAGS,<scan_id>,<f0>,<f1>,...,<f760>
```

El ejemplo es esquemático; los puntos suspensivos no forman parte del mensaje real.

| Campo | Significado |
| --- | --- |
| `scan_id` | Identificador del barrido leído del telegrama. |
| `d0` a `d760` | 761 distancias enteras, expresadas en centímetros (0 a 8191 según la máscara del formato). |
| `f0` a `f760` | 761 indicadores de tres bits (0 a 7). |

Cada línea contiene 763 campos. Las dos líneas deben tener el mismo identificador de barrido. Los límites numéricos son los del formato, no una garantía del alcance o de la validez metrológica del instrumento. Los indicadores deben interpretarse según la documentación del fabricante.

Para una palabra de medición `w` de 16 bits:

```cpp
distancia_cm = w & 0x1FFF;
flags = w >> 13;
```

### Paso 3. Ejecutar el visualizador en Linux

En una distribución Debian/Ubuntu compatible, instalar las dependencias de Python del sistema:

```bash
sudo apt update
sudo apt install python3 python3-serial python3-numpy python3-matplotlib
```

Comprobar el puerto del ESP32 y el intérprete:

```bash
ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null
which python3
/usr/bin/python3 -c "import serial, numpy, matplotlib; print('Dependencias OK')"
```

Cerrar el monitor serie de Arduino IDE para liberar el puerto. Desde la raíz del repositorio, ejecutar:

```bash
cd sick-s3000
/usr/bin/python3 visualizador_s3000.py --puerto /dev/ttyUSB0
```

Cambiar `/dev/ttyUSB0` por el puerto real. Si el equipo utiliza un entorno virtual, instalar y ejecutar las dependencias con el mismo intérprete. Si Linux deniega el acceso al puerto y este pertenece al grupo `dialout`, se puede añadir el usuario a dicho grupo:

```bash
sudo usermod -aG dialout "$USER"
```

Cerrar la sesión de usuario y volver a iniciarla para aplicar el cambio.

Opciones del visualizador:

| Opción | Función |
| --- | --- |
| `--puerto /dev/ttyUSB0` | Seleccionar puerto serie. |
| `--alcance 5` | Ajustar el alcance visible del gráfico en metros. No modifica el sensor. |
| `--espejo` | Invertir el eje lateral X si la orientación física lo requiere. |
| `--ocultar-flags` | Ocultar puntos cuyos indicadores sean distintos de cero. No es un filtro de seguridad. |
| `--help` | Mostrar las opciones disponibles. |

### Paso 4. Verificar los resultados

La aplicación convierte las distancias polares a coordenadas cartesianas, con el escáner en el origen, X lateral e Y frontal:

```text
theta_i = -95 + 0.25*i   (grados), i = 0...760
d_i = distancia_cm_i / 100
x_i = d_i * sen(theta_i)
y_i = d_i * cos(theta_i)
```

Para las funciones trigonométricas se convierten los ángulos a radianes. La muestra de índice 380 corresponde al frente del escáner (0°). El visualizador no dibuja distancias nulas, diferencia los puntos con indicadores no nulos y borra la representación si pasan más de dos segundos sin recibir un barrido reciente.

En la captura experimental presentada en el artículo se registraron:

| Indicador | Valor observado |
| --- | --- |
| Barridos aceptados por Python | 58 |
| Descartes CSV | 0 |
| Identificador del barrido mostrado | 4823 |
| Distancia frontal central | 110 cm (1,10 m) |
| Puntos con flags no nulos en el barrido mostrado | 0 |
| Distancias nulas en el barrido mostrado | 0 |

Estos resultados corresponden a una captura concreta. No representan una medición de precisión, tasa de pérdidas o frecuencia efectiva de adquisición. A 38400 baudios, el límite ideal del enlace es aproximadamente 2,48 telegramas completos por segundo (1548 bytes, 10 bits por byte), sin considerar pausas. No equivale a la frecuencia interna del escáner.

### Diagnóstico básico

| Síntoma | Verificación recomendada |
| --- | --- |
| No llegan bytes al ESP32 | Revisar alimentación, continuidad de cables, salida continua del escáner, polaridad RS-422 y adaptación de niveles. |
| Aumentan los errores CRC o de formato | Confirmar baudios, versión y estructura del telegrama; revisar la señal y el cableado. |
| Adaptador caliente o consumo anormal | Desenergizar y revisar conexiones, alimentación y posibles conflictos entre salidas. |
| Python no abre el puerto | Cerrar otros programas serie; comprobar nombre del dispositivo y permisos. |
| No aparece el perfil | Verificar USB a 230400, recepción de ambos registros y coincidencia del identificador. |

> **Advertencia de seguridad:** este desarrollo se limita a adquisición y monitoreo experimental. No reemplaza las salidas de seguridad OSSD del SICK S3000, no certifica una zona de protección y no debe utilizarse para autorizar el movimiento de robots ni para detener máquinas como función de seguridad. Mantener las protecciones independientes y validadas.

---

## 6. Caso 2. Integración de una balanza industrial

### Objetivo

Recuperar la masa de una balanza industrial disponible e incorporarla a un sistema de monitoreo y trazabilidad alimentaria sin depender de un controlador específico de ROS.

### Módulos documentados

| Archivo | Función |
| --- | --- |
| `balanza_1.ino` | Consulta de la balanza por interfaz serie, extracción y validación de la masa. |
| `balanza_2.ino` | Punto de acceso Wi-Fi y receptor de mensajes numéricos por UDP. |
| `ESP_A_Receptor_UDP.ino` | Ejemplo adicional de recepción UDP originalmente desarrollado para datos de un volante; no es un emisor de pesajes. |

Las especificaciones siguientes se basan en el manuscrito. Antes de reproducir este caso, es necesario incorporar los archivos originales y contrastar sus parámetros y dependencias con el código definitivo.

### Adquisición serie

```text
Balanza industrial ── RS-232 ── Adaptador de niveles ── ESP8266
                                                              │
                                                              ▼
                                                       Masa validada
```

| Parámetro | Valor documentado |
| --- | --- |
| Microcontrolador | ESP8266 |
| RX de la interfaz serie por software | GPIO14 (D5 en NodeMCU) |
| TX de la interfaz serie por software | GPIO12 (D6 en NodeMCU) |
| Velocidad | 9600 baudios |
| Consulta | Carácter ASCII `2` (`0x32`) |
| Inicio de respuesta | STX (`0x02`) |
| Fin del campo de interés | CR (`0x0D`) |
| Unidad de adquisición | kg; conversión a g para presentación |
| Límite numérico de aceptación | Magnitud de 70 kg |
| Ventana de consulta | 100 ms |
| Tiempo de señalización de captura incompleta o lectura desactualizada | 6000 ms |

El programa extrae el primer campo de la respuesta, lo convierte mediante `strtof` y rechaza mensajes vacíos, caracteres remanentes, valores no finitos y magnitudes superiores al límite configurado. El valor de 70 kg es un parámetro del programa y no una capacidad nominal verificada de la balanza.

Para ensayar este módulo:

1. Identificar el modelo de la balanza y obtener su pinout, parámetros serie y protocolo de consulta.
2. Instalar el soporte ESP8266 en Arduino IDE y conectar la interfaz de niveles adecuada (por ejemplo, MAX3232 si el instrumento entrega RS-232 y el lado lógico es de 3,3 V).
3. Revisar las conexiones RX/TX, referencia de masa, formato y velocidad en `balanza_1.ino` antes de compilar y cargar.
4. Abrir el monitor serie a la velocidad definida por el propio sketch y comprobar que las lecturas son coherentes con las indicadas por el instrumento.
5. Comparar con masas de referencia y registrar lecturas incorrectas, desconexiones y tiempos de respuesta.

No asumir que cualquier balanza RS-232 utiliza el mismo telegrama ni enviar comandos desconocidos sin consultar su documentación.

### Recepción inalámbrica por UDP

`balanza_2.ino` implementa un receptor ESP8266 que crea un punto de acceso Wi-Fi y escucha datagramas UDP en el puerto **4210**. Según el manuscrito, comprueba la longitud y el contenido numérico de los mensajes e indica la ausencia de datos después de seis segundos.

UDP permite intercambiar datagramas sin establecer una conexión previa, pero no garantiza entrega, orden ni ausencia de duplicados. Para probar el receptor de forma independiente, conectar una computadora a su punto de acceso, verificar la dirección IP y credenciales definidas en el firmware y enviar datagramas de prueba con el formato numérico que admita el código. Comprobar la recepción de valores válidos y el tratamiento de mensajes incorrectos o ausentes.

**Alcance del material:** los programas de adquisición serie y recepción UDP son módulos separados. El emisor UDP de la balanza, el servicio web y la página HTML de la integración descrita no están documentados en los archivos identificados. Por tanto, no debe esperarse que la combinación de estos dos sketches constituya por sí sola un sistema completo de trazabilidad. Para completarlo se requiere implementar o recuperar esos componentes y asociar cada pesaje con su lote, producto, fecha, instrumento y estado de validez.

---

## 7. Caso 3. Medición de temperatura mediante PT100

### Objetivo

Construir un módulo de medición de temperatura a medida del laboratorio, con lectura de una PT100, conversión mediante MAX31865 y presentación de los datos en una pantalla OLED.

### Materiales y software

- ESP32.
- Sensor PT100 de tres hilos.
- Módulo MAX31865 apto para PT100 y configurado para tres hilos.
- Pantalla OLED SSD1306 de 128 × 64 píxeles con interfaz I2C.
- Arduino IDE con soporte ESP32.

Desde el gestor de bibliotecas de Arduino IDE instalar:

- [Adafruit MAX31865](https://github.com/adafruit/Adafruit_MAX31865)
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)
- [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306)
- Las dependencias solicitadas por el gestor de bibliotecas, como Adafruit BusIO cuando corresponda.

`Wire.h` forma parte del entorno Arduino para la comunicación I2C.

### Conexiones según el sketch del proyecto

| MAX31865 | ESP32 |
| --- | --- |
| CS | GPIO27 |
| SDI / MOSI | GPIO23 |
| SDO / MISO | GPIO19 |
| SCK / CLK | GPIO18 |
| GND | GND |
| Alimentación | Según especificación del módulo; señales compatibles con 3,3 V. |

| OLED SSD1306 | ESP32 |
| --- | --- |
| SDA | GPIO21 |
| SCL | GPIO22 |
| GND | GND |
| Alimentación | Según especificación del módulo; señales compatibles con 3,3 V. |

La dirección I2C configurada es `0x3C`. La comunicación con el MAX31865 se realiza por SPI implementado por software. Identificar los terminales y puentes del módulo MAX31865 según su fabricante y conectarle la PT100 de tres hilos de acuerdo con sus instrucciones; no asumir que todas las placas comerciales tienen la misma distribución de bornes.

### Configuración del programa

Archivo: `PT100_MAX31865_OLED_ESP32.ino`.

```cpp
#define RNOMINAL 100.0
#define RREF     430.0
```

| Parámetro | Valor del proyecto |
| --- | --- |
| Tipo de sensor | PT100, tres hilos (`MAX31865_3WIRE`) |
| Resistencia nominal | 100 Ω a 0 °C |
| Resistencia de referencia configurada | **430 Ω** |
| Puerto serie USB | 115200 baudios |
| Espera entre iteraciones | 1000 ms |

La resistencia de referencia se debe comprobar contra el componente físico del módulo empleado. Si se utiliza un módulo con otro valor, ajustar `RREF` antes de realizar mediciones; no sustituir la calibración por un ajuste arbitrario.

### Puesta en funcionamiento

1. Conectar el MAX31865 y la pantalla OLED al ESP32 de acuerdo con las tablas.
2. Conectar la PT100 y verificar la configuración de tres hilos del convertidor.
3. Abrir `PT100_MAX31865_OLED_ESP32.ino`, seleccionar placa y puerto, compilar y cargar.
4. Abrir el monitor serie a 115200 baudios.
5. Verificar que se muestran la resistencia y la temperatura tanto en el monitor como en la pantalla.
6. Comparar la lectura con un instrumento de referencia y verificar que las fallas del sensor se indiquen como errores.

El firmware calcula la resistencia a partir del código digital del MAX31865:

```text
R = 430 * rtd / 32768    [ohm]
```

La temperatura se obtiene mediante `max31865.temperature(RNOMINAL, RREF)`. Si el convertidor detecta una falla, el programa muestra su código y un aviso de error en la pantalla OLED en lugar de presentar la medición como válida. El diagnóstico incluye condiciones de umbral, circuitos abiertos y sobre/subtensión.

El sketch documentado proporciona visualización local; no implementa Wi-Fi ni una página web. La comunicación remota puede añadirse posteriormente sin modificar el principio de adquisición y validación de los datos.

---

## 8. Cómo adaptar la metodología a otros instrumentos

Este repositorio busca servir como punto de partida, no como un catálogo cerrado de sensores. Para incorporar un instrumento distinto:

1. Identificar la variable física que se necesita medir, el modelo del equipo y su documentación.
2. Reconocer los terminales, las tensiones, la alimentación y el tipo de interfaz (RS-232, RS-422, SPI, I2C u otra).
3. Utilizar la IA generativa como apoyo para interpretar la documentación y proponer una interfaz y un programa de diagnóstico.
4. Verificar las propuestas con manuales y mediciones reales antes de realizar las conexiones.
5. Capturar e interpretar los datos, identificar errores y definir un formato de intercambio que conserve unidades y estado de validez.
6. Separar el programa de adquisición de la aplicación que consume los datos: visualizador, registro CSV, página web, sistema de control no relacionado con seguridad, etc.
7. Comprobar la solución con patrones o instrumentos de referencia y documentar versiones, conexiones, resultados y limitaciones.

La misma estrategia puede aplicarse a instrumentos existentes sin un controlador disponible o a sensores construidos específicamente para un proceso. La IA ayuda a reducir la barrera inicial de conocimiento, pero no sustituye la verificación técnica, la evaluación de riesgos ni el criterio del profesional responsable.

## 9. Alcance, validación y limitaciones

- El S3000 cuenta con una captura operativa de su visualizador, pero no con series suficientes para establecer precisión, estabilidad o pérdidas de comunicación.
- En la balanza están documentadas las funciones de adquisición y recepción; faltan componentes y registros para reproducir y evaluar la cadena completa de trazabilidad.
- En la PT100 se documentan adquisición, diagnóstico y pantalla; no se dispone de ensayos metrológicos de referencia ni conectividad inalámbrica implementada en el sketch descrito.
- No se cuantificaron ahorros en costos, tiempo de desarrollo o formación, ni se realizó una comparación controlada con ROS o ROS 2.
- Estos programas son desarrollos de investigación y enseñanza. No son productos certificados ni sustituyen los sistemas de seguridad o calibración exigidos por una instalación industrial.

## 10. Contribuciones y reproducibilidad

Se invita a la comunidad a documentar adaptaciones a otros instrumentos, errores encontrados, versiones de bibliotecas, esquemas y datos experimentales. Para informar un problema mediante *Issues* o proponer una mejora mediante *Pull Requests*, incluir el modelo de instrumento, la placa, las versiones de software, la configuración, el comportamiento observado y los pasos para reproducirlo.

Antes de subir capturas, configuraciones o código, eliminar contraseñas Wi-Fi, claves, datos privados y cualquier información no autorizada. No publicar manuales de terceros sin comprobar sus condiciones de distribución; es preferible enlazar a la documentación oficial.

## 11. Autores y filiación

- Raimundo Vázquez
- Dominga Aquino
- Sergio Gramajo
- Carlos Torres
- Alberto Robledo Sánchez

Grupo Universitario de Automatización (GUDA)  
Facultad Regional Resistencia – Universidad Tecnológica Nacional  
French 414, Resistencia, Chaco, Argentina.

Autor de correspondencia: Raimundo Vázquez (`ray_vazquez_2005@hotmail.com`).

### Uso de inteligencia artificial generativa

Se utilizó ChatGPT (OpenAI) como asistente para interpretar documentación, proponer interfaces, desarrollar y revisar programas, diagnosticar comunicaciones y preparar documentación. Las conexiones, pruebas y decisiones técnicas fueron responsabilidad de los investigadores.

## 12. Cómo citar este trabajo

Mientras el artículo no cuente con una referencia editorial definitiva, puede identificarse de la siguiente manera:

> Vázquez, R., Aquino, D., Gramajo, S., Torres, C. y Robledo Sánchez, A. (s. f.). *Integración industrial asistida por inteligencia artificial generativa*. Grupo Universitario de Automatización, Universidad Tecnológica Nacional, Facultad Regional Resistencia. Manuscrito en preparación.

Una vez publicado el artículo, incorporar su referencia bibliográfica definitiva, DOI o URL. Se recomienda además identificar la versión del repositorio utilizada para cada reproducción o adaptación.

## 13. Referencias técnicas

- SICK AG. (2015). [Telegram listing standard: S3000/S300, documento 8015792/YY12](https://www.sick.com/media/docs/2/92/892/technical_information_s3000_standard_advanced_professional_remote_s300_standard_advanced_professional_de_en_im0022892.pdf).
- Macenski, S., Foote, T., Gerkey, B., Lalancette, C., & Woodall, W. (2022). [Robot Operating System 2: Design, architecture, and uses in the wild](https://doi.org/10.1126/scirobotics.abm6074). *Science Robotics*, 7(66).
- Mohamed, I. S., Capitanelli, A., Mastrogiovanni, F., Rovetta, S., & Zaccaria, R. (2019). [A 2D laser rangefinder scans dataset of standard EUR pallets](https://doi.org/10.1016/j.dib.2019.103837). *Data in Brief*, 24, 103837.
- Postel, J. (1980). [User Datagram Protocol (RFC 768)](https://doi.org/10.17487/RFC0768).
- [Documentación de Arduino](https://docs.arduino.cc/).
- [Documentación de PySerial](https://pyserial.readthedocs.io/).
- [Documentación de NumPy](https://numpy.org/doc/).
- [Documentación de Matplotlib](https://matplotlib.org/stable/).

## 14. Licencia

La licencia del código y de la documentación deberá ser acordada por los autores y la institución antes de la publicación definitiva. Incorporar el archivo `LICENSE` correspondiente y verificar las licencias de las bibliotecas de terceros. Mientras no se establezca una licencia, no debe interpretarse la disponibilidad pública del repositorio como una autorización general para modificar o redistribuir el material.

---

**GUDA · UTN–Facultad Regional Resistencia**  
*Reutilizar instrumentos, construir interfaces y compartir conocimiento para facilitar la integración industrial.*
