/* Problem 3.1.3 - Waldo Input Sensing with 2 Potentiometers (FIXED)
 * Author: Qihan Shan
 * 
 * Reads 2 analog position sensors and displays values via USB serial
 * 
 * IMPORTANT: ItsyBitsy 32U4 Pin Mapping:
 * A0 (Physical pin) = ADC7 (PF7)
 * A1 (Physical pin) = ADC6 (PF6)
 */

 #include "MEAM_general.h"
 #include "m_usb.h"
 
 // ADC channels - CORRECTED MAPPING FOR ITSYBITSY
 #define SENSOR1_CHANNEL  7  // A0 = ADC7 (PF7) - Joint 1
 #define SENSOR2_CHANNEL  6  // A1 = ADC6 (PF6) - Joint 2
 
 // Function prototypes
 void init_sensors(void);
 void display_sensor_data(void);
 uint16_t adc_to_angle(uint16_t adc_value);
 void adc_init(uint8_t channel);
 uint16_t adc_read(void);
 uint16_t adc_read_channel(uint8_t channel);
 
 // Global variables to store sensor readings
 uint16_t sensor_values[2];
 
 int main(void) {
     _disableJTAG();  // Free up pins used by JTAG
     
     // Initialize USB serial
     m_usb_init();
     while(!m_usb_isconnected()) {}  // Wait for USB connection
     _delay_ms(10);  // Allow serial monitor to open
     
     // Initialize sensors
     init_sensors();
     
     // Print header
     m_usb_tx_string("\n\n=== Waldo Input Sensing System ===\n");
     m_usb_tx_string("2 Analog Position Sensors\n");
     m_usb_tx_string("A0 (ADC7) and A1 (ADC6)\n");
     m_usb_tx_string("Format: Joint# | ADC | Angle | Voltage\n");
     m_usb_tx_string("======================================\n\n");
     
     sei();  // Enable global interrupts (for USB)
     
      while(1) {
          // Read both sensors
          sensor_values[0] = adc_read_channel(SENSOR1_CHANNEL);
          sensor_values[1] = adc_read_channel(SENSOR2_CHANNEL);
          
          // Debug: Show raw ADC values first
          m_usb_tx_string("Raw ADC7: ");
          m_usb_tx_uint(sensor_values[0]);
          m_usb_tx_string(", ADC6: ");
          m_usb_tx_uint(sensor_values[1]);
          m_usb_tx_string("\n");
          
          // Display sensor data via serial
          display_sensor_data();
          
          _delay_ms(500);  // Slower for debugging
      }
     
     return 0;
 }
 
 void init_sensors(void) {
     // Configure ADC pins as inputs (disable digital input buffers)
     // PF7 = A0, PF6 = A1
     clear(DDRF, 7);  // PF7 = ADC7 = A0 (input)
     clear(DDRF, 6);  // PF6 = ADC6 = A1 (input)
     
     // Disable digital input buffers to reduce noise
     set(DIDR0, ADC7D);  // Disable digital input on ADC7
     set(DIDR0, ADC6D);  // Disable digital input on ADC6
     
     // Initialize ADC with first sensor channel
     adc_init(SENSOR1_CHANNEL);
     
      // Warm-up: discard first few readings
      uint8_t i;
      for(i = 0; i < 5; i++) {
          adc_read_channel(SENSOR1_CHANNEL);
          adc_read_channel(SENSOR2_CHANNEL);
          _delay_ms(10);
      }
 }
 
 void display_sensor_data(void) {
     uint8_t i;
     uint16_t adc, angle, voltage_mv;
     
     m_usb_tx_string("--- Sensor Readings ---\n");
     
     for(i = 0; i < 2; i++) {
         adc = sensor_values[i];
         angle = adc_to_angle(adc);
         voltage_mv = (uint16_t)((uint32_t)adc * 5000UL / 1023UL);
         
         // Display joint number
         m_usb_tx_string("Joint ");
         m_usb_tx_uint(i + 1);
         m_usb_tx_string(" | ADC: ");
         
         // Display ADC value (padded to 4 digits)
         if(adc < 1000) m_usb_tx_string(" ");
         if(adc < 100) m_usb_tx_string(" ");
         if(adc < 10) m_usb_tx_string(" ");
         m_usb_tx_uint(adc);
         
         m_usb_tx_string(" | Angle: ");
         
         // Display angle (padded to 3 digits)
         if(angle < 100) m_usb_tx_string(" ");
         if(angle < 10) m_usb_tx_string(" ");
         m_usb_tx_uint(angle);
         m_usb_tx_string("° | ");
         
         // Display voltage
         m_usb_tx_uint(voltage_mv / 1000);
         m_usb_tx_string(".");
         m_usb_tx_uint((voltage_mv % 1000) / 100);
         m_usb_tx_string("V\n");
     }
     
     m_usb_tx_string("\n");
 }
 
 // Convert ADC value (0-1023) to angle (0-180 degrees)
 uint16_t adc_to_angle(uint16_t adc_value) {
     // Linear mapping: 0-1023 -> 0-180 degrees
     return (uint16_t)((uint32_t)adc_value * 180UL / 1023UL);
 }
 
// ADC functions
void adc_init(uint8_t channel) {
    channel &= 0x1F;
    set(ADMUX, REFS0);
    clear(ADMUX, REFS1);
    clear(ADMUX, ADLAR);
    ADMUX = (ADMUX & 0xE0) | (channel & 0x1F);
    set(ADCSRA, ADEN);
    set(ADCSRA, ADPS2);
    set(ADCSRA, ADPS1);
    set(ADCSRA, ADPS0);
    clear(ADCSRA, ADATE);
    clear(ADCSRA, ADIE);
    
    if (channel > 7) {
        set(ADCSRB, MUX5);
    } else {
        clear(ADCSRB, MUX5);
    }
    
    clear(ADCSRB, ADTS2);
    clear(ADCSRB, ADTS1);
    clear(ADCSRB, ADTS0);
    
    set(ADCSRA, ADSC);
    while (ADCSRA & (1 << ADSC));
    (void)ADC;
}

uint16_t adc_read(void) {
    set(ADCSRA, ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

uint16_t adc_read_channel(uint8_t channel) {
    channel &= 0x1F;
    ADMUX = (ADMUX & 0xE0) | (channel & 0x1F);
    
    if (channel > 7) {
        set(ADCSRB, MUX5);
    } else {
        clear(ADCSRB, MUX5);
    }
    
    _delay_us(10);
    return adc_read();
}