
/*
 * pcf8574.c
 *
 * Modulo de comunicacion I2C
 * Proyecto: Estacion STM32
 *
 * PB6 = I2C1_SCL
 * PB7 = I2C1_SDA
 */

#include "pcf8574.h"
#include <string.h>

/* Referencia externa al I2C1 */
extern I2C_HandleTypeDef hi2c1;

/* Definiciones */
#define I2C_FIRST_ADDRESS  0x08U
#define I2C_LAST_ADDRESS   0x77U
#define SCAN_BUFFER_SIZE   568U
#define I2C_TIMEOUT        10U
#define I2C_TRIALS         1U

/* Pines del bus I2C */
#define I2C_SCL_PORT       GPIOB
#define I2C_SCL_PIN        GPIO_PIN_6

#define I2C_SDA_PORT       GPIOB
#define I2C_SDA_PIN        GPIO_PIN_7

/* Variables del escaneo */
static uint8_t scan_address;
static uint8_t scan_count;
static uint8_t scan_slot = 1U;
static uint16_t scan_length;
static uint8_t scan_first_step;

/* Doble buffer de respuestas */
static char scan_response[2][SCAN_BUFFER_SIZE];

static const char hex_digits[] =
    "0123456789ABCDEF";


/* =========================================================
 * VALIDAR DIRECCION DEL EXPANSOR
 * ========================================================= */

uint8_t PCF8574_ValidAddress(uint8_t address)
{
    /* PCF8574 */
    if ((address >= 0x20U) &&
        (address <= 0x27U))
    {
        return 1U;
    }

    /* PCF8574A */
    if ((address >= 0x38U) &&
        (address <= 0x3FU))
    {
        return 1U;
    }

    return 0U;
}


/* =========================================================
 * ESCRITURA DEL EXPANSOR
 * ========================================================= */

HAL_StatusTypeDef PCF8574_Write(
    uint8_t address,
    uint8_t value)
{
    if (!PCF8574_ValidAddress(address))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Master_Transmit(
        &hi2c1,
        (uint16_t)(address << 1),
        &value,
        1U,
        I2C_TIMEOUT);
}


/* =========================================================
 * LECTURA DEL EXPANSOR
 * ========================================================= */

HAL_StatusTypeDef PCF8574_Read(
    uint8_t address,
    uint8_t *value)
{
    if ((!PCF8574_ValidAddress(address)) ||
        (value == NULL))
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Master_Receive(
        &hi2c1,
        (uint16_t)(address << 1),
        value,
        1U,
        I2C_TIMEOUT);
}


/* =========================================================
 * INICIAR ESCANEO I2C
 * ========================================================= */

void PCF8574_ScanStart(void)
{
    scan_slot ^= 1U;

    scan_address = I2C_FIRST_ADDRESS;
    scan_count = 0;
    scan_length = 2;
    scan_first_step = 1U;

    strcpy(scan_response[scan_slot], "OK");
}


/* =========================================================
 * ESCANEO Y DIAGNOSTICO DEL BUS I2C
 * ========================================================= */

const char *PCF8574_ScanStep(void)
{
    char *response = scan_response[scan_slot];

    /* Verificar estado inicial del bus */
    if (scan_first_step)
    {
        scan_first_step = 0;

        GPIO_PinState scl =
            HAL_GPIO_ReadPin(
                I2C_SCL_PORT,
                I2C_SCL_PIN);

        GPIO_PinState sda =
            HAL_GPIO_ReadPin(
                I2C_SDA_PORT,
                I2C_SDA_PIN);

        if ((scl == GPIO_PIN_RESET) &&
            (sda == GPIO_PIN_RESET))
        {
            return "ERR SCL_SDA_LOW\r\n";
        }

        if (scl == GPIO_PIN_RESET)
        {
            return "ERR SCL_LOW\r\n";
        }

        if (sda == GPIO_PIN_RESET)
        {
            return "ERR SDA_LOW\r\n";
        }

        if (__HAL_I2C_GET_FLAG(
                &hi2c1, I2C_FLAG_BUSY) == SET)
        {
            return "ERR I2C_BUSY\r\n";
        }
    }

    /* Verificar direccion actual */
    HAL_StatusTypeDef status =
        HAL_I2C_IsDeviceReady(
            &hi2c1,
            (uint16_t)(scan_address << 1),
            I2C_TRIALS,
            I2C_TIMEOUT);

    /* Diagnosticar errores */
    if (status == HAL_BUSY)
    {
        return "ERR I2C_BUSY\r\n";
    }

    if (status == HAL_TIMEOUT)
    {
        return "ERR I2C_TIMEOUT\r\n";
    }

    if (status == HAL_ERROR)
    {
        uint32_t error =
            HAL_I2C_GetError(&hi2c1);

        if (error & HAL_I2C_ERROR_BERR)
        {
            return "ERR I2C_BUS_ERROR\r\n";
        }

        if (error & HAL_I2C_ERROR_ARLO)
        {
            return "ERR I2C_ARBITRATION\r\n";
        }

        if (error & HAL_I2C_ERROR_TIMEOUT)
        {
            return "ERR I2C_TIMEOUT\r\n";
        }

        if ((error != HAL_I2C_ERROR_NONE) &&
            (error != HAL_I2C_ERROR_AF))
        {
            return "ERR I2C_OTHER\r\n";
        }
    }

    /* Dispositivo encontrado */
    if (status == HAL_OK)
    {
        response[scan_length++] = ' ';
        response[scan_length++] = '0';
        response[scan_length++] = 'x';

        response[scan_length++] =
            hex_digits[scan_address >> 4];

        response[scan_length++] =
            hex_digits[scan_address & 0x0F];

        scan_count++;
    }

    scan_address++;

    /* Finalizar escaneo */
    if (scan_address > I2C_LAST_ADDRESS)
    {
        if (scan_count == 0)
        {
            return "OK NONE\r\n";
        }

        response[scan_length++] = '\r';
        response[scan_length++] = '\n';
        response[scan_length] = '\0';

        return response;
    }

    return NULL;
}
