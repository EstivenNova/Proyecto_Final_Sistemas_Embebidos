/* adc_control.c - ADC1, TIM2 TRGO y DMA circular.
 * PA0 = canal 0; PA1 = canal 1. Fs nominal: 10000 Hz/canal. */
#include "adc_control.h"
#include <stddef.h>

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim2;

#define ADC_DMA_LENGTH 128U
#define ADC_HALF_LENGTH (ADC_DMA_LENGTH / 2U)

static volatile uint16_t adc_dma_buffer[ADC_DMA_LENGTH]
    __attribute__((aligned(4)));
static volatile uint32_t adc_latest;
static volatile uint8_t adc_ready, adc_error;
static uint8_t adc_started, adc_attempted;

/* Un bloque se escribe solo desde los callbacks DMA. */
enum { BLOCK_IDLE, BLOCK_CAPTURE, BLOCK_READY };
static volatile uint8_t block_state = BLOCK_IDLE;
static volatile uint8_t block_channel, block_skip;
static volatile uint16_t block_count, block_target;
static uint16_t block_data[ADC_BLOCK_MAX];

HAL_StatusTypeDef ADC_Control_Start(void)
{
    if (adc_error) return HAL_ERROR;
    if (adc_started) return HAL_OK;
    if (adc_attempted) return HAL_ERROR;
    adc_attempted = 1U;
    adc_ready = 0U;
    __HAL_TIM_SET_COUNTER(&htim2, 0U);
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buffer,
                          ADC_DMA_LENGTH) != HAL_OK) {
        adc_error = 1U;
        return HAL_ERROR;
    }
    if (HAL_TIM_Base_Start(&htim2) != HAL_OK) {
        HAL_ADC_Stop_DMA(&hadc1);
        adc_error = 1U;
        return HAL_ERROR;
    }
    adc_started = 1U;
    return HAL_OK;
}

/* Cada mitad contiene 32 pares PA0/PA1, en orden temporal. */
static void ADC_Control_Update(uint32_t first)
{
    uint32_t end = first + ADC_HALF_LENGTH;
    uint16_t ch0 = adc_dma_buffer[end - 2U];
    uint16_t ch1 = adc_dma_buffer[end - 1U];
    adc_latest = ((uint32_t)ch1 << 16) | ch0;
    __DMB();
    adc_ready = 1U;

    if (block_state != BLOCK_CAPTURE || adc_error) return;
    /* Desechar la primera mitad notificada para capturar solo
       muestras posteriores a la solicitud. */
    if (block_skip) {
        block_skip = 0U;
        return;
    }
    for (uint32_t i = first + block_channel; i < end; i += 2U) {
        block_data[block_count++] = adc_dma_buffer[i];
        if (block_count == block_target) {
            __DMB();
            block_state = BLOCK_READY;
            break;
        }
    }
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) ADC_Control_Update(0U);
}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) ADC_Control_Update(ADC_HALF_LENGTH);
}
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        adc_error = 1U;
        adc_ready = 0U;
        block_state = BLOCK_IDLE;
    }
}

uint8_t ADC_Control_Read(uint8_t channel, uint16_t *value)
{
    if (channel >= ADC_CHANNEL_COUNT || value == NULL ||
        !adc_started || !adc_ready || adc_error) return 0U;
    uint32_t snapshot = adc_latest;
    *value = (channel == 0U) ? (uint16_t)snapshot :
                              (uint16_t)(snapshot >> 16);
    return 1U;
}

uint32_t ADC_Control_ToMillivolts(uint16_t value)
{
    if (value > ADC_MAX_VALUE) value = ADC_MAX_VALUE;
    return ((uint32_t)value * ADC_REFERENCE_MV + ADC_MAX_VALUE / 2U)
           / ADC_MAX_VALUE;
}

HAL_StatusTypeDef ADC_Control_BlockStart(uint8_t channel, uint16_t n)
{
    if (channel >= ADC_CHANNEL_COUNT ||
        (n != 256U && n != 512U && n != 1024U)) return HAL_ERROR;
    if (ADC_Control_Start() != HAL_OK) return HAL_ERROR;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (block_state != BLOCK_IDLE || adc_error) {
        __set_PRIMASK(primask);
        return HAL_BUSY;
    }
    block_channel = channel;
    block_count = 0U;
    block_target = n;
    block_skip = 1U;
    __DMB();
    block_state = BLOCK_CAPTURE;
    __set_PRIMASK(primask);
    return HAL_OK;
}

int ADC_Control_BlockStatus(void)
{
    if (adc_error || block_state == BLOCK_IDLE) return -1;
    if (block_state == BLOCK_READY) {
        __DMB();
        return 1;
    }
    return 0;
}

const uint16_t *ADC_Control_BlockData(void)
{
    return ADC_Control_BlockStatus() == 1 ? block_data : NULL;
}

void ADC_Control_BlockCancel(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    block_state = BLOCK_IDLE;
    __set_PRIMASK(primask);
}
