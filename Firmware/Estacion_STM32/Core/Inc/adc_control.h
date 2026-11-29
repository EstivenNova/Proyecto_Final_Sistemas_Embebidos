#ifndef ADC_CONTROL_H_
#define ADC_CONTROL_H_

#include "main.h"
#include <stdint.h>

#define ADC_MAX_VALUE       4095U
#define ADC_REFERENCE_MV    3300U
#define ADC_SAMPLE_RATE     10000U
#define ADC_CHANNEL_COUNT   2U
#define ADC_BLOCK_MAX       1024U

HAL_StatusTypeDef ADC_Control_Start(void);
uint8_t ADC_Control_Read(uint8_t channel, uint16_t *value);
uint32_t ADC_Control_ToMillivolts(uint16_t value);

/* Captura de muestras consecutivas de un canal. */
HAL_StatusTypeDef ADC_Control_BlockStart(uint8_t channel, uint16_t n);
/* 0 = capturando, 1 = listo, -1 = error o sin captura. */
int ADC_Control_BlockStatus(void);
const uint16_t *ADC_Control_BlockData(void);
void ADC_Control_BlockCancel(void);

#endif /* ADC_CONTROL_H_ */
