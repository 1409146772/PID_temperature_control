#include "stm32f10x.h"                  // Device header
#include "MY_Key.h"
#include "my_oled_show.h"
#include "iic_ssd1306.h"

// 按键状态定义
#define KEY_PRESSED				1       // 按键按下状态
#define KEY_UNPRESSED			0       // 按键释放状态

// 按键事件时间阈值定义（单位：毫秒）
#define KEY_TIME_DOUBLE			200     // 双击检测时间间隔
#define KEY_TIME_LONG			2000    // 长按检测时间
#define KEY_TIME_REPEAT			100     // 连续按检测时间

// 按键标志数组，用于存储每个按键的状态标志
uint8_t Key_Flag[KEY_COUNT];

/**
 * @brief 按键扫描处理函数
 * @details 根据当前页面和选中对象处理不同按键的功能
 */
void key_scan(void)
{
	// 页面0：参数设置页面
	if(page==0)
	{
		// 选中对象0：温度设置
		if(select_object==0)
		{
			// 按键1单击：减少0.1度
			if (Key_Check(KEY_1, KEY_SINGLE))
			{
				setTmp -= 0.1;
			}
			// 按键1连续按：每次减少0.5度
			if (Key_Check(KEY_1, KEY_REPEAT))
			{
				setTmp -= 0.5;
			}
			// 按键2单击：增加0.1度
			if (Key_Check(KEY_2, KEY_SINGLE))
			{
				setTmp += 0.1;
			}
			// 按键2连续按：每次增加0.5度
			if (Key_Check(KEY_2, KEY_REPEAT))
			{
				setTmp += 0.5;
			}
		}
		// 选中对象1：湿度设置
		else if(select_object==1)
		{
			// 按键1单击：减少0.1%RH
			if (Key_Check(KEY_1, KEY_SINGLE))
			{
				SETSS -= 0.1;
			}
			// 按键1连续按：每次减少0.5%RH
			if (Key_Check(KEY_1, KEY_REPEAT))
			{
				SETSS -= 0.5;
			}
			// 按键2单击：增加0.1%RH
			if (Key_Check(KEY_2, KEY_SINGLE))
			{
				SETSS += 0.1;
			}
			// 按键2连续按：每次增加0.5%RH
			if (Key_Check(KEY_2, KEY_REPEAT))
			{
				SETSS += 0.5;
			}
		}
		
		// 按键3单击：切换选中的设置对象（温度/湿度）
		if (Key_Check(KEY_3, KEY_SINGLE))
		{
			select_object = !select_object;
		}
	}
	// 页面1：设备控制页面
	else if(page==1)
	{
		// 按键1单击：根据选中的对象执行对应操作
		if (Key_Check(KEY_1, KEY_SINGLE))
		{
			// 选中对象1：切换控制模式（自动/手动）
			if(select_object==1)
			{
				control_state=!control_state;
			}
			// 选中对象0：切换LED状态
			else if(select_object==0)
			{
				LED_switch=!LED_switch;
			}
			// 选中对象2：在手动模式下切换风扇状态
			else if(select_object==2)
			{
				if(control_state==1)fan_switch=!fan_switch;
			}
			// 选中对象3：在手动模式下切换加湿器状态
			else if(select_object==3)
			{
				if(control_state==1)humidifier_switch=!humidifier_switch;
			}
		}
		// 按键3单击：切换选中的控制对象
		if (Key_Check(KEY_3, KEY_SINGLE))
		{
			select_object ++;
			if(select_object>3)select_object=0;
		}
	}

	// 按键4单击：切换页面
	if (Key_Check(KEY_4, KEY_SINGLE))
	{
		page++;
		OLED_CLS();                            // 清屏
		select_object = 0;
		if(page>2)page=0;
	}
}

/**
 * @brief 按键初始化函数
 * @details 配置按键所使用的GPIO引脚为输入模式
 */
void Key_Init(void)
{
	// 使能GPIOB时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	
	// 配置GPIO结构体
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// 按键1、3、4使用上拉输入模式（GPIOA的Pin8、Pin11、Pin12）
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_11 | GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// 按键2使用下拉输入模式（GPIOB的Pin8）
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/**
 * @brief 获取按键状态函数
 * @param n 按键编号
 * @return 按键状态（KEY_PRESSED 或 KEY_UNPRESSED）
 * @details 读取指定按键的当前电平状态
 */
uint8_t Key_GetState(uint8_t n)
{
	// 按键1：GPIOB Pin15
	if (n == KEY_1)
	{
		if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15) == 1)
		{
			return KEY_PRESSED;
		}
	}
	// 按键2：GPIOA Pin8
	else if (n == KEY_2)
	{
		if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_8) == 1)
		{
			return KEY_PRESSED;
		}
	}
	// 按键3：GPIOA Pin11
	else if (n == KEY_3)
	{
		if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_11) == 1)
		{
			return KEY_PRESSED;
		}
	}
	// 按键4：GPIOA Pin12
	else if (n == KEY_4)
	{
		if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_12) == 1)
		{
			return KEY_PRESSED;
		}
	}
	
	// 默认返回未按下状态
	return KEY_UNPRESSED;
}

/**
 * @brief 检查按键事件函数
 * @param n 按键编号
 * @param Flag 要检查的按键事件类型
 * @return 1-事件发生，0-事件未发生
 * @details 检查指定按键是否发生了特定类型的事件，并清除相应标志（除了KEY_HOLD）
 */
uint8_t Key_Check(uint8_t n, uint8_t Flag)
{
	// 检查按键标志中是否包含指定事件标志
	if (Key_Flag[n] & Flag)
	{
		// 对于非持续按下事件，检查后清除标志位
		if (Flag != KEY_HOLD)
		{
			Key_Flag[n] &= ~Flag;
		}
		return 1;  // 事件已发生
	}
	return 0;  // 事件未发生
}

/**
 * @brief 按键定时检测函数
 * @details 在定时器中断中周期性调用，用于检测各种按键事件
 * @note 此函数应以固定周期（如20ms）被调用
 */
void Key_Tick(void)
{
	// 计数器和循环变量
	static uint8_t Count, i;
	
	// 当前状态和之前状态数组
	static uint8_t CurrState[KEY_COUNT], PrevState[KEY_COUNT];
	
	// 状态机状态数组
	static uint8_t S[KEY_COUNT];
	
	// 时间计数数组
	static uint16_t Time[KEY_COUNT];
	
	// 递减所有按键的时间计数器
	for (i = 0; i < KEY_COUNT; i ++)
	{
		if (Time[i] > 0)
		{
			Time[i] --;
		}
	}
	
	// 每20次调用执行一次按键检测（假设Tick周期为1ms，则为20ms检测一次）
	Count ++;
	if (Count >= 20)
	{
		Count = 0;
		
		// 遍历所有按键
		for (i = 0; i < KEY_COUNT; i ++)
		{
			// 保存上一状态并获取当前状态
			PrevState[i] = CurrState[i];
			CurrState[i] = Key_GetState(i);
			
			// 根据当前状态设置持续按下标志
			if (CurrState[i] == KEY_PRESSED)
			{
				Key_Flag[i] |= KEY_HOLD;  // 设置持续按下标志
			}
			else
			{
				Key_Flag[i] &= ~KEY_HOLD; // 清除持续按下标志
			}
			
			// 检测按下沿（从释放到按下）
			if (CurrState[i] == KEY_PRESSED && PrevState[i] == KEY_UNPRESSED)
			{
				Key_Flag[i] |= KEY_DOWN;  // 设置按下标志
			}
			
			// 检测释放沿（从按下到释放）
			if (CurrState[i] == KEY_UNPRESSED && PrevState[i] == KEY_PRESSED)
			{
				Key_Flag[i] |= KEY_UP;    // 设置释放标志
			}
			
			// 状态机处理不同按键事件
			// 状态0：空闲状态
			if (S[i] == 0)
			{
				if (CurrState[i] == KEY_PRESSED)
				{
					Time[i] = KEY_TIME_LONG;  // 设置长按检测时间
					S[i] = 1;                 // 转移到状态1
				}
			}
			// 状态1：按键按下状态
			else if (S[i] == 1)
			{
				// 按键释放，准备检测双击
				if (CurrState[i] == KEY_UNPRESSED)
				{
					Time[i] = KEY_TIME_DOUBLE; // 设置双击检测时间
					S[i] = 2;                  // 转移到状态2
				}
				// 按键持续按下超过长按时间
				else if (Time[i] == 0)
				{
					Time[i] = KEY_TIME_REPEAT; // 设置连续按检测时间
					Key_Flag[i] |= KEY_LONG;   // 设置长按标志
					S[i] = 4;                  // 转移到状态4
				}
			}
			// 状态2：等待双击状态
			else if (S[i] == 2)
			{
				// 在双击时间内再次按下
				if (CurrState[i] == KEY_PRESSED)
				{
					Key_Flag[i] |= KEY_DOUBLE; // 设置双击标志
					S[i] = 3;                  // 转移到状态3
				}
				// 双击时间超时，判定为单击
				else if (Time[i] == 0)
				{
					Key_Flag[i] |= KEY_SINGLE; // 设置单击标志
					S[i] = 0;                  // 回到状态0
				}
			}
			// 状态3：双击完成状态
			else if (S[i] == 3)
			{
				// 按键释放，回到空闲状态
				if (CurrState[i] == KEY_UNPRESSED)
				{
					S[i] = 0;
				}
			}
			// 状态4：长按/连续按状态
			else if (S[i] == 4)
			{
				// 按键释放，回到空闲状态
				if (CurrState[i] == KEY_UNPRESSED)
				{
					S[i] = 0;
				}
				// 按键持续按下且重复时间到
				else if (Time[i] == 0)
				{
					Time[i] = KEY_TIME_REPEAT;   // 重新设置重复时间
					Key_Flag[i] |= KEY_REPEAT;   // 设置重复按标志
					S[i] = 4;                    // 继续保持状态4
				}
			}
		}
	}
}