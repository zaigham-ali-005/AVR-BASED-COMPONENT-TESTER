#ifndef LCD_I2C_H_
#define LCD_I2C_H_

#include <stdint.h>

#define LCD_ADDR 0x27

void LCD_Init(void);
void LCD_Command(uint8_t cmd);
void LCD_Char(char data);
void LCD_String(char *str);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);

#endif
