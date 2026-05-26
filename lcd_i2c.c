#include "pin_config.h"
#include "i2c.h"
#include "lcd_i2c.h"

void LCD_Send(uint8_t data, uint8_t flags) {
    uint8_t data_u, data_l;
    uint8_t data_t[4];
    data_u = (data & 0xF0);
    data_l = ((data << 4) & 0xF0);
    
    // Enable bit = 0x04
    // Backlight = 0x08
    data_t[0] = data_u | flags | 0x0C; // en=1, rs=flags
    data_t[1] = data_u | flags | 0x08; // en=0, rs=flags
    data_t[2] = data_l | flags | 0x0C; // en=1, rs=flags
    data_t[3] = data_l | flags | 0x08; // en=0, rs=flags
    
    I2C_Start();
    I2C_Write(LCD_ADDR << 1);
    for (int i = 0; i < 4; i++) {
        I2C_Write(data_t[i]);
    }
    I2C_Stop();
}

void LCD_Command(uint8_t cmd) {
    LCD_Send(cmd, 0);
}

void LCD_Char(char data) {
    LCD_Send(data, 1);
}

void LCD_Write_Nibble(uint8_t data) {
    uint8_t data_t[2];
    data_t[0] = data | 0x0C; // en=1, rs=0, bl=1
    data_t[1] = data | 0x08; // en=0, rs=0, bl=1
    
    I2C_Start();
    I2C_Write(LCD_ADDR << 1);
    I2C_Write(data_t[0]);
    I2C_Write(data_t[1]);
    I2C_Stop();
}

void LCD_Init(void) {
    I2C_Init();
    _delay_ms(50); // wait for >40ms
    LCD_Write_Nibble(0x30);
    _delay_ms(5);  // wait for >4.1ms
    LCD_Write_Nibble(0x30);
    _delay_us(150); // wait for >100us
    LCD_Write_Nibble(0x30);
    _delay_ms(10);
    LCD_Write_Nibble(0x20); // 4bit mode
    _delay_ms(10);
    
    // display initialization
    LCD_Command(0x28); // Function set: 4-bit, 2 lines, 5x8 dots
    _delay_ms(1);
    LCD_Command(0x0C); // Display on, Cursor off, Blink off
    _delay_ms(1);
    LCD_Command(0x06); // Entry mode: increment cursor, no shift
    _delay_ms(1);
    LCD_Clear();
}

void LCD_Clear(void) {
    LCD_Command(0x01);
    _delay_ms(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t address;
    if (row == 0)
        address = 0x80;
    else
        address = 0xC0;
    address |= col;
    LCD_Command(address);
}

void LCD_String(char *str) {
    while (*str) {
        LCD_Char(*str++);
    }
}
