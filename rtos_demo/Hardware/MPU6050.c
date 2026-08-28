#include "stm32f10x.h"                  // Device header
#include "siic.h"
#include "MPU6050.h"

uint8_t MPU6050_ReadReg(uint8_t reg)
{
	uint8_t data;
	SoftI2C_Start();

	SoftI2C_SendByte(0x68 << 1);       // 写地址0xD0
	SoftI2C_SendByte(reg);             // 寄存器地址

	SoftI2C_Start();                   // 重复开始

	SoftI2C_SendByte((0x68 << 1) | 1); // 读地址0xD1
	data = SoftI2C_ReceiveByte();
	SoftI2C_SendNack();

	SoftI2C_Stop();
	return data;
}

void MPU6050_WriteReg(uint8_t reg, uint8_t data)
{
    SoftI2C_Start();

    SoftI2C_SendByte(0x68 << 1);  // 写地址0xD0
    SoftI2C_SendByte(reg);
    SoftI2C_SendByte(data);

    SoftI2C_Stop();
}

void MPU6050_Init(void)
{
    SoftI2C_Init();

    /*
     * PWR_MGMT_1寄存器是0x6B
     * 写入0x00：唤醒MPU6050
     */
    MPU6050_WriteReg(0x6B, 0x00);
}

void MPU6050_ReadRegs(
    uint8_t reg,
    uint8_t *data,
    uint8_t length)
{
    uint8_t i;

    SoftI2C_Start();

    SoftI2C_SendByte(0x68 << 1);        // 写地址
    SoftI2C_SendByte(reg);              // 起始寄存器地址

    SoftI2C_Start();                    // 重复开始

    SoftI2C_SendByte((0x68 << 1) | 1);  // 读地址

    for (i = 0; i < length; i++)
    {
        data[i] = SoftI2C_ReceiveByte();

        if (i < length - 1)
        {
            SoftI2C_SendAck();          // 还要继续读
        }
        else
        {
            SoftI2C_SendNack();         // 最后一个字节
        }
    }

    SoftI2C_Stop();
}

void MPU6050_GetData(
    int16_t *Ax,
    int16_t *Ay,
    int16_t *Az)
{
    uint8_t data[6];

    MPU6050_ReadRegs(0x3B, data, 6);

    *Ax = (int16_t)((data[0] << 8) | data[1]);
    *Ay = (int16_t)((data[2] << 8) | data[3]);
    *Az = (int16_t)((data[4] << 8) | data[5]);
}
