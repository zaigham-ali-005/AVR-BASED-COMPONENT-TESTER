#include <stdio.h>
#include <string.h>
#include "tester.h"
#include "lcd_i2c.h"
#include "pin_config.h"

void Tester_FormatFloat(float val, char *buf) {
    if (val >= 1000000.0) {
        uint32_t whole = (uint32_t)(val / 1000000.0);
        uint32_t frac = (uint32_t)((val / 1000000.0 - whole) * 100);
        sprintf(buf, "%lu.%02luM", whole, frac);
    } else if (val >= 1000.0) {
        uint32_t whole = (uint32_t)(val / 1000.0);
        uint32_t frac = (uint32_t)((val / 1000.0 - whole) * 100);
        sprintf(buf, "%lu.%02luk", whole, frac);
    } else {
        uint32_t whole = (uint32_t)val;
        uint32_t frac = (uint32_t)((val - whole) * 10);
        sprintf(buf, "%lu.%01lu", whole, frac);
    }
}

void Tester_FormatCapacitance(float val, char *buf) {
    if (val >= 0.001) { // >= 1mF
        uint32_t whole = (uint32_t)(val * 1000.0);
        uint32_t frac = (uint32_t)((val * 1000.0 - whole) * 100);
        sprintf(buf, "%lu.%02lumF", whole, frac);
    } else if (val >= 0.000001) { // >= 1uF
        uint32_t whole = (uint32_t)(val * 1000000.0);
        uint32_t frac = (uint32_t)((val * 1000000.0 - whole) * 100);
        sprintf(buf, "%lu.%02luuF", whole, frac);
    } else if (val >= 0.000000001) { // >= 1nF
        uint32_t whole = (uint32_t)(val * 1000000000.0);
        uint32_t frac = (uint32_t)((val * 1000000000.0 - whole) * 100);
        sprintf(buf, "%lu.%02lunF", whole, frac);
    } else {
        uint32_t whole = (uint32_t)(val * 1000000000000.0);
        sprintf(buf, "%lupF", whole);
    }
}

void Tester_PrintComponent(ComponentData *comp) {
    LCD_Clear();
    char line1[17] = {0};
    char line2[17] = {0};
    char val_str[10];

    if (comp->type == COMP_NONE || comp->type == COMP_UNKNOWN) {
        LCD_SetCursor(0, 0);
        LCD_String("No component, or");
        LCD_SetCursor(1, 0);
        LCD_String("unknown part");
        return;
    }

    if (comp->type == COMP_RESISTOR) {
        Tester_FormatFloat(comp->value1, val_str);
        sprintf(line1, "Resistor");
        sprintf(line2, "%d-%d: %s ohm", comp->pin1+1, comp->pin2+1, val_str);
    } else if (comp->type == COMP_DIODE) {
        sprintf(line1, "Diode %d->|-%d", comp->pin1+1, comp->pin2+1);
        uint32_t whole = (uint32_t)comp->value1;
        uint32_t frac = (uint32_t)((comp->value1 - whole) * 100);
        sprintf(line2, "Vf: %lu.%02luV", whole, frac);
    } else if (comp->type == COMP_LED) {
        sprintf(line1, "LED   %d->|-%d", comp->pin1+1, comp->pin2+1);
        uint32_t whole = (uint32_t)comp->value1;
        uint32_t frac = (uint32_t)((comp->value1 - whole) * 100);
        sprintf(line2, "Vf: %lu.%02luV", whole, frac);
    } else if (comp->type == COMP_BJT_NPN) {
        sprintf(line1, "BJT NPN");
        sprintf(line2, "B:%d C:%d E:%d", comp->pin1+1, comp->pin2+1, comp->pin3+1);
    } else if (comp->type == COMP_BJT_PNP) {
        sprintf(line1, "BJT PNP");
        sprintf(line2, "B:%d C:%d E:%d", comp->pin1+1, comp->pin2+1, comp->pin3+1);
    } else if (comp->type == COMP_CAPACITOR) {
        Tester_FormatCapacitance(comp->value1, val_str);
        sprintf(line1, "Capacitor");
        sprintf(line2, "%d||%d: %s", comp->pin1+1, comp->pin2+1, val_str);
    }

    LCD_SetCursor(0, 0);
    LCD_String(line1);
    LCD_SetCursor(1, 0);
    LCD_String(line2);
}

void Tester_Run(void) {
    ComponentData comp;
    comp.type = COMP_NONE;
    
    LCD_Clear();
    LCD_SetCursor(0, 0);
    LCD_String("Testing...");
    
    Measure_Discharge();
    
    uint8_t pairs[6][2] = {
        {0, 1}, {1, 0},
        {1, 2}, {2, 1},
        {0, 2}, {2, 0}
    };
    
    float res = 0.0;
    float vf = 0.0;
    
    // Check for Transistors (BJT)
    uint8_t diode_map[3][3] = {0};
    int diode_count = 0;
    for (int i=0; i<3; i++) {
        for (int j=0; j<3; j++) {
            if (i!=j && Measure_Diode(i, j, &vf)) {
                diode_map[i][j] = 1;
                diode_count++;
            }
        }
    }
    
    if (diode_count >= 2) {
        int best_delta = 0;
        comp.type = COMP_NONE;
        
        for (int base = 0; base < 3; base++) {
            int pinA = (base + 1) % 3;
            int pinB = (base + 2) % 3;
            
            // NPN Test 1
            uint16_t d1 = Measure_BJT_hFE_Delta(base, pinA, pinB, false, false);
            if (d1 > best_delta && d1 > 100) {
                best_delta = d1; comp.type = COMP_BJT_NPN;
                comp.pin1 = base; comp.pin2 = pinA; comp.pin3 = pinB;
            }
            // NPN Test 2
            uint16_t d2 = Measure_BJT_hFE_Delta(base, pinB, pinA, false, false);
            if (d2 > best_delta && d2 > 100) {
                best_delta = d2; comp.type = COMP_BJT_NPN;
                comp.pin1 = base; comp.pin2 = pinB; comp.pin3 = pinA;
            }
            
            // PNP Test 1
            uint16_t d3 = Measure_BJT_hFE_Delta(base, pinA, pinB, true, false);
            if (d3 > best_delta && d3 > 100) {
                best_delta = d3; comp.type = COMP_BJT_PNP;
                comp.pin1 = base; comp.pin2 = pinA; comp.pin3 = pinB;
            }
            // PNP Test 2
            uint16_t d4 = Measure_BJT_hFE_Delta(base, pinB, pinA, true, false);
            if (d4 > best_delta && d4 > 100) {
                best_delta = d4; comp.type = COMP_BJT_PNP;
                comp.pin1 = base; comp.pin2 = pinB; comp.pin3 = pinA;
            }
        
        // PASS 2: Strong Base Drive (680 ohm)
        if (comp.type == COMP_NONE) {
            for (int base = 0; base < 3; base++) {
                int pinA = (base + 1) % 3;
                int pinB = (base + 2) % 3;
                
                // NPN Test 1
                uint16_t d1 = Measure_BJT_hFE_Delta(base, pinA, pinB, false, true);
                if (d1 > best_delta && d1 > 100) {
                    best_delta = d1; comp.type = COMP_BJT_NPN;
                    comp.pin1 = base; comp.pin2 = pinA; comp.pin3 = pinB;
                }
                // NPN Test 2
                uint16_t d2 = Measure_BJT_hFE_Delta(base, pinB, pinA, false, true);
                if (d2 > best_delta && d2 > 100) {
                    best_delta = d2; comp.type = COMP_BJT_NPN;
                    comp.pin1 = base; comp.pin2 = pinB; comp.pin3 = pinA;
                }
                
                // PNP Test 1
                uint16_t d3 = Measure_BJT_hFE_Delta(base, pinA, pinB, true, true);
                if (d3 > best_delta && d3 > 100) {
                    best_delta = d3; comp.type = COMP_BJT_PNP;
                    comp.pin1 = base; comp.pin2 = pinA; comp.pin3 = pinB;
                }
                // PNP Test 2
                uint16_t d4 = Measure_BJT_hFE_Delta(base, pinB, pinA, true, true);
                if (d4 > best_delta && d4 > 100) {
                    best_delta = d4; comp.type = COMP_BJT_PNP;
                    comp.pin1 = base; comp.pin2 = pinB; comp.pin3 = pinA;
                }
            }
        }
        }
        
        if (comp.type == COMP_BJT_NPN || comp.type == COMP_BJT_PNP) {
            Tester_PrintComponent(&comp);
            return;
        }
    }
    
    // Check for Diodes / LEDs
    for (int i = 0; i < 6; i++) {
        if (Measure_Diode(pairs[i][0], pairs[i][1], &vf)) {
            
            // If it also drops voltage in reverse, it might be a resistor.
            // A resistor is linear, so its voltage drop must be perfectly symmetrical.
            // An LED with reverse leakage/breakdown is highly asymmetrical.
            float vf_rev = 0.0;
            if (Measure_Diode(pairs[i][1], pairs[i][0], &vf_rev)) {
                float diff = vf - vf_rev;
                if (diff < 0) diff = -diff;
                
                // If the forward and reverse voltages are very similar, it's a resistor.
                if (diff < 0.3) {
                    continue;
                }
            }
            
            if (vf > 1.5) {
                comp.type = COMP_LED;
            } else {
                comp.type = COMP_DIODE;
            }
            comp.pin1 = pairs[i][0];
            comp.pin2 = pairs[i][1];
            comp.value1 = vf;
            
            Tester_PrintComponent(&comp);
            return;
        }
    }
    
    // Check for Resistors
    for (int i = 0; i < 6; i += 2) { // Only check one direction
        if (Measure_Resistor(pairs[i][0], pairs[i][1], &res)) {
            comp.type = COMP_RESISTOR;
            comp.pin1 = pairs[i][0];
            comp.pin2 = pairs[i][1];
            comp.value1 = res;
            
            Tester_PrintComponent(&comp);
            return;
        }
    }
    
    // Check for Capacitors
    float cap = 0.0;
    for (int i = 0; i < 6; i += 2) {
        if (Measure_Capacitor(pairs[i][0], pairs[i][1], &cap)) {
            comp.type = COMP_CAPACITOR;
            comp.pin1 = pairs[i][0];
            comp.pin2 = pairs[i][1];
            comp.value1 = cap;
            
            Tester_PrintComponent(&comp);
            return;
        }
    }
    
    Tester_PrintComponent(&comp);
}
