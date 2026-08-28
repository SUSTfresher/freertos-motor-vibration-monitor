#include "stm32f10x.h"                  // Device header
#include "siic.h"

#define I2C_SCL_PORT    GPIOB
#define I2C_SCL_PIN     GPIO_Pin_10

#define I2C_SDA_PORT    GPIOB
#define I2C_SDA_PIN     GPIO_Pin_11

#define SCL_H()    GPIO_SetBits(I2C_SCL_PORT, I2C_SCL_PIN)
#define SCL_L()    GPIO_ResetBits(I2C_SCL_PORT, I2C_SCL_PIN)

#define SDA_H()    GPIO_SetBits(I2C_SDA_PORT, I2C_SDA_PIN)
#define SDA_L()    GPIO_ResetBits(I2C_SDA_PORT, I2C_SDA_PIN)

#define SDA_READ() GPIO_ReadInputDataBit(I2C_SDA_PORT, I2C_SDA_PIN)

static void SoftI2C_Delay(void)
{
    volatile uint32_t i;

    for (i = 0; i < 100; i++)
    {
    }
}


void SoftI2C_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	
	SCL_H();
	SDA_H();
}

void SoftI2C_Start(void)
{
	SDA_H();
	SCL_H();
	
	SoftI2C_Delay();
	SDA_L();

	SoftI2C_Delay();
	SCL_L();
	
}

void SoftI2C_Stop(void)
{
	SDA_L();
	SCL_H();
	
	SoftI2C_Delay();
	SDA_H();
}

uint8_t SoftI2C_SendByte(uint8_t byte)
{
	uint8_t i;
	uint8_t ack;
	for(i=0;i<8;i++)
	{
		if(byte & 0x80)
		{
			SDA_H();
		}
		else
		{
			SDA_L();
		}

		SoftI2C_Delay();

		SCL_H();
		SoftI2C_Delay();
		SCL_L();
		SoftI2C_Delay();
		byte <<= 1;
	}
	SDA_H();
	SoftI2C_Delay();
	SCL_H();
	SoftI2C_Delay();

	ack = SDA_READ();
	SCL_L();
	if(ack == Bit_RESET)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

uint8_t SoftI2C_ReceiveByte(void)
{
    uint8_t i;
    uint8_t byte = 0;

    SDA_H();

    for (i = 0; i < 8; i++)
    {
        byte <<= 1;

        SCL_H();
        SoftI2C_Delay();

        if (SDA_READ() == Bit_SET)
        {
            byte |= 0x01;
        }

        SCL_L();
        SoftI2C_Delay();
    }

    return byte;
}

void SoftI2C_SendAck(void)
{
    SDA_L();

    SCL_H();
    SoftI2C_Delay();

    SCL_L();
    SoftI2C_Delay();

    SDA_H();
}

void SoftI2C_SendNack(void)
{
    SDA_H();

    SCL_H();
    SoftI2C_Delay();

    SCL_L();
    SoftI2C_Delay();
}

