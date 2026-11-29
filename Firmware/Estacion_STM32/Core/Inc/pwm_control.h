
#ifndef PWM_CONTROL_H_
#define PWM_CONTROL_H_

#include "main.h"
#include <stdint.h>

/* Rango de frecuencias permitido */
#define PWM_MIN_FREQ 20U
#define PWM_MAX_FREQ 20000U

/* Configurar frecuencia y ciclo de trabajo */
HAL_StatusTypeDef PWM_Control_Set(
    uint8_t channel,
    uint32_t frequency,
    uint8_t duty);

/* Consultar frecuencia compartida */
uint32_t PWM_Control_GetFrequency(void);

/* Consultar ciclo de trabajo */
uint8_t PWM_Control_GetDuty(uint8_t channel);

#endif /* PWM_CONTROL_H_ */
