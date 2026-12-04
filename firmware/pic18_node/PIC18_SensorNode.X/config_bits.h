#ifndef CONFIG_BITS_H
#define CONFIG_BITS_H

#include <xc.h>

// Clock: 8 MHz external crystal
#pragma config PLLDIV = 2       // Required pragma for 8 MHz input (PLL not used)
#pragma config CPUDIV = OSC1_PLL2
#pragma config FOSC   = HS      // High-Speed external crystal (8 MHz)
#pragma config FCMEN  = OFF
#pragma config IESO   = OFF

// Power and Watchdog Timer
#pragma config PWRT   = ON      // Short power-up delay for clean startup
#pragma config BOR    = ON      // Brown-out reset ON
#pragma config VREGEN = OFF     // Internal USB 3.3V regulator OFF
#pragma config WDT    = ON      // Watchdog Timer ENABLED (REQ-07)
#pragma config WDTPS  = 512     // ~4 ms * 512 = ~2.05 s timeout

// Pins and Programming
#pragma config PBADEN = OFF     // Make RB0..RB4 digital inputs on reset (for buttons!)
#pragma config MCLRE  = ON      // Pin 1 is MCLR hardware reset
#pragma config LVP    = OFF     // Low-voltage programming OFF
#pragma config DEBUG  = OFF

#endif