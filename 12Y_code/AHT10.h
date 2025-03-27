/**
  ******************************************************************************
  * @file    AHT10.h
  * @author  12Y
	* @qq      1409146772
  * @version V1.0
  * @date    2016.10.4
  * @note    
  ******************************************************************************
  */
#ifndef __AHT10_H__
#define __AHT10_H__
void AHT10Reset(void);
void AHT10_GPIO_Init(void);
unsigned char AHT10_Read(void);
float Get_Temperature(void);
float Get_Humidity(void);
#endif
