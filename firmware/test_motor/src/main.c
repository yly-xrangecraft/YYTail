/**
 * @file    main.c
 * @brief   M3508 电机测试程序 - 三电机顺时针旋转测试
 * @author  YYTail Project
 * @date    2026-01-05
 * 
 * @note    硬件配置:
 *          - CAN1: 电机1 (ID=0x201), 电机2 (ID=0x202), 电机3 (ID=0x203)
 *          - 控制器: RoboMaster 开发板 C 型 (STM32F407)
 * 
 * @warning 测试前请确保:
 *          1. 电机已正确连接且机械结构安全
 *          2. 电源电压为 24V
 *          3. CAN 总线末端已接 120Ω 终端电阻
 *          4. 三个电调的 ID 分别设置为 001, 010, 011
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "can.h"
#include "gpio.h"
#include "tim.h"

/* Private defines -----------------------------------------------------------*/
#define MOTOR_CONTROL_PERIOD    1       // 电机控制周期 (ms) - 1000Hz 高频发送
#define TEST_CURRENT            5000    // 目标电流值 (5000 ≈ 6.1A，确保足够扭矩)
#define RAMP_STEP               100     // 电流斜坡步进值

/* CAN ID 定义 */
#define CAN_MOTOR_1_4_TX_ID     0x200   // 发送给电机 1-4 的帧 ID
#define CAN_MOTOR_5_8_TX_ID     0x1FF   // 发送给电机 5-8 的帧 ID

/* Private typedef -----------------------------------------------------------*/
typedef struct {
    int16_t  target_current;    // 目标电流 (-16384 ~ +16384)
    uint16_t angle;             // 反馈: 转子角度 (0-8191)
    int16_t  speed_rpm;         // 反馈: 转速 (RPM)
    int16_t  real_current;      // 反馈: 实际电流 (mA)
    uint8_t  temperature;       // 反馈: 温度 (°C)
} Motor_t;

/* Private variables ---------------------------------------------------------*/
CAN_HandleTypeDef hcan1;
CAN_HandleTypeDef hcan2;
TIM_HandleTypeDef htim6;

// 电机数据结构
Motor_t motor_can1[3];  // CAN1 上的 3 个电机 (ID=1,2,3)

// 系统状态
volatile uint8_t motor_control_flag = 0;

// 当前输出电流（用于斜坡控制）
int16_t current_output = 0;

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void CAN1_Init(void);
void CAN2_Init(void);
void CAN_Filter_Init(void);
void TIM6_Init(void);

void Motor_SendCurrent_CAN1(int16_t i1, int16_t i2, int16_t i3, int16_t i4);
void Motor_SendCurrent_CAN2(int16_t i1, int16_t i2, int16_t i3, int16_t i4);
void Motor_ParseFeedback(uint32_t rx_id, uint8_t *data, CAN_HandleTypeDef *hcan);

void LED_Toggle(void);
void Error_Handler(void);

/* Main function -------------------------------------------------------------*/
int main(void)
{
    /* MCU 初始化 */
    HAL_Init();
    SystemClock_Config();
    
    /* 外设初始化 */
    MX_GPIO_Init();
    CAN1_Init();
    CAN2_Init();
    CAN_Filter_Init();
    TIM6_Init();
    
    /* 启动 CAN */
    if (HAL_CAN_Start(&hcan1) != HAL_OK)
    {
        Error_Handler();
    }
    
    /* ★ 激活 CAN 接收中断（可选但推荐，用于接收反馈） */
    if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
    {
        Error_Handler();
    }
    
    /* 点亮绿灯表示初始化成功 */
    HAL_GPIO_WritePin(GPIOH, GPIO_PIN_11, GPIO_PIN_RESET);  // 绿灯亮
    
    /* 等待电调初始化 (3秒) */
    HAL_Delay(3000);
    
    /* 关闭绿灯，开始测试 */
    HAL_GPIO_WritePin(GPIOH, GPIO_PIN_11, GPIO_PIN_SET);    // 绿灯灭
    
    /* 主循环 - 1ms 周期发送 */
    uint16_t led_cnt = 0;
    
    while (1)
    {
        /* 电流斜坡控制 */
        if (current_output < TEST_CURRENT)
        {
            current_output += RAMP_STEP;
            if (current_output > TEST_CURRENT)
            {
                current_output = TEST_CURRENT;
            }
        }
        
        /* 发送 CAN1 电机控制指令 - 所有4个电机位都发送相同电流 */
        Motor_SendCurrent_CAN1(
            current_output,     // 电机1 (ID=0x201)
            current_output,     // 电机2 (ID=0x202)
            current_output,     // 电机3 (ID=0x203)
            current_output      // 电机4 (ID=0x204) - 也发送，以防万一
        );
        
        /* LED 指示灯闪烁 */
        if (++led_cnt >= 500)   // 500ms 闪烁一次 (1ms * 500)
        {
            led_cnt = 0;
            LED_Toggle();
        }
        
        /* 1ms 延时 (1000Hz 控制频率) */
        HAL_Delay(1);
    }
}

/* CAN1 初始化 ---------------------------------------------------------------*/
void CAN1_Init(void)
{
    hcan1.Instance = CAN1;
    hcan1.Init.Prescaler = 3;                       // 分频系数
    hcan1.Init.Mode = CAN_MODE_NORMAL;              // 正常模式
    hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;         // 同步跳转宽度
    hcan1.Init.TimeSeg1 = CAN_BS1_9TQ;              // 时间段1 (采样点 = 10/14 = 71.4%)
    hcan1.Init.TimeSeg2 = CAN_BS2_4TQ;              // 时间段2
    hcan1.Init.TimeTriggeredMode = DISABLE;
    hcan1.Init.AutoBusOff = ENABLE;                 // 自动离线管理
    hcan1.Init.AutoWakeUp = DISABLE;
    hcan1.Init.AutoRetransmission = ENABLE;         // ★ 启用自动重传，确保消息送达
    hcan1.Init.ReceiveFifoLocked = DISABLE;
    hcan1.Init.TransmitFifoPriority = ENABLE;       // ★ 按请求顺序发送，避免乱序
    
    // 波特率 = APB1(42MHz) / Prescaler / (SJW + BS1 + BS2)
    //        = 42MHz / 3 / (1 + 9 + 4) = 1 Mbps
    
    if (HAL_CAN_Init(&hcan1) != HAL_OK)
    {
        Error_Handler();
    }
}

/* CAN2 初始化 ---------------------------------------------------------------*/
void CAN2_Init(void)
{
    hcan2.Instance = CAN2;
    hcan2.Init.Prescaler = 3;
    hcan2.Init.Mode = CAN_MODE_NORMAL;
    hcan2.Init.SyncJumpWidth = CAN_SJW_1TQ;
    hcan2.Init.TimeSeg1 = CAN_BS1_9TQ;              // ★ 与 CAN1 保持一致
    hcan2.Init.TimeSeg2 = CAN_BS2_4TQ;              // ★ 与 CAN1 保持一致
    hcan2.Init.TimeTriggeredMode = DISABLE;
    hcan2.Init.AutoBusOff = ENABLE;
    hcan2.Init.AutoWakeUp = DISABLE;
    hcan2.Init.AutoRetransmission = ENABLE;
    hcan2.Init.ReceiveFifoLocked = DISABLE;
    hcan2.Init.TransmitFifoPriority = ENABLE;       // ★ 与 CAN1 保持一致
    
    if (HAL_CAN_Init(&hcan2) != HAL_OK)
    {
        Error_Handler();
    }
}

/* CAN 过滤器初始化 ----------------------------------------------------------*/
void CAN_Filter_Init(void)
{
    CAN_FilterTypeDef filter;
    
    /* CAN1 过滤器配置 (FilterBank 0-13) */
    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0x0000;
    filter.FilterIdLow = 0x0000;
    filter.FilterMaskIdHigh = 0x0000;
    filter.FilterMaskIdLow = 0x0000;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14;               // CAN2 从 FilterBank 14 开始
    
    if (HAL_CAN_ConfigFilter(&hcan1, &filter) != HAL_OK)
    {
        Error_Handler();
    }
    
    /* CAN2 过滤器配置 (FilterBank 14-27) */
    filter.FilterBank = 14;
    filter.SlaveStartFilterBank = 14;
    
    if (HAL_CAN_ConfigFilter(&hcan2, &filter) != HAL_OK)
    {
        Error_Handler();
    }
}

/* 定时器6 初始化 (10ms 周期) ------------------------------------------------*/
void TIM6_Init(void)
{
    htim6.Instance = TIM6;
    htim6.Init.Prescaler = 8400 - 1;                // 84MHz / 8400 = 10kHz
    htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim6.Init.Period = 100 - 1;                    // 10kHz / 100 = 100Hz (10ms)
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    
    if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
    {
        Error_Handler();
    }
}

/* CAN1 发送电机电流 ---------------------------------------------------------*/
void Motor_SendCurrent_CAN1(int16_t i1, int16_t i2, int16_t i3, int16_t i4)
{
    CAN_TxHeaderTypeDef tx_header;
    uint8_t tx_data[8];
    uint32_t tx_mailbox;
    uint32_t wait_count = 0;
    
    tx_header.StdId = CAN_MOTOR_1_4_TX_ID;          // 0x200
    tx_header.IDE = CAN_ID_STD;
    tx_header.RTR = CAN_RTR_DATA;
    tx_header.DLC = 8;
    tx_header.TransmitGlobalTime = DISABLE;
    
    /* 电流值限幅 */
    i1 = (i1 > 16384) ? 16384 : ((i1 < -16384) ? -16384 : i1);
    i2 = (i2 > 16384) ? 16384 : ((i2 < -16384) ? -16384 : i2);
    i3 = (i3 > 16384) ? 16384 : ((i3 < -16384) ? -16384 : i3);
    i4 = (i4 > 16384) ? 16384 : ((i4 < -16384) ? -16384 : i4);
    
    /* 组装数据帧 */
    tx_data[0] = (uint8_t)(i1 >> 8);                // 电机1 电流高8位
    tx_data[1] = (uint8_t)(i1 & 0xFF);              // 电机1 电流低8位
    tx_data[2] = (uint8_t)(i2 >> 8);                // 电机2 电流高8位
    tx_data[3] = (uint8_t)(i2 & 0xFF);              // 电机2 电流低8位
    tx_data[4] = (uint8_t)(i3 >> 8);                // 电机3 电流高8位
    tx_data[5] = (uint8_t)(i3 & 0xFF);              // 电机3 电流低8位
    tx_data[6] = (uint8_t)(i4 >> 8);                // 电机4 电流高8位
    tx_data[7] = (uint8_t)(i4 & 0xFF);              // 电机4 电流低8位
    
    /* ★ 等待发送邮箱空闲，带合理超时（约100us @ 168MHz） */
    while (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) == 0)
    {
        if (++wait_count > 10000)
        {
            /* 超时：尝试取消一个挂起的发送并重新发送 */
            HAL_CAN_AbortTxRequest(&hcan1, CAN_TX_MAILBOX0 | CAN_TX_MAILBOX1 | CAN_TX_MAILBOX2);
            break;
        }
    }
    
    /* 发送消息 */
    HAL_CAN_AddTxMessage(&hcan1, &tx_header, tx_data, &tx_mailbox);
}

/* CAN2 发送电机电流 ---------------------------------------------------------*/
void Motor_SendCurrent_CAN2(int16_t i1, int16_t i2, int16_t i3, int16_t i4)
{
    CAN_TxHeaderTypeDef tx_header;
    uint8_t tx_data[8];
    uint32_t tx_mailbox;
    uint32_t wait_count = 0;
    
    tx_header.StdId = CAN_MOTOR_1_4_TX_ID;          // 0x200
    tx_header.IDE = CAN_ID_STD;
    tx_header.RTR = CAN_RTR_DATA;
    tx_header.DLC = 8;
    tx_header.TransmitGlobalTime = DISABLE;
    
    /* 电流值限幅 */
    i1 = (i1 > 16384) ? 16384 : ((i1 < -16384) ? -16384 : i1);
    i2 = (i2 > 16384) ? 16384 : ((i2 < -16384) ? -16384 : i2);
    i3 = (i3 > 16384) ? 16384 : ((i3 < -16384) ? -16384 : i3);
    i4 = (i4 > 16384) ? 16384 : ((i4 < -16384) ? -16384 : i4);
    
    /* 组装数据帧 */
    tx_data[0] = (uint8_t)(i1 >> 8);
    tx_data[1] = (uint8_t)(i1 & 0xFF);
    tx_data[2] = (uint8_t)(i2 >> 8);
    tx_data[3] = (uint8_t)(i2 & 0xFF);
    tx_data[4] = (uint8_t)(i3 >> 8);
    tx_data[5] = (uint8_t)(i3 & 0xFF);
    tx_data[6] = (uint8_t)(i4 >> 8);
    tx_data[7] = (uint8_t)(i4 & 0xFF);
    
    /* ★ 等待发送邮箱空闲，带合理超时 */
    while (HAL_CAN_GetTxMailboxesFreeLevel(&hcan2) == 0)
    {
        if (++wait_count > 10000)
        {
            HAL_CAN_AbortTxRequest(&hcan2, CAN_TX_MAILBOX0 | CAN_TX_MAILBOX1 | CAN_TX_MAILBOX2);
            break;
        }
    }
    
    HAL_CAN_AddTxMessage(&hcan2, &tx_header, tx_data, &tx_mailbox);
}

/* CAN 接收回调函数 ----------------------------------------------------------*/
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef rx_header;
    uint8_t rx_data[8];
    
    if (hcan->Instance == CAN1)
    {
        HAL_CAN_GetRxMessage(&hcan1, CAN_RX_FIFO0, &rx_header, rx_data);
        Motor_ParseFeedback(rx_header.StdId, rx_data, &hcan1);
    }
    else if (hcan->Instance == CAN2)
    {
        HAL_CAN_GetRxMessage(&hcan2, CAN_RX_FIFO0, &rx_header, rx_data);
        Motor_ParseFeedback(rx_header.StdId, rx_data, &hcan2);
    }
}

/* 解析电机反馈数据 ----------------------------------------------------------*/
void Motor_ParseFeedback(uint32_t rx_id, uint8_t *data, CAN_HandleTypeDef *hcan)
{
    Motor_t *motor = NULL;
    
    if (hcan->Instance == CAN1)
    {
        switch (rx_id)
        {
            case 0x201: motor = &motor_can1[0]; break;  // CAN1 电机1
            case 0x202: motor = &motor_can1[1]; break;  // CAN1 电机2
            case 0x203: motor = &motor_can1[2]; break;  // CAN1 电机3
            default: return;
        }
    }
    
    if (motor != NULL)
    {
        motor->angle        = (uint16_t)(data[0] << 8 | data[1]);
        motor->speed_rpm    = (int16_t)(data[2] << 8 | data[3]);
        motor->real_current = (int16_t)(data[4] << 8 | data[5]);
        motor->temperature  = data[6];
    }
}

/* 定时器中断回调 ------------------------------------------------------------*/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        motor_control_flag = 1;
    }
}

/* LED 切换 ------------------------------------------------------------------*/
void LED_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOH, GPIO_PIN_11);  // 绿色 LED
}

/* 错误处理 ------------------------------------------------------------------*/
void Error_Handler(void)
{
    /* LED 快闪表示错误 */
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOH, GPIO_PIN_12);  // 红色 LED
        HAL_Delay(100);
    }
}

/* 系统时钟配置 (168MHz) -----------------------------------------------------*/
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 6;     // HSE = 12MHz
    RCC_OscInitStruct.PLL.PLLN = 168;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 7;
    
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;      // 168 MHz
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;       // 42 MHz
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;       // 84 MHz

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
    {
        Error_Handler();
    }
}

