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
    TIM2->ARR = 9999; // num of steps -1 till reset
    TIM2->EGR = TIM_EGR_UG; // load the prescaler and clear the resulting update flag before starting TIM2
    while ((TIM2->SR & TIM_SR_UIF) == 0) {}
    TIM2->SR = 0;
    TIM2->CR1 |= TIM_CR1_CEN;
    // one event per 10ms
}
static void adc1_init()
{
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;
    ADC1->SQR3 &= ~0b11111;
    ADC1->SQR3 |= 16;
    ADC1->SMPR1 &= ~(0b111 << 18);
    ADC1->SMPR1 |= (0b111 << 18);
    ADC->CCR |= ADC_CCR_TSVREFE;
    ADC1->CR2 |= ADC_CR2_ADON;
}

int main(void)
{
    led_init();
    adc1_init();
    tim2_init();
    int pwm_cycles = 0;
    for (;;)
    {
        int pos = TIM2->CNT;
        if (pos < 2500)
        {
            GPIOC->ODR &= ~(0b1 << 13);

        }
        else
        {
            GPIOC->ODR |= (0b1 << 13);

        }
        if ((TIM2->SR & TIM_SR_UIF) != 0)
        {
            TIM2->SR = 0;
            pwm_cycles++;

        }
        if (pwm_cycles == 50)
        {
            pwm_cycles = 0;
        }
    }
}
