#ifndef __SIIC_H
#define __SIIC_H

#include "stm32f10x.h"

void SoftI2C_Init(void);
void SoftI2C_Start(void);
void SoftI2C_Stop(void);
uint8_t SoftI2C_SendByte(uint8_t byte);
uint8_t SoftI2C_ReceiveByte(void);

void SoftI2C_SendAck(void);
void SoftI2C_SendNack(void);
#endif
