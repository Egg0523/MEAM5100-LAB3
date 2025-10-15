/* Problem 3.1.2 - ADC Subroutines
 * Author: Qihan Shan
 * General-purpose ADC reading subroutines for ATmega32U4
 * Two core functions: adc_init() and adc_read()
 * Optional: adc_read_channel() for efficient multiplexing
 */
#include "MEAM_general.h"

// Function prototypes
void adc_init(uint8_t channel);
uint16_t adc_read(void);
uint16_t adc_read_channel(uint8_t channel);

int main(void) {
    // Example usage
    _disableJTAG();
    
    // Configure pin as input (required before ADC)
    clear(DDRF, 0);  // PF0 as input for ADC0
    
    // Initialize ADC for channel 0
    adc_init(0);
    
    while(1) {
        // Read the configured ADC channel
        uint16_t value = adc_read();  // Returns 0-1023
        
        // Process value here...
        
        _delay_ms(100);
    }
    
    return 0;
}

// ADC Subroutine 1: Setup arbitrary ADC port
void adc_init(uint8_t channel) {
    // Set reference voltage to AVCC
    set(ADMUX, REFS0);
    clear(ADMUX, REFS1);
    
    // Select ADC channel (MUX4:0 bits)
    ADMUX = (ADMUX & 0xE0) | (channel & 0x1F);
    
    // Enable ADC
    set(ADCSRA, ADEN);
    
    // Set prescaler to 128 for 125kHz ADC clock (optimal 50-200kHz range)
    set(ADCSRA, ADPS2);
    set(ADCSRA, ADPS1);
    set(ADCSRA, ADPS0);
    
    // Disable auto-trigger and interrupts
    clear(ADCSRA, ADATE);
    clear(ADCSRA, ADIE);
    
    // Handle MUX5 bit for channels 8-15
    if (channel > 7) {
        set(ADCSRB, MUX5);
    } else {
        clear(ADCSRB, MUX5);
    }
    
    // Perform dummy conversion to initialize ADC
    set(ADCSRA, ADSC);
    while (ADCSRA & (1 << ADSC));
}

// ADC Subroutine 2: Read the setup ADC port
uint16_t adc_read(void) {
    // Start ADC conversion
    set(ADCSRA, ADSC);
    
    // Wait for conversion to complete
    while (ADCSRA & (1 << ADSC));
    
    // Return 10-bit result
    return ADC;
}

// Optional: Efficient multiplexed reading of multiple ADC ports
uint16_t adc_read_channel(uint8_t channel) {
    // Select new ADC channel
    ADMUX = (ADMUX & 0xE0) | (channel & 0x1F);
    
    // Handle MUX5 bit for extended channels
    if (channel > 7) {
        set(ADCSRB, MUX5);
    } else {
        clear(ADCSRB, MUX5);
    }
    
    // Small delay to allow voltage to settle after channel switch
    _delay_us(10);
    
    // Perform conversion and return
    return adc_read();
}
