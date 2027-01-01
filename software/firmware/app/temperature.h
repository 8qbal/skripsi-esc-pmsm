#ifndef TEMPERATURE_H
#define TEMPERATURE_H
#include <stdint.h>
float temp_mosfet(uint16_t raw);    /* derajat C */
float temp_motor(uint16_t raw);     /* NAN jika BOARD_TMOT_TYPE = TMOT_NONE */
#endif
