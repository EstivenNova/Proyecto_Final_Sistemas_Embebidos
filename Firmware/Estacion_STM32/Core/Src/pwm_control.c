/*
 * pwm_control.c
 *
 *  Created on: 28/11/2026
 *      Author: yeine
 */


#include "pwm_control.h"

/* Temporizador generado por CubeMX */
extern TIM_HandleTypeDef htim3;

/* Reloj TIM3 = 96 MHz
 * Prescaler = 95
 * Frecuencia de conteo = 1 MHz
 */

#define PWM_COUNTER_CLOCK 1000000U

/* Variables de estado */
static uint8_t pwm_started = 0U;

static uint32_t pwm_frequency = 1000U;

static uint8_t pwm_duty[2] = {0U, 0U};


/* =========================================================
 * INICIAR LOS DOS CANALES PWM
 * ========================================================= */

static HAL_StatusTypeDef PWM_Control_Start(void)
{
    if (pwm_started)
    {
        return HAL_OK;
    }

    /* Inicialmente ambos canales apagados */
    __HAL_TIM_SET_COMPARE(
        &htim3,
        TIM_CHANNEL_1,
        0U);

    __HAL_TIM_SET_COMPARE(
        &htim3,
        TIM_CHANNEL_2,
        0U);

    /* Iniciar canal 1 */
    if (HAL_TIM_PWM_Start(
            &htim3,
            TIM_CHANNEL_1) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Iniciar canal 2 */
    if (HAL_TIM_PWM_Start(
            &htim3,
            TIM_CHANNEL_2) != HAL_OK)
    {
        HAL_TIM_PWM_Stop(
            &htim3,
            TIM_CHANNEL_1);

        return HAL_ERROR;
    }

    pwm_started = 1U;

    return HAL_OK;
}


/* =========================================================
 * CONFIGURAR FRECUENCIA Y CICLO DE TRABAJO
 * ========================================================= */

HAL_StatusTypeDef PWM_Control_Set(
    uint8_t channel,
    uint32_t frequency,
    uint8_t duty)
{
    /* Validar canal */
    if ((channel < 1U) || (channel > 2U))
    {
        return HAL_ERROR;
    }

    /* Validar frecuencia */
    if ((frequency < PWM_MIN_FREQ) ||
        (frequency > PWM_MAX_FREQ))
    {
        return HAL_ERROR;
    }

    /* Validar ciclo de trabajo */
    if (duty > 100U)
    {
        return HAL_ERROR;
    }

    /* Iniciar canales PWM */
    if (PWM_Control_Start() != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Calcular periodo con redondeo */
    uint32_t period =
        (PWM_COUNTER_CLOCK + frequency / 2U)
        / frequency;

    uint32_t arr = period - 1U;

    /* Actualizar estado del canal solicitado */
    pwm_duty[channel - 1U] = duty;

    /* Calcular CCR para ambos canales */
    uint32_t ccr1 =
        (period * pwm_duty[0] + 50U) / 100U;

    uint32_t ccr2 =
        (period * pwm_duty[1] + 50U) / 100U;

    /* Actualizar periodo */
    __HAL_TIM_SET_AUTORELOAD(
        &htim3,
        arr);

    /* Actualizar ciclo de trabajo canal 1 */
    __HAL_TIM_SET_COMPARE(
        &htim3,
        TIM_CHANNEL_1,
        ccr1);

    /* Actualizar ciclo de trabajo canal 2 */
    __HAL_TIM_SET_COMPARE(
        &htim3,
        TIM_CHANNEL_2,
        ccr2);

    /* Aplicar nuevos valores del temporizador */
    htim3.Instance->EGR = TIM_EGR_UG;

    __HAL_TIM_CLEAR_FLAG(
        &htim3,
        TIM_FLAG_UPDATE);

    /* Guardar frecuencia efectiva redondeada */
    pwm_frequency =
        (PWM_COUNTER_CLOCK + period / 2U)
        / period;

    return HAL_OK;
}


/* =========================================================
 * CONSULTAR FRECUENCIA
 * ========================================================= */

uint32_t PWM_Control_GetFrequency(void)
{
    return pwm_frequency;
}


/* =========================================================
 * CONSULTAR CICLO DE TRABAJO
 * ========================================================= */

uint8_t PWM_Control_GetDuty(uint8_t channel)
{
    if ((channel < 1U) || (channel > 2U))
    {
        return 0U;
    }

    return pwm_duty[channel - 1U];
}
