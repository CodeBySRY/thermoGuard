/*
 * checksum_test.c
 * Simple PC helper to calculate and verify ThermoGuard XOR checksums.
 * Compile: gcc tools/checksum_test.c -o checksum_test
 * Run:     ./checksum_test
 */

#include <stdio.h>
#include <stdint.h>

// Calculate XOR of every character in the payload (between '$' and '*')
uint8_t calc_xor(const char *payload) {
    uint8_t cs = 0;
    int i;

    for (i = 0; payload[i] != '\0'; i++) {
        cs = cs ^ (uint8_t)payload[i];
    }
    return cs;
}

// Print the complete NMEA-style frame with its 2-digit hex checksum
void print_frame(const char *payload) {
    uint8_t cs = calc_xor(payload);
    printf("$%s*%02X\n", payload, cs);
}

int main(void) {
    printf("=== ThermoGuard Standard Test Frames ===\n");

    // Core telemetry test frames (PIC18 -> ESP32)
    print_frame("DATA,27.5,512,30,0");   // Expected: *0B (normal)
    print_frame("DATA,31.0,512,30,1");   // Expected: *08 (alarm ON)

    // Stretch S1 command test frames (Week 2)
    print_frame("SET,35");               // Expected: *68
    print_frame("ACK,35");               // Expected: *63
    print_frame("SET,25");               // Expected: *69
    print_frame("ACK,25");               // Expected: *62

    return 0;
}