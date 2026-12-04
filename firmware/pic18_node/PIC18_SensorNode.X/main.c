#include "config_bits.h"
#include "hal_config.h"
#include <stdio.h>

// Prototypes for our other .c modules
void lcd_init(void);
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_print(const char *text);

void adc_init(void);
uint16_t adc_read_avg8(uint8_t channel);
uint16_t adc_to_temp_x10(uint16_t raw_adc);

void uart_init_9600(void);
void uart_send_data_frame(uint16_t temp_x10, uint16_t aux, uint8_t limit_c, uint8_t alarm);

// Flags shared between ISR and main() MUST be declared volatile
static volatile bool flag_10ms = false;
static volatile bool flag_1s   = false;
static volatile uint8_t tick_count = 0;

// Timer0 reload for 10.00 ms at Fosc = 8 MHz (Fcy = 2 MHz):
// 2,000,000 * 0.010 s = 20,000 ticks -> 65536 - 20000 = 45536 = 0xB1E0
#define TMR0_HIGH_BYTE 0xB1
#define TMR0_LOW_BYTE  0xE0

static void timer0_init_10ms(void) {
    T0CON = 0x08;           // 16-bit, internal clock, no prescaler (1:1)
    TMR0H = TMR0_HIGH_BYTE; // Load TMR0H BEFORE TMR0L
    TMR0L = TMR0_LOW_BYTE;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    T0CONbits.TMR0ON  = 1;
}

// Interrupt Service Routine (flags only! Never put LCD/UART here)
// NOTE: If XC8 v3 rejects __interrupt(), change to: void __interrupt(high_priority) isr(void)
void __interrupt() isr(void) {
    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF) {
        TMR0H = TMR0_HIGH_BYTE;
        TMR0L = TMR0_LOW_BYTE;
        INTCONbits.TMR0IF = 0;

        flag_10ms = true;
        tick_count = tick_count + 1;
        if (tick_count >= 100) { // 100 * 10 ms = 1.000 s (REQ-01)
            tick_count = 0;
            flag_1s = true;
        }
    }
}

// Alarm logic with 1.0 C hysteresis to stop buzzer chatter (REQ-03)
static uint8_t alarm_update(uint8_t current_alarm, uint16_t temp_x10, uint8_t limit_c) {
    uint16_t limit_x10 = (uint16_t)limit_c * 10U;

    if (current_alarm == 0 && temp_x10 >= limit_x10) {
        return 1; // Trip ON at >= limit
    }
    if (current_alarm == 1 && (temp_x10 + 10U) <= limit_x10) {
        return 0; // Turn OFF only at 1.0 C below limit
    }
    return current_alarm;
}

// Refresh both lines of the 16x2 LCD without clearing (zero flicker)
static void display_update(uint16_t temp_x10, uint16_t aux, uint8_t limit_c, uint8_t alarm) {
    char row1[20];
    char row2[20];

    sprintf(row1, "T:%2u.%uC A:%4u  ",
            (unsigned int)(temp_x10 / 10),
            (unsigned int)(temp_x10 % 10),
            (unsigned int)aux);
    lcd_set_cursor(0, 0);
    lcd_print(row1);

    if (alarm == 1) {
        sprintf(row2, "Lim:%2uC ALARM!  ", (unsigned int)limit_c);
    } else {
        sprintf(row2, "Lim:%2uC OK      ", (unsigned int)limit_c);
    }
    lcd_set_cursor(1, 0);
    lcd_print(row2);
}

void main(void) {
    // 1. Initialize hardware peripherals
    lcd_init();                // Also sets PORTD outputs (LCD + Alarm LED + Buzzer)
    LED_HEART_TRIS = 0;        // Green heartbeat LED (RC0)
    LED_HEART_LAT  = 0;
    BTN_UP_TRIS    = 1;        // UP button (RB0)
    BTN_DN_TRIS    = 1;        // DOWN button (RB1)

    adc_init();
    uart_init_9600();
    timer0_init_10ms();

    // 2. Enable interrupts
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    // 3. System state
    uint8_t  limit_c  = 30;    // Default alarm limit: 30 C
    uint16_t temp_x10 = 250;   // Initial value before first 1 s sample
    uint16_t aux_val  = 0;
    uint8_t  alarm    = 0;

    // Button debounce counters (3 consecutive 10 ms lows = 30 ms press)
    uint8_t up_count = 0;
    uint8_t dn_count = 0;
    bool up_done = false;
    bool dn_done = false;

    display_update(temp_x10, aux_val, limit_c, alarm);

    // 4. Main non-blocking loop
    while (1) {
        CLRWDT(); // Service Watchdog ONLY in main() (REQ-07)

        // --- Every 10 ms: poll UP & DOWN buttons (REQ-04) ---
        if (flag_10ms) {
            flag_10ms = false;

            // WDT Test Hook (REQ-07): uncomment ONLY during Proteus T-07 test
            // if (BTN_UP_PIN == 0 && BTN_DN_PIN == 0) { while (1); }

            if (BTN_UP_PIN == 0) {
                if (up_count < 3) up_count++;
                if (up_count == 3 && !up_done) {
                    up_done = true;
                    if (limit_c < LIMIT_MAX_C) limit_c++;
                    alarm = alarm_update(alarm, temp_x10, limit_c);
                    LED_ALARM_LAT = alarm;
                    BUZZER_LAT    = alarm;
                    display_update(temp_x10, aux_val, limit_c, alarm);
                }
            } else {
                up_count = 0;
                up_done  = false;
            }

            if (BTN_DN_PIN == 0) {
                if (dn_count < 3) dn_count++;
                if (dn_count == 3 && !dn_done) {
                    dn_done = true;
                    if (limit_c > LIMIT_MIN_C) limit_c--;
                    alarm = alarm_update(alarm, temp_x10, limit_c);
                    LED_ALARM_LAT = alarm;
                    BUZZER_LAT    = alarm;
                    display_update(temp_x10, aux_val, limit_c, alarm);
                }
            } else {
                dn_count = 0;
                dn_done  = false;
            }
        }

        // --- Every 1.000 s: sample sensors, update alarm/LCD, send UART ---
        if (flag_1s) {
            flag_1s = false;

            LED_HEART_LAT = !LED_HEART_LAT; // Toggle heartbeat LED

            uint16_t raw_temp = adc_read_avg8(0);
            temp_x10 = adc_to_temp_x10(raw_temp);
            aux_val  = adc_read_avg8(1);

            alarm = alarm_update(alarm, temp_x10, limit_c);
            LED_ALARM_LAT = alarm;
            BUZZER_LAT    = alarm;

            display_update(temp_x10, aux_val, limit_c, alarm);
            uart_send_data_frame(temp_x10, aux_val, limit_c, alarm);
        }
    }
}