#include "hal_config.h"
#include <stdio.h>

void uart_init_9600(void) {
    // PIC18F4550 datasheet requires both TRISC6 and TRISC7 set to 1
    TRISCbits.TRISC6 = 1;
    TRISCbits.TRISC7 = 1;

    TXSTA = 0x24;         // TXEN=1 (TX ON), SYNC=0 (async), BRGH=1
    RCSTA = 0x80;         // SPEN=1 (serial port ON)
    BAUDCONbits.BRG16 = 1;

    // 8 MHz / (4 * (207 + 1)) = 9615.4 bps (+0.16% error from 9600)
    SPBRGH = 0;
    SPBRG  = 207;
}

static void uart_send_char(char c) {
    while (!PIR1bits.TXIF); // Wait for TX buffer to be empty
    TXREG = c;
}

static void uart_send_string(const char *text) {
    int i;
    for (i = 0; text[i] != '\0'; i++) {
        uart_send_char(text[i]);
    }
}

// Calculate XOR of every character between '$' and '*'
static uint8_t calc_xor_checksum(const char *payload) {
    uint8_t cs = 0;
    int i;
    for (i = 0; payload[i] != '\0'; i++) {
        cs = cs ^ (uint8_t)payload[i];
    }
    return cs;
}

// Send: $DATA,<temp>,<aux>,<limit>,<alarm>*<CS>\r\n (REQ-05)
void uart_send_data_frame(uint16_t temp_x10, uint16_t aux, uint8_t limit_c, uint8_t alarm) {
    char payload[40];
    char frame[50];
    uint8_t cs;

    unsigned int whole_part = temp_x10 / 10;
    unsigned int tenth_part = temp_x10 % 10;

    sprintf(payload, "DATA,%u.%u,%u,%u,%u",
            whole_part, tenth_part, (unsigned int)aux,
            (unsigned int)limit_c, (unsigned int)alarm);
    cs = calc_xor_checksum(payload);
    sprintf(frame, "$%s*%02X\r\n", payload, (unsigned int)cs);

    uart_send_string(frame);
}