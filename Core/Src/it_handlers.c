#include <init.h>

static volatile uint8_t down_pb8 = 0, down_pb9 = 0, down_pb6 = 0;
static volatile uint8_t long_done_pb8 = 0, long_done_pb9 = 0;
static volatile uint32_t press_pb8 = 0, press_pb9 = 0, press_pb6 = 0;
static volatile uint32_t release_pb8 = 0, release_pb9 = 0, release_pb6 = 0;

void SysTick_Handler(void)
{
    global_tick_count++;

    // Проверка удержания PB8 (если держим >= 1000 мс и кнопка реально нажата)
    if (down_pb8 && !long_done_pb8) {
        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID8) == 0) {
            if (global_tick_count - press_pb8 >= LONG_PRESS_MS) {
                event_btn_mode = 2;
                long_done_pb8 = 1;
            }
        } else {
            down_pb8 = 0; // Сброс, если отпущена
        }
    }

    // Проверка удержания PB9 (если держим >= 1000 мс и кнопка реально нажата)
    if (down_pb9 && !long_done_pb9) {
        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID9) == 0) {
            if (global_tick_count - press_pb9 >= LONG_PRESS_MS) {
                event_btn_setup = 2;
                long_done_pb9 = 1;
            }
        } else {
            down_pb9 = 0;
        }
    }
}

void EXTI9_5_IRQHandler(void)
{
    // Кнопка PB8
    if (READ_BIT(EXTI->PR, EXTI_PR_PR8)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR8);
        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID8) == 0) {
            if (!down_pb8 && (global_tick_count - release_pb8 >= DELAY)) {
                press_pb8 = global_tick_count;
                down_pb8 = 1;
                long_done_pb8 = 0;
            }
        } else {
            if (down_pb8) {
                if (!long_done_pb8 && (global_tick_count - press_pb8 >= DELAY)) {
                    event_btn_mode = 1; // Короткое нажатие
                }
                down_pb8 = 0;
                long_done_pb8 = 0;
                release_pb8 = global_tick_count;
            }
        }
    }

    // Кнопка PB9
    if (READ_BIT(EXTI->PR, EXTI_PR_PR9)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR9);
        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID9) == 0) {
            if (!down_pb9 && (global_tick_count - release_pb9 >= DELAY)) {
                press_pb9 = global_tick_count;
                down_pb9 = 1;
                long_done_pb9 = 0;
            }
        } else {
            if (down_pb9) {
                if (!long_done_pb9 && (global_tick_count - press_pb9 >= DELAY)) {
                    event_btn_setup = 1; // Короткое нажатие
                }
                down_pb9 = 0;
                long_done_pb9 = 0;
                release_pb9 = global_tick_count;
            }
        }
    }

    // Кнопка PB6
    if (READ_BIT(EXTI->PR, EXTI_PR_PR6)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR6);
        if (READ_BIT(GPIOB->IDR, GPIO_IDR_ID6) == 0) {
            if (!down_pb6 && (global_tick_count - release_pb6 >= DELAY)) {
                press_pb6 = global_tick_count;
                down_pb6 = 1;
            }
        } else {
            if (down_pb6) {
                if (global_tick_count - press_pb6 >= DELAY) {
                    event_btn_param = 1;
                }
                down_pb6 = 0;
                release_pb6 = global_tick_count;
            }
        }
    }
}
