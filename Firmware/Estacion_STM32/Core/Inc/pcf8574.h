
#ifndef PCF8574_H_
#define PCF8574_H_

#include "main.h"
#include <stdint.h>

/* Escaneo del bus I2C */
void PCF8574_ScanStart(void);
const char *PCF8574_ScanStep(void);

/* Validacion de direccion */
uint8_t PCF8574_ValidAddress(uint8_t address);

/* Escritura del expansor */
HAL_StatusTypeDef PCF8574_Write(
    uint8_t address,
    uint8_t value);

/* Lectura del expansor */
HAL_StatusTypeDef PCF8574_Read(
    uint8_t address,
    uint8_t *value);

#endif /* PCF8574_H_ */
