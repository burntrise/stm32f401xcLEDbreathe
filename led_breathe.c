#include <stdint.h>
#include <stm32f401xc.h>

static void led_init()
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    GPIOC->ODR |= (0b1 << 13);
    GPIOC->MODER &= ~(0b11 << 26);
    GPIOC->MODER |= (0b01 << 26);
    // pc13 integrated led init
}

static void tim2_init()
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    (void)RCC->APB1ENR;
    TIM2->CR1 = 0;
    TIM2->PSC = 15; // one step per 1 us
    TIM2->ARR = 9999; // count from 0 to 9999 in one pwm cycle
    TIM2->EGR = TIM_EGR_UG; // load the prescaler and clear the resulting update flag before starting TIM2
    while ((TIM2->SR & TIM_SR_UIF) == 0) {}
    TIM2->SR = 0;
    TIM2->CR1 |= TIM_CR1_CEN;
    // one update event per 10 ms
}

int main(void)
{
    led_init();
    tim2_init();
    int pwm_cycles = 0;
    for (;;)
    {
        uint32_t pos = TIM2->CNT; // current position in us
        if (pos < 2500u) // led is on for the first 2500 us
        {
            GPIOC->ODR &= ~(0b1 << 13);
        }
        else
        {
            GPIOC->ODR |= (0b1 << 13);
        }

        // count one full pwm cycle each time tim2 sets UIF
        if ((TIM2->SR & TIM_SR_UIF) != 0)
        {
            TIM2->SR = 0;
            pwm_cycles++;
        }
        if (pwm_cycles == 50)
        {
            pwm_cycles = 0; // 50 cycles take 500 ms, start adc conversion here later
        }
    }
}
