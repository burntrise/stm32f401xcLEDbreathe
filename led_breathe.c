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
    TIM2->ARR = 99; // num of steps -1 till reset
    TIM2->EGR = TIM_EGR_UG; // load the prescaler and clear the resulting update flag before starting TIM2
    while ((TIM2->SR & TIM_SR_UIF) == 0) {}
    TIM2->SR = 0;
    TIM2->CR1 |= TIM_CR1_CEN;
    // one event per 100 us
}

int main(void)
{
    led_init();
    tim2_init();
    int slot = 0;
    int pwm_cycles = 0;
    for (;;)
    {
        if ((TIM2->SR & TIM_SR_UIF) != 0)
        {
            TIM2->SR = 0; // every time when tim2 sets the UIF flag the program resets it and handles one interval

            if (slot < 25)
            {
                GPIOC->ODR &= ~(0b1 << 13); // led is on when 0<=slot<25
            }
            else
            {
                GPIOC->ODR |= (0b1 << 13); // turns off when dedicated interval ends
            }

            slot++;
            if (slot == 100)
            {
                slot = 0; // resets when slot reaches value=100
                pwm_cycles++;
            }
            if (pwm_cycles == 50)
            {
                pwm_cycles = 0; // start adc conversion here
            }
        }
    }
}