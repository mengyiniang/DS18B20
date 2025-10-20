//
// Created by Liub on 2025/10/20.
//
#include "main.h"
#include "ds18b20_lib.h"

DS18B20_HandleTypeDef hDs18b20;/*!< definition handle. */
uint32_t cmd = 0;/*!< command. */

/*!< definition bsp func. */
void push_high(void) {
    LL_GPIO_SetOutputPin(BUS_GPIO_Port, BUS_Pin);
}

void push_low(void) {
    LL_GPIO_ResetOutputPin(BUS_GPIO_Port, BUS_Pin);
}

uint32_t read_bus() {
    /*!< High -> 0x00000001. */
    /*!< Low  -> 0x00000000. */
    return (LL_GPIO_ReadInputPort(BUS_GPIO_Port) >> BUS_PIN_Pos) & 0x01;
}

void delay_callba(uint32_t us) {
    TIM17->ARR = us;
    TIM17->CR1 |= TIM_CR1_CEN;
}

/*!< Timer interrupt function entry. */
void TIMx_IRQHandler(void) {
    /*!< clear SR. */
    // TIMx->SR = 0;
    /*!< execute callback. */
    ds18b20_timer_interrupt_callback(&hDs18b20);
}

void MX_GPIO_Init() {
    // do something...
}

void MX_TIMx_Init() {
    // Initialize TIMx
    // pass...

    /*!< clear SR. */
    // TIMx->SR = 0;

    /*!< enable interrupt. */
    // TIMx->DIER |= TIM_DIER_UIE;
}

int main(void) {
    MX_GPIO_Init();
    MX_TIMx_Init();

    // register functions
    ds18b20_init_register(&hDs18b20, push_high, push_low, read_bus, delay_callba);

    while (1) {
        // Execute the corresponding function according to the command
        switch (cmd) {
            case 1:/*!< convert temperature. */
                ds18b20_ct(&hDs18b20);
                cmd = 0;
                break;
            case 2: /*!< read temporary register. */
                ds18b20_read(&hDs18b20);
                cmd = 0;
                break;
            case 3:/*!< read rom. */
                ds18b20_read_rom(&hDs18b20);
                cmd = 0;
                break;
            case 4: /*!< loop execution. */
                if (hDs18b20.step == 0) {
                    // step == 0 --> idle state, execute next time
                    ds18b20_get_temperature(&hDs18b20);
                }
                break;
            default: /*!< and so on... */
                break;

        }
    }
}