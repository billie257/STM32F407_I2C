#include "delay.h"


/** @brief  Initializes TIM3
  * @param  period: the TIM3 period
  * @param  psc: the TIM3 prescaler
  * @retval None
  */
void TIM3_Init(uint16_t arr, uint16_t psc)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
    TIM_TimeBaseStructure.TIM_Prescaler         = psc;
    TIM_TimeBaseStructure.TIM_CounterMode       = TIM_CounterMode_Down;
    TIM_TimeBaseStructure.TIM_Period            = arr;
    TIM_TimeBaseStructure.TIM_ClockDivision     = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);
}

/** @brief  Initializes the delay function
  * @param  None
  * @retval None
  */
int Delay_Init(void)
{
    TIM3_Init(100 - 1, 84 - 1); // ¶¨Ê±1us
    return 0;
}


/** @brief  Delays for a specified number of microseconds
  * @param  us: the number of microseconds to delay
  * @retval None
  */
void Delay_Us(uint32_t us)
{
    TIM3->ARR = us;
    TIM3->CNT = TIM3->ARR;
    TIM_Cmd(TIM3, ENABLE);
    while (TIM3->CNT != 0);
    TIM_Cmd(TIM3, DISABLE);
}

/** @brief  Delays for a specified number of milliseconds
  * @param  ms: the number of milliseconds to delay
  * @retval None
  */
void Delay_Ms(uint32_t ms)
{
    while (ms--)
    {
        Delay_Us(1000);
    }
}
