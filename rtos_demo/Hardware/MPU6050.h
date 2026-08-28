#ifndef __MPU6050_H
#define __MPU6050_H

#include "stm32f10x.h"

uint8_t MPU6050_ReadReg(uint8_t reg);
void MPU6050_WriteReg(uint8_t reg, uint8_t data);
void MPU6050_Init(void);
void MPU6050_ReadRegs(
    uint8_t reg,
    uint8_t *data,
    uint8_t length);
void MPU6050_GetData(
    int16_t *Ax,
    int16_t *Ay,
    int16_t *Az);

#endif
