#ifndef RGB_HSPWM_H
#define RGB_HSPWM_H

#include <xc.h>
#include <stdint.h>

// Match your MCC master period setting
// MPER = FOSC/2 / Freq = 90,000,000 / 20,000 = 4500
#define RGB_PWM_PERIOD    4500U

void RGB_HSPWM_Init(void);
void RGB_HSPWM_SetDutyRaw(uint16_t red, uint16_t green, uint16_t blue);
void RGB_HSPWM_SetColor(uint8_t r, uint8_t g, uint8_t b);
void RGB_HSPWM_SetColorGamma(uint8_t r, uint8_t g, uint8_t b);

#endif