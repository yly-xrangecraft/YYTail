/**
 * @file    tim.c
 * @brief   定时器 MSP 初始化
 */

#include "tim.h"
#include "main.h"

/**
 * @brief TIM MSP 初始化
 */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        /* 使能 TIM6 时钟 */
        __HAL_RCC_TIM6_CLK_ENABLE();
        
        /* 配置中断 */
        HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 0, 0);
        HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
    }
}

/**
 * @brief TIM MSP 反初始化
 */
void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        __HAL_RCC_TIM6_CLK_DISABLE();
        HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
    }
}

