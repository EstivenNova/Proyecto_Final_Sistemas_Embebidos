
#ifndef USB_CMD_H_
#define USB_CMD_H_

#include <stdint.h>

/* Recepcion de datos desde USB CDC */
void USB_CMD_Receive(const uint8_t *data, uint32_t length);

/* Procesamiento de comandos en el bucle principal */
void USB_CMD_Task(void);

#endif /* USB_CMD_H_ */
