#include <init.h>

// Переменные состояния для MCUViewer
volatile uint8_t  sys_enabled = 1;           // 1 - система включена, 0 - выключена
volatile uint8_t  setup_mode = 0;            // 0 - рабочий режим, 1 - режим настройки
volatile uint8_t  work_mode = 0;             // 0 - однократный, 1 - циклический, 2 - кратковременный
volatile uint8_t  selected_param = 0;        // 0 - время работы, 1 - время паузы, 2 - число повторов
volatile uint16_t pot_value = 0;            // Текущее значение потенциометра (0...4095) 

// Настройки для каждого режима
volatile uint32_t single_time_ms = 2000;    // Режим 0 (Однократный): длительность работы (1000...10000 мс)

volatile uint32_t cyclic_time_ms = 1500;    // Режим 1 (Циклический): длительность работы (1000...10000 мс)
volatile uint32_t pause_time_ms = 1000;     // Режим 1 (Циклический): длительность паузы (1000...10000 мс)
volatile uint8_t  repeat_count = 3;         // Режим 1 (Циклический): количество повторов (1...10)

volatile uint32_t short_time_ms = 500;      // Режим 2 (Кратковременный): длительность импульса (100...1000 мс)

// Состояние светодиодов для MCUViewer (1 - горит, 0 - не горит)
volatile uint8_t led_load_state = 0;        // PA9 - Нагрузка
volatile uint8_t led1_ind_state = 0;        // PA7 - Индикатор 1 (Однократный / Работа)
volatile uint8_t led2_ind_state = 0;        // PA6 - Индикатор 2 (Циклический / Пауза)
volatile uint8_t led3_ind_state = 0;        // PA5 - Индикатор 3 (Кратковременный / Повторы)

// Счётчик выполненных циклов для MCUViewer
volatile uint8_t cycles_done = 0;           // Сколько циклов уже выполнено в циклическом режиме

// Внутренние переменные таймера нагрузки
uint8_t  active_now = 0;
uint8_t  pause_now = 0;
uint32_t start_time = 0;

// Управление светодиодами (1 - PA9, 2 - PA7, 3 - PA6, 4 - PA5)
void led_set(uint8_t num, uint8_t state)
{
    if (num == 1) { // Нагрузка (PA9)
        if (state) SET_BIT(GPIOA->BSRR, GPIO_BSRR_BS9);
        else       SET_BIT(GPIOA->BSRR, GPIO_BSRR_BR9);
        led_load_state = state;
    }
    if (num == 2) { // Индикатор 1 (PA7)
        if (state) SET_BIT(GPIOA->BSRR, GPIO_BSRR_BS7);
        else       SET_BIT(GPIOA->BSRR, GPIO_BSRR_BR7);
        led1_ind_state = state;
    }
    if (num == 3) { // Индикатор 2 (PA6)
        if (state) SET_BIT(GPIOA->BSRR, GPIO_BSRR_BS6);
        else       SET_BIT(GPIOA->BSRR, GPIO_BSRR_BR6);
        led2_ind_state = state;
    }
    if (num == 4) { // Индикатор 3 (PA5)
        if (state) SET_BIT(GPIOA->BSRR, GPIO_BSRR_BS5);
        else       SET_BIT(GPIOA->BSRR, GPIO_BSRR_BR5);
        led3_ind_state = state;
    }
}

// Погасить все светодиоды
void all_off(void)
{
    for (uint8_t i = 1; i <= 4; i++) led_set(i, 0);
}

// Запуск/перезапуск выбранного режима заново
void restart_mode(uint32_t now)
{
    active_now = 1;
    pause_now = 0;
    cycles_done = 0;
    start_time = now;
    led_set(1, 1); // Включаем нагрузку (PA9)
}

int main(void)
{
    __RCC_Config();
    __GPIO_Config();
    __ADC_Config();
    __ITR_Config();
    SysTick_Init_Config();

    all_off();
    restart_mode(global_tick_count);

    while (1)
    {
        uint32_t now = global_tick_count;

        // Постоянно считываем потенциометр
        pot_value = ADC_Read();

        // Обработка кнопки PB9 (Вход/выход настройки или Вкл/Выкл системы)
        if (event_btn_setup)
        {
            uint8_t ev = event_btn_setup;
            event_btn_setup = 0;

            if (ev == 2) // Длинное нажатие: вкл/выкл системы
            {
                sys_enabled = !sys_enabled;
                if (!sys_enabled)
                {
                    all_off();
                    active_now = 0;
                    setup_mode = 0;
                    event_btn_mode = 0;
                    event_btn_param = 0;
                }
                else
                {
                    restart_mode(now);
                }
            }
            else if (ev == 1 && sys_enabled) // Короткое нажатие: вход/выход из настройки
            {
                setup_mode = !setup_mode;
                if (setup_mode)
                {
                    led_set(1, 0);          // Отключаем нагрузку на время настройки
                    active_now = 0;
                    selected_param = 0;     // Начинаем с первого параметра текущего режима
                }
                else
                {
                    restart_mode(now);      // Выход из настройки: запускаем режим заново
                }
            }
        }

        // Если система выключена, то игнорируем остальные кнопки и логику
        if (!sys_enabled) continue;

        // Обработка кнопки PB8 (Смена режима / перезапуск режима)
        if (event_btn_mode)
        {
            uint8_t ev = event_btn_mode;
            event_btn_mode = 0;

            if (!setup_mode) // Работает только вне режима настройки
            {
                if (ev == 1) // Короткое нажатие: смена режима
                {
                    work_mode++;
                    if (work_mode > 2) work_mode = 0;
                    restart_mode(now);
                }
                else if (ev == 2) // Длинное нажатие: перезапуск текущего режима
                {
                    restart_mode(now);
                }
            }
        }

        // Обработка кнопки PB6 (Выбор параметра в режиме настройки)
        if (event_btn_param)
        {
            uint8_t ev = event_btn_param;
            event_btn_param = 0;

            if (setup_mode && ev == 1)
            {
                if (work_mode == 1)
                {
                    // В циклическом режиме доступны все 3 параметра
                    selected_param++;
                    if (selected_param > 2) selected_param = 0;
                }
                else
                {
                    // В однократном (0) и кратковременном (2) настраивается только длительность (PA7)
                    selected_param = 0;
                }
            }
        }

        // Режим настройки: меняем только параметры текущего work_mode
        if (setup_mode)
        {
            if (work_mode == 0) // Настройка однократного режима
            {
                single_time_ms = (10 + ((uint32_t)pot_value * 90) / 4095) * 100; // 1000...10000 мс
            }
            else if (work_mode == 1) // Настройка циклического режима
            {
                if (selected_param == 0)
                {
                    cyclic_time_ms = (10 + ((uint32_t)pot_value * 90) / 4095) * 100; // 1000...10000 мс
                }
                else if (selected_param == 1)
                {
                    pause_time_ms = (10 + ((uint32_t)pot_value * 90) / 4095) * 100;  // 1000...10000 мс
                }
                else if (selected_param == 2)
                {
                    repeat_count = 1 + ((uint32_t)pot_value * 10) / 4096;            // 1...10 повторов
                }
            }
            else if (work_mode == 2) // Настройка кратковременного режима
            {
                short_time_ms = (2 + ((uint32_t)pot_value * 18) / 4095) * 50;        // 100...1000 мс
            }

            // Индикация настройки: мигает светодиод выбранного параметра (период 300 мс)
            uint8_t flash = (now % 300 < 150) ? 1 : 0;
            led_set(2, (selected_param == 0) ? flash : 0); // PA7 - Длительность работы
            led_set(3, (selected_param == 1) ? flash : 0); // PA6 - Длительность паузы
            led_set(4, (selected_param == 2) ? flash : 0); // PA5 - Количество повторов
        }
        // Рабочий режим
        else
        {
            // Индикация текущего режима: постоянно горит соответствующий светодиод
            led_set(2, (work_mode == 0) ? 1 : 0); // PA7 - Однократный
            led_set(3, (work_mode == 1) ? 1 : 0); // PA6 - Циклический
            led_set(4, (work_mode == 2) ? 1 : 0); // PA5 - Кратковременный

            if (active_now)
            {
                if (work_mode == 0) // Однократный режим (использует single_time_ms)
                {
                    if (now - start_time >= single_time_ms)
                    {
                        led_set(1, 0);
                        active_now = 0;
                    }
                }
                else if (work_mode == 1) // Циклический режим (использует cyclic_time_ms, pause_time_ms, repeat_count)
                {
                    if (!pause_now) // Фаза работы (нагрузка горит)
                    {
                        if (now - start_time >= cyclic_time_ms)
                        {
                            led_set(1, 0);
                            cycles_done++;
                            if (cycles_done >= repeat_count)
                            {
                                active_now = 0; // Все повторы завершены
                            }
                            else
                            {
                                pause_now = 1; // Переходим к паузе
                                start_time = now;
                            }
                        }
                    }
                    else // Фаза паузы (нагрузка погашена)
                    {
                        if (now - start_time >= pause_time_ms)
                        {
                            led_set(1, 1);
                            pause_now = 0; // Новый цикл работы
                            start_time = now;
                        }
                    }
                }
                else if (work_mode == 2) // Кратковременный режим (использует short_time_ms)
                {
                    if (now - start_time >= short_time_ms)
                    {
                        led_set(1, 0);
                        active_now = 0;
                    }
                }
            }
        }
    }
};