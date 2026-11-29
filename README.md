# Estación de adquisición y control con STM32

Proyecto final de Sistemas Embebidos

## Descripción

El proyecto consiste en una estación de adquisición y control basada en la STM32F411CEU6 Black Pill. Desde el computador se pueden controlar salidas digitales, leer pulsadores, variar la intensidad de dos LED mediante PWM y visualizar señales analógicas. También se puede obtener el espectro de una señal mediante la FFT (transformada rápida de Fourier).

El firmware está escrito en C con STM32CubeIDE y las librerías HAL. La interfaz, llamada **STM32 Control Studio**, está desarrollada en HTML, CSS y JavaScript. La comunicación se realiza por USB CDC mediante comandos de texto. Se eligió una interfaz web para utilizar el sistema desde el navegador sin instalar una aplicación adicional.

## Componentes

- STM32F411CEU6 Black Pill y programador ST-Link.
- Un módulo PCF8574 con dirección I2C configurable mediante A0, A1 y A2.
- Siete LED externos, cada uno con su resistencia limitadora de corriente.
- Cinco pulsadores y un potenciómetro.
- Protoboard, cables de conexión y cable USB de datos.

## Estructura del repositorio

```text
Proyecto_Final_Sistemas_Embebidos/
├── Firmware/
│   └── Estacion_STM32/
│       ├── Core/
│       ├── Drivers/
│       ├── Middlewares/
│       ├── USB_DEVICE/
│       └── Estacion_STM32.ioc
├── INTERFAZ_WEB/
│   └── Estacion_STM32.html
├── Documentacion/
├── Evidencias/
│   └── INDICE_EVIDENCIAS.md
├── README.md
├── requirements.txt
└── .gitignore
```

La carpeta del firmware incluye también los archivos de configuración de CubeIDE y los scripts del enlazador (.ld). En Documentacion se guardan el esquema eléctrico y el diagrama de bloques. En Evidencias están las capturas, fotografías, datos experimentales disponibles y el registro de comunicación.

## Conexiones del montaje

| Pin | Función | Conexión |
|---|---|---|
| PA0 | ADC, canal 0 | Terminal central del potenciómetro |
| PA1 | ADC, canal 1 | Señal de prueba desde PA7 mediante resistencia en serie |
| PA2 | GPIO OUT 1 | LED 4, activo en alto |
| PA3 | GPIO OUT 2 | LED 5, activo en alto |
| PA6 | TIM3_CH1 | LED 6, PWM 1 |
| PA7 | TIM3_CH2 | LED 7, PWM 2 y señal de prueba para PA1 |
| PB6 | I2C1_SCL | SCL del PCF8574 |
| PB7 | I2C1_SDA | SDA del PCF8574 |
| PA11 / PA12 | USB FS DM / DP | USB integrado de la Black Pill |
| PA13 / PA14 | SWDIO / SWCLK | Programador ST-Link |
| PC13 | Keepalive | LED integrado de la placa |
| 3.3 V / GND | Alimentación | Expansor, potenciómetro y tierra común |

En el PCF8574, P0–P2 controlan tres LED en activo bajo (0 = encendido). P3–P7 se utilizan para los cinco pulsadores conectados a GND. Para leer los pulsadores, sus bits deben escribirse previamente en 1. Las líneas SDA y SCL requieren pull-up hacia 3.3 V; CubeMX está configurado sin pull-up interno en PB6 y PB7. Debe comprobarse la presencia y el valor de las resistencias del módulo antes de añadir otras. Los valores físicos de las resistencias del montaje no se han verificado de forma independiente.

## Instalación y ejecución

### 1. Firmware

1. Abrir STM32CubeIDE.
2. Seleccionar `File > Import > General > Existing Projects into Workspace`.
3. Buscar `Firmware/Estacion_STM32`, seleccionar el proyecto y finalizar la importación.
4. Compilar con `Build Project`. Conectar el ST-Link y programar la placa con `Run` o `Debug`.
5. Conectar el USB de datos de la Black Pill al computador. Si se usa alimentación por USB, no conectar a la vez una salida de alimentación del ST-Link. Mantener GND común para la programación.

El archivo `.ioc` contiene la configuración de los periféricos. No es necesario regenerar el código para ejecutar el proyecto. Si se modifica CubeMX, conservar los bloques `USER CODE`.

### 2. Interfaz web

1. Usar Google Chrome o Microsoft Edge de escritorio con soporte Web Serial.
2. Cerrar cualquier programa que esté usando el puerto serie de la STM32 (por ejemplo, Terminal).
3. Abrir `INTERFAZ_WEB/Estacion_STM32.html` en el navegador.
4. Pulsar **Conectar STM32**, seleccionar el puerto de la placa y aceptar el permiso de acceso.
5. Pulsar **Comprobar PING**. La respuesta esperada es `OK PONG`.

Si el navegador no permite acceder a Web Serial desde el archivo local, se puede servir la carpeta en localhost. Con Python instalado, abrir CMD dentro de `INTERFAZ_WEB` y ejecutar:

```bat
py -m http.server 8000 --bind 127.0.0.1
```

Abrir `http://localhost:8000/Estacion_STM32.html` en Chrome o Edge. Este procedimiento es opcional; la interfaz no necesita paquetes de Python, Node.js ni servicios externos. El modo demo simula respuestas y no debe utilizarse para registrar pruebas del hardware real.

## Uso de la estación

| Apartado | Operación |
|---|---|
| Panel general | Consultar los últimos estados recibidos y la gráfica ADC en vivo. |
| Expansor I2C | Escanear, escribir o leer los ocho bits y activar la lectura automática. |
| GPIO | Encender, apagar, alternar y consultar PA2 y PA3 por separado. |
| PWM | Ajustar frecuencia común de 20 a 20000 Hz y duty independiente de 0 a 100 % para cada canal. |
| ADC en vivo | Leer PA0 o PA1, iniciar/detener el envío periódico, visualizar voltaje y exportar CSV. |
| FFT | Capturar 256, 512 o 1024 muestras, aplicar Hann o Hamming, visualizar señal y espectro, exportar CSV y PNG. |
| Terminal | Enviar comandos manuales y exportar el registro de respuestas y errores. |

Para cambiar la dirección I2C, desconectar la alimentación, modificar los jumpers, volver a conectar y escanear. Se probaron 0x20 (A2/A1/A0 = 000) y 0x24 (100). Se trata del mismo expansor físico en dos pruebas sucesivas.

## Protocolo USB CDC

Los comandos se envían en ASCII y terminan en salto de línea (`\n`); el firmware responde con `\r\n`. El puerto serie virtual se abre con 115200 baudios nominales. Los siguientes valores de lectura son ejemplos, no resultados de una nueva prueba.

| Comando | Respuesta esperada o ejemplo | Función |
|---|---|---|
| `PING` | `OK PONG` | Comprobar comunicación |
| `I2C SCAN` | `OK 0x20` o `OK NONE` | Detectar dispositivos |
| `PCF WR 0x20 0xFA` | `OK` | Escribir los ocho bits |
| `PCF RD 0x20` | `OK 0xFA` | Leer niveles de los pines |
| `OUT 1 ON` | `OK` | Encender PA2 |
| `OUT 2 OFF` | `OK` | Apagar PA3 |
| `OUT 1 TOGGLE` | `OK` | Alternar salida |
| `OUT 1 RD` | `OK 1` o `OK 0` | Consultar estado GPIO |
| `PWM 2 FREQ 1000 DUTY 50` | `OK` | Configurar PWM |
| `PWM 2 RD` | `OK FREQ 1000 DUTY 50` | Consultar configuración PWM |
| `ADC RD 0` | `OK 2048 1.650` | Leer valor digital y voltaje |
| `ADC STREAM 0 100` | `OK`, seguido de `ADC 0 2048 1.650` periódicamente | Envío ADC cada 100 ms |
| `ADC STOP` | `OK` | Detener el envío continuo |
| `ADC BLOCK 1 512 10000` | `DATA 512 10000 v1 v2 ...` | Capturar un bloque de 512 valores ADC enteros |
| `HOLA` | `ERR UNKNOWN_CMD` | Comando no reconocido |

El intervalo de envío continuo puede configurarse entre 10 y 10000 ms. No modifica la frecuencia interna de conversión. Otros errores implementados incluyen `ERR CHANNEL`, `ERR ACTION`, `ERR DUTY`, `ERR FREQ`, `ERR N`, `ERR FS`, `ERR I2C_READ` y `ERR I2C_WRITE`.

## Organización del firmware

| Módulo | Responsabilidad |
|---|---|
| `main.c` | Inicialización de periféricos, keepalive y bucle principal. |
| `usb_cmd.c/.h` | Recepción por callback, cola de comandos, interpretación y envío de respuestas; control GPIO. |
| `pcf8574.c/.h` | Escaneo, escritura y lectura por I2C. |
| `pwm_control.c/.h` | Configuración de frecuencia y duty de los canales TIM3. |
| `adc_control.c/.h` | Adquisición ADC con DMA y captura de bloques para FFT. |
| `USB_DEVICE` | Implementación USB CDC generada con CubeMX. |

## Adquisición y análisis de señales

El ADC tiene resolución de 12 bits (0 a 4095). Para convertir una lectura a voltaje se utiliza la referencia nominal de 3.3 V: `V = ADC × 3.3 / 4095`. TIM2 dispara las conversiones a 10 kHz nominales; se adquieren dos canales mediante DMA. El tiempo de la gráfica en vivo corresponde a la recepción de los datos en el navegador.

Para probar la FFT se conecta PWM 2 (PA7) a PA1. La interfaz elimina el valor medio de las muestras, aplica una ventana Hann o Hamming y calcula el espectro unilateral de magnitud en voltios pico. Se muestran la frecuencia dominante y su magnitud. Con 10 kHz nominales, el límite de Nyquist es 5 kHz y la separación entre bins es `Δf = Fs/N`. La captura por bloques detiene el stream para evitar mezclar las tramas USB. El panel general conserva el último resultado FFT.

## Resultados experimentales

Las pruebas confirmaron la comunicación USB, el escaneo y cambio de dirección I2C, el funcionamiento de LED y pulsadores, las salidas GPIO, el ajuste independiente del duty PWM y la adquisición del potenciómetro. La respuesta `OK PONG` después de varios comandos inválidos mostró que el sistema seguía atendiendo solicitudes.

En la prueba PWM se configuraron 1000 Hz, 31 % para PA6 y 78 % para PA7. La fotografía muestra una diferencia de intensidad luminosa; la confirmación de frecuencia y duty procede del firmware, no de una medición con osciloscopio.

### FFT con distintas frecuencias (N = 512, ventana Hann)

| PWM nominal (Hz) | Pico detectado (Hz) | Diferencia respecto al nominal |
|---:|---:|---:|
| 250 | 253.91 | 1.56 % |
| 500 | 507.81 | 1.56 % |
| 1000 | 996.09 | 0.39 % |
| 1500 | 1503.91 | 0.26 % |
| 2000 | 1992.19 | 0.39 % |

En una primera prueba a 2000 Hz, el pico mayor apareció cerca de 4000 Hz. Se repitió la captura ajustando el PWM y se obtuvo 1992.19 Hz. El duty no se verificó instrumentalmente en todas las capturas.

### FFT con distintos tamaños de bloque (PWM nominal = 1000 Hz)

| N | Muestras válidas | Pico (Hz) | Resolución (Hz) | Magnitud (V pico) |
|---:|---:|---:|---:|---:|
| 256 | 256/256 | 1015.63 | 39.06 | 1.887 |
| 512 | 512/512 | 996.09 | 19.53 | 2.039 |
| 1024 | 1024/1024 | 996.09 | 9.77 | 1.885 |

Al aumentar N se reduce la separación entre bins. El pico no coincide necesariamente con la frecuencia nominal porque la FFT se evalúa en frecuencias discretas.

El CSV del potenciómetro contiene 277 lecturas recibidas durante 27.60 s con intervalo de envío configurado en 100 ms. Se conserva además un bloque real de 512 muestras FFT recuperado del registro USB, con tiempo y voltaje calculados a partir de las referencias nominales. Las demás pruebas FFT están documentadas mediante capturas.

Consultar el [índice de evidencias](Evidencias/INDICE_EVIDENCIAS.md) para localizar cada prueba.

## Limitaciones del prototipo

- Se utilizó un solo PCF8574, probado con dos direcciones sucesivas. Esto no demuestra el funcionamiento de dos módulos físicos simultáneos; la aceptación de esta alternativa debe confirmarse con el docente.
- Se observaron errores intermitentes de lectura I2C. La versión web 1.2 incorpora reintentos y verificación de escritura, pero la causa del fallo no quedó resuelta. Ante un error persistente, revisar conexiones y volver a escanear.
- La frecuencia de muestreo interna es fija y nominal de 10 kHz. El ajuste del intervalo USB no modifica dicha frecuencia. Falta verificarla con una referencia independiente; PWM y ADC comparten el reloj del microcontrolador.
- Los canales PWM comparten TIM3 y, por tanto, la frecuencia, aunque sus ciclos de trabajo son independientes.
- No se han conservado todos los CSV de las pruebas FFT. Tampoco se ha comprobado todavía la compilación de la copia del proyecto desde un equipo o workspace diferente.

## Referencias técnicas

- STMicroelectronics. STM32F411 y documentación de STM32CubeF4: https://www.st.com/en/microcontrollers-microprocessors/stm32f411.html
- Texas Instruments. PCF8574, ficha técnica: https://www.ti.com/product/PCF8574
- MDN Web Docs. Web Serial API: https://developer.mozilla.org/en-US/docs/Web/API/Web_Serial_API

Se utilizan las librerías HAL y USB CDC suministradas con STM32Cube. Se deben conservar sus avisos de licencia originales. Estas referencias sirven para consultar la documentación de los componentes y la interfaz de comunicación.
