#include "pin_config.h"
#include "adc.h"
#include "measure.h"

void Measure_Init(void) {
    // test pins are inputs without pullups initially
    RL_DDR &= ~((1 << RL_1) | (1 << RL_2) | (1 << RL_3));
    RH_DDR &= ~((1 << RH_1) | (1 << RH_2) | (1 << RH_3));
    RL_PORT &= ~((1 << RL_1) | (1 << RL_2) | (1 << RL_3));
    RH_PORT &= ~((1 << RH_1) | (1 << RH_2) | (1 << RH_3));
    
    // Set ADC pins as inputs
    DDRC &= ~((1 << PC0) | (1 << PC1) | (1 << PC2));
    PORTC &= ~((1 << PC0) | (1 << PC1) | (1 << PC2));
}

void Measure_Discharge(void) {
    // Connect all ADC pins to ground through 680 ohm to discharge caps safely
    RL_PORT &= ~((1 << RL_1) | (1 << RL_2) | (1 << RL_3));
    RL_DDR |= ((1 << RL_1) | (1 << RL_2) | (1 << RL_3));
    _delay_ms(20);
    // Return to high-Z
    RL_DDR &= ~((1 << RL_1) | (1 << RL_2) | (1 << RL_3));
}

bool Measure_Resistor(uint8_t pin_high, uint8_t pin_low, float *resistance) {
    uint8_t rl_pins[3] = {RL_1, RL_2, RL_3};
    uint8_t rh_pins[3] = {RH_1, RH_2, RH_3};
    
    Measure_Init();
    
    // Apply 5V via 680 ohm to pin_high, GND via 680 ohm to pin_low
    RL_PORT |= (1 << rl_pins[pin_high]);
    RL_PORT &= ~(1 << rl_pins[pin_low]);
    RL_DDR |= (1 << rl_pins[pin_high]) | (1 << rl_pins[pin_low]);
    
    _delay_ms(5);
    uint16_t adc_high1 = ADC_ReadAverage(pin_high, 5);
    _delay_ms(5);
    uint16_t adc_high = ADC_ReadAverage(pin_high, 5);
    
    // If voltage is changing, it's a capacitor, not a resistor!
    if (adc_high > adc_high1 + 10 || adc_high1 > adc_high + 10) {
        Measure_Init();
        return false;
    }
    
    uint16_t adc_low = ADC_ReadAverage(pin_low, 5);
    
    if (adc_high > 1000 && adc_low < 20) {
        Measure_Init();
        return false; // Open circuit
    }
    
    float v_high = (adc_high * V_REF) / 1024.0;
    float v_low = (adc_low * V_REF) / 1024.0;
    float v_comp = v_high - v_low;
    
    if (v_low < 0.05) {
        // High resistance, use 47k
        Measure_Init();
        RH_PORT |= (1 << rh_pins[pin_high]);
        RH_PORT &= ~(1 << rh_pins[pin_low]);
        RH_DDR |= (1 << rh_pins[pin_high]) | (1 << rh_pins[pin_low]);
        _delay_ms(5);
        uint16_t adc_high1 = ADC_ReadAverage(pin_high, 5);
        _delay_ms(5);
        adc_high = ADC_ReadAverage(pin_high, 5);
        
        if (adc_high > adc_high1 + 10 || adc_high1 > adc_high + 10) {
            Measure_Init();
            return false;
        }
        
        adc_low = ADC_ReadAverage(pin_low, 5);
        
        v_high = (adc_high * V_REF) / 1024.0;
        v_low = (adc_low * V_REF) / 1024.0;
        v_comp = v_high - v_low;
        
        if (adc_high > 1000 && adc_low < 20) {
            Measure_Init();
            return false;
        }
        *resistance = (v_comp * R_H_VAL) / v_low;
    } else {
        // Use 680 ohm calculation
        *resistance = (v_comp * R_L_VAL) / v_low;
    }
    
    Measure_Init();
    return true;
}

bool Measure_Diode(uint8_t pin_high, uint8_t pin_low, float *vf) {
    uint8_t rl_pins[3] = {RL_1, RL_2, RL_3};
    uint8_t tp_pins[3] = {PC0, PC1, PC2};
    
    Measure_Init();
    
    // Set low pin directly to ground
    DDRC |= (1 << tp_pins[pin_low]);
    PORTC &= ~(1 << tp_pins[pin_low]);
    
    // Set high pin via 680 ohm to VCC
    RL_PORT |= (1 << rl_pins[pin_high]);
    RL_DDR |= (1 << rl_pins[pin_high]);
    
    _delay_ms(5);
    uint16_t adc_high1 = ADC_ReadAverage(pin_high, 5);
    _delay_ms(5);
    uint16_t adc_high = ADC_ReadAverage(pin_high, 5);
    
    // If voltage is changing, it's a capacitor
    if (adc_high > adc_high1 + 10 || adc_high1 > adc_high + 10) {
        Measure_Init();
        return false;
    }
    
    float voltage = (adc_high * V_REF) / 1024.0;
    
    Measure_Init();
    
    if (voltage > 0.1 && voltage < 4.5) { 
        *vf = voltage;
        return true;
    }
    return false;
}

bool Measure_Capacitor(uint8_t pin_high, uint8_t pin_low, float *capacitance) {
    uint8_t rh_pins[3] = {RH_1, RH_2, RH_3};
    uint8_t tp_pins[3] = {PC0, PC1, PC2};
    
    Measure_Discharge();
    Measure_Init();
    
    // Set low pin directly to ground
    DDRC |= (1 << tp_pins[pin_low]);
    PORTC &= ~(1 << tp_pins[pin_low]);
    
    // Setup Timer1 to normal mode
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    TIFR1 = (1 << TOV1); // clear flag
    
    // Charge via 47k resistor
    RH_PORT |= (1 << rh_pins[pin_high]);
    RH_DDR |= (1 << rh_pins[pin_high]);
    
    // Start timer with prescaler 8 -> 2MHz tick (0.5us per tick)
    TCCR1B = (1 << CS11); 
    
    uint16_t adc_val = 0;
    uint16_t overflows = 0;
    
    // Charge until ~50% VCC (ADC = 512)
    while(1) {
        adc_val = ADC_Read(pin_high);
        if (adc_val >= 512) break;
        
        if (TIFR1 & (1 << TOV1)) {
            TIFR1 = (1 << TOV1);
            overflows++;
            if (overflows > 100) { // Timeout after ~3.2 seconds
                Measure_Discharge();
                Measure_Init();
                return false; 
            }
        }
    }
    
    // Stop timer
    TCCR1B = 0;
    uint32_t ticks = ((uint32_t)overflows * 65536) + TCNT1;
    
    Measure_Discharge();
    Measure_Init();
    
    // If it charged instantly (less than 250us), it's likely an open circuit, noise, or < 5nF cap
    if (ticks < 500) return false;
    
    // time_s = ticks / 2000000.0
    // C = t / (R * ln(2)) = t / (R * 0.693147)
    float time_s = (float)ticks / 2000000.0;
    *capacitance = time_s / (R_H_VAL * 0.693147);
    
    return true;
}

uint16_t Measure_BJT_hFE_Delta(uint8_t base, uint8_t c_guess, uint8_t e_guess, bool is_pnp, bool strong_base) {
    uint8_t rl_pins[3] = {RL_1, RL_2, RL_3};
    uint8_t rh_pins[3] = {RH_1, RH_2, RH_3};
    uint8_t tp_pins[3] = {PC0, PC1, PC2};
    
    Measure_Init();
    uint16_t adc_off, adc_on;
    
    if (!is_pnp) { // NPN
        // Emitter to GND
        DDRC |= (1 << tp_pins[e_guess]);
        PORTC &= ~(1 << tp_pins[e_guess]);
        
        // Collector via 680 to VCC
        RL_PORT |= (1 << rl_pins[c_guess]);
        RL_DDR |= (1 << rl_pins[c_guess]);
        
        // Base Turn OFF (to GND)
        if (strong_base) {
            RL_PORT &= ~(1 << rl_pins[base]);
            RL_DDR |= (1 << rl_pins[base]);
        } else {
            RH_PORT &= ~(1 << rh_pins[base]);
            RH_DDR |= (1 << rh_pins[base]);
        }
        
        _delay_ms(5);
        adc_off = ADC_ReadAverage(c_guess, 5);
        
        // Base Turn ON (to VCC)
        if (strong_base) {
            RL_PORT |= (1 << rl_pins[base]);
        } else {
            RH_PORT |= (1 << rh_pins[base]);
        }
        _delay_ms(5);
        adc_on = ADC_ReadAverage(c_guess, 5);
        
        Measure_Init();
        if (adc_off > adc_on) return (adc_off - adc_on);
        return 0;
    } else { // PNP
        // Emitter to VCC
        DDRC |= (1 << tp_pins[e_guess]);
        PORTC |= (1 << tp_pins[e_guess]);
        
        // Collector via 680 to GND
        RL_PORT &= ~(1 << rl_pins[c_guess]);
        RL_DDR |= (1 << rl_pins[c_guess]);
        
        // Base Turn OFF (to VCC)
        if (strong_base) {
            RL_PORT |= (1 << rl_pins[base]);
            RL_DDR |= (1 << rl_pins[base]);
        } else {
            RH_PORT |= (1 << rh_pins[base]);
            RH_DDR |= (1 << rh_pins[base]);
        }
        
        _delay_ms(5);
        adc_off = ADC_ReadAverage(c_guess, 5);
        
        // Base Turn ON (to GND)
        if (strong_base) {
            RL_PORT &= ~(1 << rl_pins[base]);
        } else {
            RH_PORT &= ~(1 << rh_pins[base]);
        }
        _delay_ms(5);
        adc_on = ADC_ReadAverage(c_guess, 5);
        
        Measure_Init();
        if (adc_on > adc_off) return (adc_on - adc_off);
        return 0;
    }
}
