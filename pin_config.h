#ifndef PIN_CONFIG_H_
#define PIN_CONFIG_H_

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>

// Resistor values
#define R_L_VAL 680.0
#define R_H_VAL 47000.0

// ADC Voltage Reference
#define V_REF 5.0

// Port configuration for Test Probes (TP1, TP2, TP3)
// 680 ohm resistors are connected to PORTB
#define RL_PORT PORTB
#define RL_DDR  DDRB
#define RL_1 PB0
#define RL_2 PB2
#define RL_3 PB4

// 47k ohm resistors are connected to PORTB
#define RH_PORT PORTB
#define RH_DDR  DDRB
#define RH_1 PB1
#define RH_2 PB3
#define RH_3 PB5

// ADC Channels
#define TP1_ADC 0
#define TP2_ADC 1
#define TP3_ADC 2

// Button pin
#define BTN_PORT PORTD
#define BTN_DDR  DDRD
#define BTN_PIN  PIND
#define BTN_BIT  PD2

#endif
