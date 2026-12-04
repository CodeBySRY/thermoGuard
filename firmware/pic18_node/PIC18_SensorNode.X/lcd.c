#include "hal_config.h"

// Send lower 4 bits of 'n' to LCD pins D4..D7
static void lcd_send_4bits(uint8_t n) {
    LCD_D4 = (n >> 0) & 1;
    LCD_D5 = (n >> 1) & 1;
    LCD_D6 = (n >> 2) & 1;
    LCD_D7 = (n >> 3) & 1;

    // Pulse Enable (EN) so the LCD latches the 4 bits
    LCD_EN = 1;
    __delay_us(2);
    LCD_EN = 0;
    __delay_us(50);
}

// Send 1 full byte: rs = 0 (command), rs = 1 (character)
static void lcd_send_byte(uint8_t byte_val, uint8_t rs) {
    LCD_RS = rs;
    lcd_send_4bits(byte_val >> 4);   // Upper 4 bits first
    lcd_send_4bits(byte_val & 0x0F); // Lower 4 bits second
}

void lcd_init(void) {
    // All PORTD pins are outputs: LCD (RD0,RD1,RD4..7) + Alarm LED (RD2) + Buzzer (RD3)
    TRISD = 0x00;
    LATD  = 0x00;

    __delay_ms(50);        // Wait for LCD power-up
    LCD_RS = 0;

    // Standard HD44780 reset sequence into 4-bit mode
    lcd_send_4bits(0x03); __delay_ms(5);
    lcd_send_4bits(0x03); __delay_us(150);
    lcd_send_4bits(0x03); __delay_us(150);
    lcd_send_4bits(0x02); __delay_us(150);

    lcd_send_byte(0x28, 0); // 4-bit mode, 2 lines, 5x8 font
    lcd_send_byte(0x0C, 0); // Display ON, cursor OFF
    lcd_send_byte(0x06, 0); // Auto-move cursor right
    lcd_send_byte(0x01, 0); // Clear screen
    __delay_ms(2);          // Clear needs ~2 ms
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t address;
    if (row == 0) {
        address = 0x80 + col; // Line 1
    } else {
        address = 0xC0 + col; // Line 2
    }
    lcd_send_byte(address, 0);
}

void lcd_print(const char *text) {
    int i;
    for (i = 0; text[i] != '\0'; i++) {
        lcd_send_byte((uint8_t)text[i], 1);
    }
}