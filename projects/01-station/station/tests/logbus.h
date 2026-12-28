#ifndef LOGBUS_H
#define LOGBUS_H
#include <stdbool.h>
#include <stdint.h>
bool I2C_Probe(uint8_t addr);
bool I2C_Write(uint8_t addr, const uint8_t *data, uint8_t len);
bool I2C_WriteRead(uint8_t addr, const uint8_t *w, uint8_t nw, uint8_t *r, uint8_t nr);
#endif
