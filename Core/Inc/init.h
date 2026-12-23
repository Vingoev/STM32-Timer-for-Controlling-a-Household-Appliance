#ifndef INIT_H
#define INIT_H

#include <stdint.h>
#include <stm32f4xx.h>
#include <stm32f446xx.h>

#define DELAY           100      // Время антидребезга, мс
#define LONG_PRESS_MS   1000    // Время длительного нажатия (1 сек), мс

extern volatile uint32_t global_tick_count;  // Счётчик миллисекунд

// События кнопок (1 - короткое нажатие, 2 - длинное нажатие)
extern volatile uint8_t event_btn_mode;      // PB8 - смена режима / перезапуск
extern volatile uint8_t event_btn_setup;     // PB9 - настройка / вкл-выкл системы
extern volatile uint8_t event_btn_param;     // PB6 - выбор параметра

void __RCC_Config(void);
void __GPIO_Config(void);
void __ADC_Config(void);
void __ITR_Config(void);
void SysTick_Init_Config(void);

uint16_t ADC_Read(void);
void SysTick_Handler(void);
void EXTI9_5_IRQHandler(void);

#endif
