/* usb_cmd.c - Protocolo ASCII USB CDC, Estacion STM32.
 * PING, I2C SCAN, PCF WR/RD, OUT, PWM, ADC RD/STREAM/STOP/BLOCK.
 * DATA N fs v1 ... vN: valores ADC brutos (0..4095). */
#include "usb_cmd.h"
#include "main.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include "pcf8574.h"
#include "pwm_control.h"
#include "adc_control.h"
#include <string.h>
#include <stdio.h>

extern USBD_HandleTypeDef hUsbDeviceFS;

#define CMD_MAX_LENGTH 64U
#define CMD_QUEUE_SIZE 4U
#define USB_TX_LENGTH  (32U + 5U * ADC_BLOCK_MAX)
#define ADC_STREAM_MIN_MS 10U
#define ADC_STREAM_MAX_MS 10000U
#define BLOCK_TIMEOUT_MS 500U
#define OUT1_PORT GPIOA
#define OUT1_PIN GPIO_PIN_2
#define OUT2_PORT GPIOA
#define OUT2_PIN GPIO_PIN_3

typedef struct { char text[CMD_MAX_LENGTH]; uint8_t invalid; } USB_Command_t;
static USB_Command_t queue[CMD_QUEUE_SIZE];
static volatile uint8_t rx_head, rx_tail, rx_overflow;
static char rx_buffer[CMD_MAX_LENGTH];
static uint16_t rx_index;
static uint8_t rx_invalid;
static const char *tx_pending;
static uint8_t scan_active;
static char response[80];
static uint8_t tx_buffer[2][USB_TX_LENGTH];
static uint8_t tx_slot;
static const char hex_digits[] = "0123456789ABCDEF";

static uint8_t adc_stream_active, adc_stream_channel;
static uint32_t adc_stream_interval = 100U, adc_stream_tick;
static uint8_t block_active;
static uint16_t block_n;
static uint32_t block_tick;
static char block_response[USB_TX_LENGTH];

/* Doble buffer: nunca se modifica el buffer de una TX aceptada
   hasta que la siguiente transmision sea aceptada por USB. */
static uint8_t USB_CMD_Send(const char *message)
{
    size_t length = strlen(message);
    if (length >= USB_TX_LENGTH) return USBD_FAIL;
    memcpy(tx_buffer[tx_slot], message, length);
    uint8_t result = USBD_BUSY;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED)
        result = CDC_Transmit_FS(tx_buffer[tx_slot], (uint16_t)length);
    __set_PRIMASK(primask);
    if (result == USBD_OK) tx_slot ^= 1U;
    return result;
}

static int USB_CMD_HexDigit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
static uint8_t USB_CMD_ParseHex(const char *text, uint8_t *value)
{
    if (text[0] != '0' || (text[1] != 'x' && text[1] != 'X')) return 0U;
    int high = USB_CMD_HexDigit(text[2]), low = USB_CMD_HexDigit(text[3]);
    if (high < 0 || low < 0) return 0U;
    *value = (uint8_t)((high << 4) | low);
    return 1U;
}
static uint8_t USB_CMD_ParseDecimal(const char **text, uint32_t *value)
{
    const char *p = *text;
    uint32_t result = 0U;
    if (*p < '0' || *p > '9') return 0U;
    while (*p >= '0' && *p <= '9') {
        uint32_t digit = (uint32_t)(*p - '0');
        if (result > (UINT32_MAX - digit) / 10U) return 0U;
        result = result * 10U + digit;
        p++;
    }
    *value = result;
    *text = p;
    return 1U;
}

static const char *USB_CMD_DigitalOutput(const char *args)
{
    GPIO_TypeDef *port;
    uint16_t pin;
    if (strlen(args) < 3U || args[1] != ' ') return "ERR FORMAT\r\n";
    if (args[0] == '1') { port = OUT1_PORT; pin = OUT1_PIN; }
    else if (args[0] == '2') { port = OUT2_PORT; pin = OUT2_PIN; }
    else return "ERR CHANNEL\r\n";
    const char *action = args + 2;
    if (strcmp(action, "ON") == 0) HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    else if (strcmp(action, "OFF") == 0) HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
    else if (strcmp(action, "TOGGLE") == 0) HAL_GPIO_TogglePin(port, pin);
    else if (strcmp(action, "RD") == 0)
        return (port->ODR & pin) ? "OK 1\r\n" : "OK 0\r\n";
    else return "ERR ACTION\r\n";
    return "OK\r\n";
}

static const char *USB_CMD_PWM(const char *args)
{
    uint32_t frequency, duty;
    if (strlen(args) < 3U || args[1] != ' ') return "ERR FORMAT\r\n";
    if (args[0] != '1' && args[0] != '2') return "ERR CHANNEL\r\n";
    uint8_t channel = (uint8_t)(args[0] - '0');
    const char *p = args + 2;
    if (strcmp(p, "RD") == 0) {
        snprintf(response, sizeof(response), "OK FREQ %lu DUTY %u\r\n",
                 (unsigned long)PWM_Control_GetFrequency(),
                 (unsigned int)PWM_Control_GetDuty(channel));
        return response;
    }
    if (strncmp(p, "FREQ ", 5) != 0) return "ERR FORMAT\r\n";
    p += 5;
    if (!USB_CMD_ParseDecimal(&p, &frequency)) return "ERR FORMAT\r\n";
    if (strncmp(p, " DUTY ", 6) != 0) return "ERR FORMAT\r\n";
    p += 6;
    if (!USB_CMD_ParseDecimal(&p, &duty) || *p != '\0') return "ERR FORMAT\r\n";
    if (frequency < PWM_MIN_FREQ || frequency > PWM_MAX_FREQ) return "ERR FREQ\r\n";
    if (duty > 100U) return "ERR DUTY\r\n";
    if (PWM_Control_Set(channel, frequency, (uint8_t)duty) != HAL_OK)
        return "ERR PWM\r\n";
    return "OK\r\n";
}

static const char *USB_CMD_ADC_Read(uint8_t channel, uint8_t streaming)
{
    uint16_t value;
    if (ADC_Control_Start() != HAL_OK) return "ERR ADC\r\n";
    if (!ADC_Control_Read(channel, &value)) return "ERR ADC_NOT_READY\r\n";
    uint32_t mv = ADC_Control_ToMillivolts(value);
    if (streaming)
        snprintf(response, sizeof(response), "ADC %u %u %lu.%03lu\r\n",
                 (unsigned int)channel, (unsigned int)value,
                 (unsigned long)(mv / 1000U), (unsigned long)(mv % 1000U));
    else
        snprintf(response, sizeof(response), "OK %u %lu.%03lu\r\n",
                 (unsigned int)value, (unsigned long)(mv / 1000U),
                 (unsigned long)(mv % 1000U));
    return response;
}

/* Construir una sola linea DATA con N muestras enteras. */
static const char *USB_CMD_FormatBlock(void)
{
    const uint16_t *samples = ADC_Control_BlockData();
    if (samples == NULL) return "ERR ADC_BLOCK\r\n";
    int written = snprintf(block_response, sizeof(block_response),
                           "DATA %u %lu", (unsigned int)block_n,
                           (unsigned long)ADC_SAMPLE_RATE);
    if (written < 0 || (size_t)written >= sizeof(block_response))
        return "ERR BLOCK_FORMAT\r\n";
    size_t len = (size_t)written;
    for (uint16_t i = 0; i < block_n; i++) {
        if (samples[i] > ADC_MAX_VALUE) return "ERR ADC_RANGE\r\n";
        /* Conversion manual para no ejecutar snprintf N veces. */
        char digits[5];
        uint8_t count = 0U;
        uint16_t value = samples[i];
        do {
            digits[count++] = (char)('0' + value % 10U);
            value /= 10U;
        } while (value != 0U);
        if (len + 1U + count + 3U > sizeof(block_response))
            return "ERR BLOCK_FORMAT\r\n";
        block_response[len++] = ' ';
        while (count) block_response[len++] = digits[--count];
    }
    block_response[len++] = '\r';
    block_response[len++] = '\n';
    block_response[len] = '\0';
    return block_response;
}

static const char *USB_CMD_ADC(const char *args)
{
    uint32_t channel, interval, n, fs;
    if (strcmp(args, "STOP") == 0) {
        adc_stream_active = 0U;
        return "OK\r\n";
    }
    if (strncmp(args, "RD ", 3) == 0) {
        const char *p = args + 3;
        if (!USB_CMD_ParseDecimal(&p, &channel) || *p != '\0') return "ERR FORMAT\r\n";
        if (channel >= ADC_CHANNEL_COUNT) return "ERR CHANNEL\r\n";
        return USB_CMD_ADC_Read((uint8_t)channel, 0U);
    }
    if (strncmp(args, "STREAM ", 7) == 0) {
        const char *p = args + 7;
        if (!USB_CMD_ParseDecimal(&p, &channel) || *p != ' ') return "ERR FORMAT\r\n";
        p++;
        if (!USB_CMD_ParseDecimal(&p, &interval) || *p != '\0') return "ERR FORMAT\r\n";
        if (channel >= ADC_CHANNEL_COUNT) return "ERR CHANNEL\r\n";
        if (interval < ADC_STREAM_MIN_MS || interval > ADC_STREAM_MAX_MS)
            return "ERR INTERVAL\r\n";
        if (ADC_Control_Start() != HAL_OK) return "ERR ADC\r\n";
        adc_stream_channel = (uint8_t)channel;
        adc_stream_interval = interval;
        adc_stream_tick = HAL_GetTick();
        adc_stream_active = 1U;
        return "OK\r\n";
    }
    if (strncmp(args, "BLOCK ", 6) == 0) {
        const char *p = args + 6;
        if (!USB_CMD_ParseDecimal(&p, &channel) || *p != ' ') return "ERR FORMAT\r\n";
        p++;
        if (!USB_CMD_ParseDecimal(&p, &n) || *p != ' ') return "ERR FORMAT\r\n";
        p++;
        if (!USB_CMD_ParseDecimal(&p, &fs) || *p != '\0') return "ERR FORMAT\r\n";
        if (channel >= ADC_CHANNEL_COUNT) return "ERR CHANNEL\r\n";
        if (n != 256U && n != 512U && n != 1024U) return "ERR N\r\n";
        if (fs != ADC_SAMPLE_RATE) return "ERR FS\r\n";
        if (ADC_Control_BlockStart((uint8_t)channel, (uint16_t)n) != HAL_OK)
            return "ERR ADC_BLOCK\r\n";
        /* Evitar mezclar lineas STREAM con el bloque solicitado. */
        adc_stream_active = 0U;
        block_n = (uint16_t)n;
        block_tick = HAL_GetTick();
        block_active = 1U;
        return NULL; /* DATA se enviara cuando DMA termine. */
    }
    return "ERR ACTION\r\n";
}

static void USB_CMD_ADC_StreamTask(void)
{
    if (!adc_stream_active) return;
    uint32_t now = HAL_GetTick();
    if ((uint32_t)(now - adc_stream_tick) < adc_stream_interval) return;
    adc_stream_tick = now;
    const char *message = USB_CMD_ADC_Read(adc_stream_channel, 1U);
    if (strncmp(message, "ERR ", 4) == 0) {
        adc_stream_active = 0U;
        tx_pending = message;
        return;
    }
    /* Omitir muestra si USB ocupado, sin bloquear. */
    USB_CMD_Send(message);
}

void USB_CMD_Receive(const uint8_t *data, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        uint8_t c = data[i];
        if (c == '\r') continue;
        if (c == '\n') {
            if (rx_index > 0U || rx_invalid) {
                uint8_t next = (rx_head + 1U) % CMD_QUEUE_SIZE;
                if (next != rx_tail) {
                    rx_buffer[rx_index] = '\0';
                    memcpy(queue[rx_head].text, rx_buffer, rx_index + 1U);
                    queue[rx_head].invalid = rx_invalid;
                    __DMB();
                    rx_head = next;
                } else rx_overflow = 1U;
            }
            rx_index = 0U;
            rx_invalid = 0U;
        } else if (!rx_invalid) {
            if (rx_index < CMD_MAX_LENGTH - 1U && c >= 32U && c <= 126U)
                rx_buffer[rx_index++] = (char)c;
            else rx_invalid = 1U;
        }
    }
}

static const char *USB_CMD_Process(const char *cmd)
{
    uint8_t address, value;
    if (strcmp(cmd, "PING") == 0) return "OK PONG\r\n";
    if (strcmp(cmd, "I2C SCAN") == 0) {
        PCF8574_ScanStart();
        scan_active = 1U;
        return NULL;
    }
    if (strncmp(cmd, "PCF WR ", 7) == 0) {
        const char *args = cmd + 7;
        if (strlen(args) != 9U || args[4] != ' ') return "ERR FORMAT\r\n";
        if (!USB_CMD_ParseHex(args, &address) || !USB_CMD_ParseHex(args + 5, &value))
            return "ERR HEX\r\n";
        if (!PCF8574_ValidAddress(address)) return "ERR ADDRESS\r\n";
        if (PCF8574_Write(address, value) != HAL_OK) return "ERR I2C_WRITE\r\n";
        return "OK\r\n";
    }
    if (strncmp(cmd, "PCF RD ", 7) == 0) {
        const char *args = cmd + 7;
        if (strlen(args) != 4U) return "ERR FORMAT\r\n";
        if (!USB_CMD_ParseHex(args, &address)) return "ERR HEX\r\n";
        if (!PCF8574_ValidAddress(address)) return "ERR ADDRESS\r\n";
        if (PCF8574_Read(address, &value) != HAL_OK) return "ERR I2C_READ\r\n";
        strcpy(response, "OK 0x00\r\n");
        response[5] = hex_digits[value >> 4];
        response[6] = hex_digits[value & 15U];
        return response;
    }
    if (strncmp(cmd, "OUT ", 4) == 0) return USB_CMD_DigitalOutput(cmd + 4);
    if (strncmp(cmd, "PWM ", 4) == 0) return USB_CMD_PWM(cmd + 4);
    if (strncmp(cmd, "ADC ", 4) == 0) return USB_CMD_ADC(cmd + 4);
    return "ERR UNKNOWN_CMD\r\n";
}

void USB_CMD_Task(void)
{
    ADC_Control_Start();

    /* No conservar respuestas pendientes tras perder la conexion USB. */
    if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED) {
        adc_stream_active = 0U;
        if (block_active) ADC_Control_BlockCancel();
        block_active = 0U;
        scan_active = 0U;
        tx_pending = NULL;
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        rx_tail = rx_head;
        rx_index = 0U;
        rx_invalid = 0U;
        rx_overflow = 0U;
        __set_PRIMASK(primask);
        return;
    }

    /* Captura asincrona: no esperar al DMA en un bucle bloqueante. */
    if (block_active) {
        int status = ADC_Control_BlockStatus();
        if (status == 1) tx_pending = USB_CMD_FormatBlock();
        else if (status < 0) tx_pending = "ERR ADC_BLOCK\r\n";
        else if ((uint32_t)(HAL_GetTick() - block_tick) >= BLOCK_TIMEOUT_MS)
            tx_pending = "ERR BLOCK_TIMEOUT\r\n";
        else return;
        ADC_Control_BlockCancel();
        block_active = 0U;
    }
    if (scan_active) {
        tx_pending = PCF8574_ScanStep();
        if (tx_pending == NULL) return;
        scan_active = 0U;
    }
    if (tx_pending == NULL) {
        if (rx_tail != rx_head) {
            __DMB();
            if (queue[rx_tail].invalid) tx_pending = "ERR INVALID_LINE\r\n";
            else tx_pending = USB_CMD_Process(queue[rx_tail].text);
            __DMB();
            rx_tail = (rx_tail + 1U) % CMD_QUEUE_SIZE;
        } else {
            uint32_t primask = __get_PRIMASK();
            __disable_irq();
            if (rx_overflow) {
                rx_overflow = 0U;
                tx_pending = "ERR RX_OVERFLOW\r\n";
            }
            __set_PRIMASK(primask);
        }
    }
    if (tx_pending != NULL) {
        if (USB_CMD_Send(tx_pending) == USBD_OK) tx_pending = NULL;
        return;
    }
    if (!scan_active && !block_active && rx_tail == rx_head)
        USB_CMD_ADC_StreamTask();
}
