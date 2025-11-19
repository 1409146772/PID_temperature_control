#include "stm32f10x.h"                  // Device header
#include "MY_Key.h"
#include "my_oled_show.h"
#include "iic_ssd1306.h"
#define KEY_PRESSED				1
#define KEY_UNPRESSED			0

#define KEY_TIME_DOUBLE			200
#define KEY_TIME_LONG			2000
#define KEY_TIME_REPEAT			100

uint8_t Key_Flag[KEY_COUNT];

void key_scan(void)
{
	if(page==0)
	{
		if(select_object==0)//设置温度
		{
			if (Key_Check(KEY_1, KEY_SINGLE))
			{
				setTmp -= 0.1;
			}
			if (Key_Check(KEY_1, KEY_REPEAT))
			{
				setTmp -= 0.5;
			}
			if (Key_Check(KEY_2, KEY_SINGLE))
			{
				setTmp += 0.1;
			}
			if (Key_Check(KEY_2, KEY_REPEAT))
			{
				setTmp += 0.5;
			}
		}
		else if(select_object==1)//设置湿度
		{
			if (Key_Check(KEY_1, KEY_SINGLE))
			{
				SETSS -= 0.1;
			}
			if (Key_Check(KEY_1, KEY_REPEAT))
			{
				SETSS -= 0.5;
			}
			if (Key_Check(KEY_2, KEY_SINGLE))
			{
				SETSS += 0.1;
			}
			if (Key_Check(KEY_2, KEY_REPEAT))
			{
				SETSS += 0.5;
			}
		}
		
		if (Key_Check(KEY_3, KEY_SINGLE))
		{
			select_object = !select_object;
		}
	}
	else if(page==1)
	{
		if (Key_Check(KEY_1, KEY_SINGLE))
		{
			if(select_object==1)
			{
				control_state=!control_state;
			}
			else if(select_object==0)
			{
				LED_switch=!LED_switch;
			}
			else if(select_object==2)
			{
				if(control_state==1)fan_switch=!fan_switch;
			}
			else if(select_object==3)
			{
				if(control_state==1)humidifier_switch=!humidifier_switch;
			}
		}
		if (Key_Check(KEY_3, KEY_SINGLE))
		{
			select_object ++;
			if(select_object>3)select_object=0;
		}
	}

	if (Key_Check(KEY_4, KEY_SINGLE))
	{
		page++;
		OLED_CLS();                            // 清屏操作
		select_object = 0;
		if(page>2)page=0;
	}
}


void Key_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_11 | GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

}

uint8_t Key_GetState(uint8_t n)
{
	if (n == KEY_1)
	{
		if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15) == 1)
		{
			return KEY_PRESSED;
		}
	}
	else if (n == KEY_2)
	{
		if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 1)
		{
			return KEY_PRESSED;
		}
	}
	else if (n == KEY_3)
	{
		if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_11) == 1)
		{
			return KEY_PRESSED;
		}
	}
	else if (n == KEY_4)
	{
		if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_12) == 1)
		{
			return KEY_PRESSED;
		}
	}
	return KEY_UNPRESSED;
}

uint8_t Key_Check(uint8_t n, uint8_t Flag)
{
	if (Key_Flag[n] & Flag)
	{
		if (Flag != KEY_HOLD)
		{
			Key_Flag[n] &= ~Flag;
		}
		return 1;
	}
	return 0;
}

void Key_Tick(void)
{
	static uint8_t Count, i;
	static uint8_t CurrState[KEY_COUNT], PrevState[KEY_COUNT];
	static uint8_t S[KEY_COUNT];
	static uint16_t Time[KEY_COUNT];
	
	for (i = 0; i < KEY_COUNT; i ++)
	{
		if (Time[i] > 0)
		{
			Time[i] --;
		}
	}
	
	Count ++;
	if (Count >= 20)
	{
		Count = 0;
		
		for (i = 0; i < KEY_COUNT; i ++)
		{
			PrevState[i] = CurrState[i];
			CurrState[i] = Key_GetState(i);
			
			if (CurrState[i] == KEY_PRESSED)
			{
				Key_Flag[i] |= KEY_HOLD;
			}
			else
			{
				Key_Flag[i] &= ~KEY_HOLD;
			}
			
			if (CurrState[i] == KEY_PRESSED && PrevState[i] == KEY_UNPRESSED)
			{
				Key_Flag[i] |= KEY_DOWN;
			}
			
			if (CurrState[i] == KEY_UNPRESSED && PrevState[i] == KEY_PRESSED)
			{
				Key_Flag[i] |= KEY_UP;
			}
			
			if (S[i] == 0)
			{
				if (CurrState[i] == KEY_PRESSED)
				{
					Time[i] = KEY_TIME_LONG;
					S[i] = 1;
				}
			}
			else if (S[i] == 1)
			{
				if (CurrState[i] == KEY_UNPRESSED)
				{
					Time[i] = KEY_TIME_DOUBLE;
					S[i] = 2;
				}
				else if (Time[i] == 0)
				{
					Time[i] = KEY_TIME_REPEAT;
					Key_Flag[i] |= KEY_LONG;
					S[i] = 4;
				}
			}
			else if (S[i] == 2)
			{
				if (CurrState[i] == KEY_PRESSED)
				{
					Key_Flag[i] |= KEY_DOUBLE;
					S[i] = 3;
				}
				else if (Time[i] == 0)
				{
					Key_Flag[i] |= KEY_SINGLE;
					S[i] = 0;
				}
			}
			else if (S[i] == 3)
			{
				if (CurrState[i] == KEY_UNPRESSED)
				{
					S[i] = 0;
				}
			}
			else if (S[i] == 4)
			{
				if (CurrState[i] == KEY_UNPRESSED)
				{
					S[i] = 0;
				}
				else if (Time[i] == 0)
				{
					Time[i] = KEY_TIME_REPEAT;
					Key_Flag[i] |= KEY_REPEAT;
					S[i] = 4;
				}
			}
		}
	}
}
