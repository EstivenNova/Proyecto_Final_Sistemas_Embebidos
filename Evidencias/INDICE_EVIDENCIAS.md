# Evidencias experimentales — Estación STM32F411

Colección de 39 imágenes originales, copiadas sin modificaciones, un CSV original del ADC, un CSV reconstruido de muestras reales del registro USB y el registro USB original. Incluye capturas de diferentes etapas del desarrollo (terminal, Python y web V1.1/V1.2). No todas corresponden a la versión final.

## Índice de archivos

| Archivo | Qué demuestra |
|---|---|
| `01_Comunicacion_USB/01_PING_y_comando_desconocido.png` | Terminal original: ERR UNKNOWN_CMD y OK PONG. |
| `01_Comunicacion_USB/02_Panel_general_conectado.png` | Interfaz web V1.1: USB conectado, PING correcto y PCF8574 detectado. |
| `01_Comunicacion_USB/03_Terminal_web_PING.png` | Registro TX PING / RX OK PONG. |
| `01_Comunicacion_USB/04_Validacion_comandos_invalidos.png` | Rechazo de parámetros inválidos y respuesta posterior OK PONG. |
| `02_I2C/01_Escaneo_0x24.png` | Escaneo en terminal original: OK 0x24. |
| `02_I2C/02_Escaneo_0x20.png` | Escaneo en terminal original: OK 0x20. |
| `02_I2C/03_Lectura_cinco_pulsadores.png` | Lecturas F7, EF, DF, BF, 7F y FF, compatibles con pulsadores P3–P7. |
| `02_I2C/04_Lectura_tres_LED_activos.png` | Lectura F8; el usuario confirmó los tres LED encendidos. |
| `02_I2C/05_Panel_direccion_0x24.png` | Panel del módulo único, dirección 0x24 y jumpers inferidos 100. |
| `02_I2C/06_Cambio_direccion_historial_0x20_0x24.png` | Historial de las dos direcciones sucesivas, no dispositivos simultáneos. |
| `02_I2C/07_Error_lectura_V1_1.png` | Escrituras OK con lectura discrepante y ERR I2C_READ. |
| `02_I2C/08_Error_intermitente_reintentos_V1_2.png` | Error de lectura y discrepancias F8/FF durante tres intentos. Limitación no resuelta. |
| `03_GPIO_PWM/01_PWM_PA7_niveles_0_y_100_por_ADC.png` | Lecturas en PA1 de 0 y 4029 (3.247 V) para PWM 2 al 0 y 100 %. Evidencia indirecta del PWM; no demuestra ambos canales ni GPIO. |
| `03_GPIO_PWM/02_GPIO_Interfaz.png` | Web V1.1: USB conectado, PA2/LED 4 y PA3/LED 5 indican ENCENDIDO. |
| `03_GPIO_PWM/03_GPIO_Montaje.jpeg` | Fotografía asociada a la prueba GPIO: dos LED externos visiblemente encendidos; la foto por sí sola no identifica inequívocamente los pines. |
| `03_GPIO_PWM/04_PWM_Interfaz.png` | Web V1.1: frecuencia confirmada de 1000 Hz compartida; PA6/TIM3_CH1 al 31 % y PA7/TIM3_CH2 al 78 %, ambos confirmados por el firmware. No es medición independiente de frecuencia. |
| `03_GPIO_PWM/05_PWM_Montaje.jpeg` | Fotografía asociada a la prueba PWM: LED externos con distinta luminosidad aparente; no mide cuantitativamente el duty ni permite identificar los pines con certeza. |
| `04_ADC/01_Lecturas_individuales_potenciometro.png` | Valores digitales y voltajes leídos con ADC RD 0. |
| `04_ADC/02_Grafica_tiempo_real_HTML.png` | Adquisición en canal 0, intervalo USB 1000 ms y gráfica de voltaje. |
| `05_FFT/01_Bloques_ADC_y_rechazo_N_invalido.png` | Cabeceras DATA 512 y DATA 256; ERR N para bloque inválido de 300 muestras. |
| `05_FFT/02_Validacion_numerica_Python_1000Hz_N512.png` | 512 muestras válidas; pico 996.09 Hz; magnitud 2.038 V; Fs nominal 10 kHz. |
| `05_FFT/03_Grafica_Python_1000Hz_N512.png` | Señal temporal y espectro unilateral con ventana Hann. |
| `05_FFT/04_HTML_1000Hz_N512.png` | FFT web real: 996.09 Hz, 2.038 V, 512/512. |
| `05_FFT/05_Exportacion_PNG_FFT_real.png` | Gráfica exportada de captura real N=512. |
| `05_FFT/06_HTML_250Hz_N512.png` | PWM nominal 250 Hz; 253.91 Hz, 0.769 V; 512 muestras. El duty no fue verificado independientemente en todas las capturas. |
| `05_FFT/07_HTML_500Hz_N512.png` | PWM nominal 500 Hz; 507.81 Hz, 0.847 V; 512 muestras. El duty no fue verificado independientemente en todas las capturas. |
| `05_FFT/08_HTML_1000Hz_N512.png` | PWM nominal 1000 Hz; 996.09 Hz, 1.200 V; 512 muestras. El duty no fue verificado independientemente en todas las capturas. |
| `05_FFT/09_HTML_1500Hz_N512.png` | PWM nominal 1500 Hz; 1503.91 Hz, 0.913 V; 512 muestras. El duty no fue verificado independientemente en todas las capturas. |
| `05_FFT/10_HTML_2000Hz_N512_repeticion.png` | PWM nominal 2000 Hz; 1992.19 Hz, 1.886 V; repetición corregida; 512 muestras. El duty no fue verificado independientemente en todas las capturas. |
| `05_FFT/11_HTML_2000Hz_pico_armonico_inicial.png` | Prueba inicial: máximo en 4003.91 Hz, también componente cercana a 2000 Hz. No usar como medición correcta de la fundamental. |
| `05_FFT/12_HTML_1000Hz_N256.png` | Comparación de tamaños a 1 kHz: 1015.63 Hz; 39.06 Hz de resolución; 256/256 muestras válidas. |
| `05_FFT/13_HTML_1000Hz_N512.png` | Comparación de tamaños a 1 kHz: 996.09 Hz; 19.53 Hz de resolución; 512/512 muestras válidas. |
| `05_FFT/14_HTML_1000Hz_N1024.png` | Comparación de tamaños a 1 kHz: 996.09 Hz; 9.77 Hz de resolución; 1024/1024 muestras válidas. |
| `06_Montaje_Fisico/01_Montaje_fisico_completo.jpeg` | Fotografía del prototipo en protoboard: Black Pill, expansor, LED, pulsadores, potenciómetro y cable USB. No permite verificar todas las conexiones ni valores de resistencias. |
| `07_Configuracion_Firmware/01_Arbol_proyecto_CubeIDE.png` | Estructura modular del proyecto original, archivos C/H. |
| `07_Configuracion_Firmware/02_Carpeta_firmware_entrega.png` | Estructura de la copia del firmware sin Debug; compilación independiente no verificada. |
| `07_Configuracion_Firmware/03_Configuracion_I2C_PB6_PB7.png` | CubeMX: I2C1 en PB6/PB7 sin pull-up interno; evidencia de configuración, no prueba eléctrica. |
| `04_ADC/ADC_PA0_Potenciometro_100ms.csv` | CSV original exportado por la interfaz: 277 muestras de canal 0; renombrado sin modificar los bytes. |
| `05_FFT/FFT_1000Hz_N512_extraido_registro.csv` | 512 valores ADC reales extraídos de la línea 213 del registro USB, tras ADC BLOCK 1 512 10000. PWM 2 configurado a 1000 Hz, 50 %. Tiempo calculado con Fs nominal y voltaje calculado con 3.3 V nominales; no es el CSV original exportado de la interfaz. |
| `08_Funcionamiento_integrado/01_Panel_general_todo_funcionando.png` | Dirección 0x20; ADC en vivo 1.912 V; PWM 1000 Hz; última FFT registrada 996.09 Hz, no FFT continua simultánea. P0 y P2 encendidos, P1 apagado. |
| `08_Funcionamiento_integrado/02_Montaje_fisico_todo_funcionando.jpeg` | Fotografía del montaje durante la prueba integrada; varios LED encendidos. |
| `09_Registro_USB/registro_stm32.txt` | Registro original de comandos, confirmaciones GPIO y PWM, escaneo I2C, lecturas ADC y un bloque completo de 512 muestras. |

## Pendientes y limitaciones

- Opcional: fotografía de detalle del expansor y sus conexiones.
- No se recibieron los CSV originales de FFT. Se recuperó un bloque completo de 1 kHz / 512 muestras desde el registro USB; quedan pendientes los seis CSV de otras frecuencias o tamaños (250, 500, 1500 y 2000 Hz con N=512; 1000 Hz con N=256 y 1024). No se inventaron muestras de las gráficas.
- La captura integrada muestra la última FFT almacenada, no una ejecución FFT simultánea al stream ADC.
- El PCF8574 presenta fallos intermitentes de lectura; la versión 1.2 incorpora diagnóstico y reintentos, sin confirmar que la causa esté resuelta.
- Las direcciones 0x20 y 0x24 corresponden a un solo expansor en pruebas sucesivas.
- Fs de 10 kHz es nominal; las pruebas PWM y ADC comparten reloj y no constituyen verificación independiente.
- Revisar las capturas antes de publicar: la consola de Python y la captura GPIO muestran la ruta local del usuario.
- No se incluyen capturas simuladas, conversaciones privadas ni gráficas duplicadas de la misma prueba cuando no aportan información adicional.
