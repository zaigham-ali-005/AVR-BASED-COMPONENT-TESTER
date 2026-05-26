#include "pin_config.h"
#include <avr/interrupt.h>
#include "lcd_i2c.h"
#include "adc.h"
#include "tester.h"

void Button_Init(void) {
    BTN_DDR &= ~(1 << BTN_BIT); // Set as input
    BTN_PORT |= (1 << BTN_BIT); // Enable internal pull-up
}

int main(void)
{
    // Initialization
    Button_Init();
    ADC_Init();
    LCD_Init();
    
    while (1) 
    {
        // Home Screen
        LCD_Clear();
        LCD_SetCursor(0, 0);
        LCD_String("Component Tester");
        LCD_SetCursor(1, 0);
        LCD_String("Press Button...");
        
        // Wait for button press
        while (BTN_PIN & (1 << BTN_BIT)); // wait while pin is HIGH (unpressed)
        _delay_ms(50); // Debounce
        while (!(BTN_PIN & (1 << BTN_BIT))); // Wait for release
        _delay_ms(50);
        
        // Run the test
        Tester_Run();
        
        // Wait for button press to RETURN to home screen
        while (BTN_PIN & (1 << BTN_BIT));
        _delay_ms(50); // Debounce
        while (!(BTN_PIN & (1 << BTN_BIT))); // Wait for release
        _delay_ms(50);
    }
}
