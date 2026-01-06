/**
 * @file    can.c
 * @brief   CAN 外设 MSP 初始化
 */

#include "can.h"
#include "main.h"

/**
 * @brief CAN MSP 初始化 (由 HAL_CAN_Init 自动调用)
 */
void HAL_CAN_MspInit(CAN_HandleTypeDef *hcan)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    if (hcan->Instance == CAN1)
    {
        /* 使能时钟 */
        __HAL_RCC_CAN1_CLK_ENABLE();
        __HAL_RCC_GPIOD_CLK_ENABLE();
        
        /**
         * CAN1 GPIO 配置
         * PD0  -> CAN1_RX
         * PD1  -> CAN1_TX
         */
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF9_CAN1;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
        
        /* 使能中断 */
        HAL_NVIC_SetPriority(CAN1_RX0_IRQn, 1, 0);
        HAL_NVIC_EnableIRQ(CAN1_RX0_IRQn);
    }
    else if (hcan->Instance == CAN2)
    {
        /* 使能时钟 (CAN2 需要同时使能 CAN1 时钟) */
        __HAL_RCC_CAN1_CLK_ENABLE();
        __HAL_RCC_CAN2_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();
        
        /**
         * CAN2 GPIO 配置
         * PB12 -> CAN2_RX
         * PB13 -> CAN2_TX
         */
        GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_13;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF9_CAN2;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        
        /* 使能中断 */
        HAL_NVIC_SetPriority(CAN2_RX0_IRQn, 1, 1);
        HAL_NVIC_EnableIRQ(CAN2_RX0_IRQn);
    }
}

/**
 * @brief CAN MSP 反初始化
 */
void HAL_CAN_MspDeInit(CAN_HandleTypeDef *hcan)
{
    if (hcan->Instance == CAN1)
    {
        __HAL_RCC_CAN1_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOD, GPIO_PIN_0 | GPIO_PIN_1);
        HAL_NVIC_DisableIRQ(CAN1_RX0_IRQn);
    }
    else if (hcan->Instance == CAN2)
    {
        __HAL_RCC_CAN2_CLK_DISABLE();
        HAL_GPIO_DeInit(GPIOB, GPIO_PIN_12 | GPIO_PIN_13);
        HAL_NVIC_DisableIRQ(CAN2_RX0_IRQn);
    }
}

