#ifndef HAL_CONFIG_H
#define HAL_CONFIG_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

// Crystal frequency for XC8 __delay_us() and __delay_ms()
#define _XTAL_FREQ 8000000UL

// Status LEDs and Buzzer (write to LATx to avoid pin glitches)
#define LED_HEART_LAT   LATCbits.LATC0
#define LED_HEART_TRIS  TRISCbits.TRISC0
#define LED_ALARM_LAT   LATDbits.LATD2
#define LED_ALARM_TRIS  TRISDbits.TRISD2
#define BUZZER_LAT      LATDbits.LATD3
#define BUZZER_TRIS     TRISDbits.TRISD3

// Push Buttons (active-LOW: 0 = pressed, 1 = released)
#define BTN_UP_PIN      PORTBbits.RB0
#define BTN_UP_TRIS     TRISBbits.TRISB0
#define BTN_DN_PIN      PORTBbits.RB1
#define BTN_DN_TRIS     TRISBbits.TRISB1

// 16x2 LCD pins on PORTD (4-bit mode)
#define LCD_RS          LATDbits.LATD0
#define LCD_EN          LATDbits.LATD1
#define LCD_D4          LATDbits.LATD4
#define LCD_D5          LATDbits.LATD5
#define LCD_D6          LATDbits.LATD6
#define LCD_D7          LATDbits.LATD7

// Allowed alarm limits in whole degrees C (REQ-04)
#define LIMIT_MIN_C     10
#define LIMIT_MAX_C     80

#endif