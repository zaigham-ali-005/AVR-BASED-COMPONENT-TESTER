#ifndef MEASURE_H_
#define MEASURE_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    COMP_NONE,
    COMP_RESISTOR,
    COMP_CAPACITOR,
    COMP_DIODE,
    COMP_LED,
    COMP_BJT_NPN,
    COMP_BJT_PNP,
    COMP_UNKNOWN
} ComponentType;

typedef struct {
    ComponentType type;
    uint8_t pin1;
    uint8_t pin2;
    uint8_t pin3;
    float value1; // e.g., resistance, capacitance, hFE, Vf
    float value2; // e.g., Vf, Vgs
} ComponentData;

void Measure_Init(void);
void Measure_Discharge(void);
bool Measure_Resistor(uint8_t pin_high, uint8_t pin_low, float *resistance);
bool Measure_Diode(uint8_t pin_high, uint8_t pin_low, float *vf);
bool Measure_Capacitor(uint8_t pin_high, uint8_t pin_low, float *capacitance);
uint16_t Measure_BJT_hFE_Delta(uint8_t base, uint8_t c_guess, uint8_t e_guess, bool is_pnp, bool strong_base);

#endif 
