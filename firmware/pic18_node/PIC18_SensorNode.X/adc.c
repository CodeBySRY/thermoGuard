#include "hal_config.h"

void adc_init(void) {
    TRISAbits.TRISA0 = 1; // RA0 (AN0) = input for LM35
    TRISAbits.TRISA1 = 1; // RA1 (AN1) = input for 10k potentiometer

    // ADCON1: VDD/VSS reference; AN0 & AN1 analog, AN2..AN12 digital
    ADCON1 = 0x0D;

    // ADCON2: Right-justified, 8 TAD acquisition, Fosc/8 clock (TAD = 1 us)
    ADCON2 = 0xA1;

    // ADCON0: Channel 0 selected, ADC module ON
    ADCON0 = 0x01;
}

// Read one 10-bit sample (0..1023) from the chosen analog channel
static uint16_t adc_read_once(uint8_t channel) {
    ADCON0bits.CHS = channel;    // Select AN0 or AN1
    __delay_us(15);              // Let sample capacitor charge
    ADCON0bits.GO_nDONE = 1;     // Start conversion
    while (ADCON0bits.GO_nDONE); // Wait ~12 us for hardware to finish

    return ((uint16_t)ADRESH << 8) | ADRESL;
}

// Average 8 samples to smooth out sensor noise
uint16_t adc_read_avg8(uint8_t channel) {
    uint16_t total = 0;
    uint8_t i;
    for (i = 0; i < 8; i++) {
        total = total + adc_read_once(channel);
    }
    return total / 8;
}

// Convert LM35 ADC value to tenths of a degree C (275 = 27.5 C)
uint16_t adc_to_temp_x10(uint16_t raw_adc) {
    // LM35 = 10 mV per 1.0 C = 1 mV per 0.1 C.
    // So millivolts directly equals temp * 10 (no float math needed).
    uint32_t mv = ((uint32_t)raw_adc * 5000UL + 512UL) / 1024UL;
    return (uint16_t)mv;
}