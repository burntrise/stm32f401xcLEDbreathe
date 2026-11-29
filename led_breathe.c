#include <stdint.h>
#include <stm32f401xc.h>

#define LED_DIM_ON_TIME_US 2500
#define LED_DIM_ON_TIME_US_BRIGHT 7500
#define PWM_CYCLE_COUNT_INPUT 50
#define ADC_RAW_THRESHOLD 1000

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
    // one timer update per 10 ms
}

static void adc1_init()
{
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;
    // select channel 16 for the internal temperature sensor
    ADC1->SQR3 &= ~0b11111;
    ADC1->SQR3 |= 16;
    // give channel 16 480 adc clock cycles to sample the voltage
    ADC1->SMPR1 &= ~(0b111 << 18);
    ADC1->SMPR1 |= (0b111 << 18);
    // enable the sensor, then power on adc1
    ADC->CCR |= ADC_CCR_TSVREFE;
    ADC1->CR2 |= ADC_CR2_ADON;
}

int main(void)
{
    led_init();
    adc1_init();
    tim2_init();
    int pwm_cycles = 0;
    int target = LED_DIM_ON_TIME_US; // led on-time in us, starts at 25%
    for (;;)
    {
        int pos = TIM2->CNT; // current position in the pwm cycle in us
        if (pos < target)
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
        if (pwm_cycles == PWM_CYCLE_COUNT_INPUT)
        {
            pwm_cycles = 0;
            ADC1->CR2 |= ADC_CR2_SWSTART; // start one measurement every 500 ms
        }
        if ((ADC1->SR & ADC_SR_EOC) != 0)
        {
            int raw = (int)ADC1->DR; // reading DR also clears EOC
            // use the adc reading to pick 25% or 75% brightness
            if (raw < ADC_RAW_THRESHOLD)
            {
                target = LED_DIM_ON_TIME_US;
            }
            else
            {
                target = LED_DIM_ON_TIME_US_BRIGHT;
            }
        }
    }
}
