#include <avr/io.h>
#include "adc.h"

void ADC_Init(void) {
    // AVCC with external capacitor
    ADMUX = (1 << REFS0);
    // Prescaler = 128 for 125kHz ADC clock
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

uint16_t ADC_Read(uint8_t channel) {
    // channel is 0-7
    channel &= 0b00000111;
    ADMUX = (ADMUX & 0xF8) | channel;
    
    ADCSRA |= (1 << ADSC);
    
    while (ADCSRA & (1 << ADSC));
    
    return ADC;
}

uint16_t ADC_ReadAverage(uint8_t channel, uint8_t samples) {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < samples; i++) {
        sum += ADC_Read(channel);
    }
    return (uint16_t)(sum / samples);
}
