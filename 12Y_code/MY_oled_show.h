
#ifndef _MY_OLED_SHOW_H_
#define _MY_OLED_SHOW_H_

#include "stm32f10x.h"
#include "PID_Realize.h"

extern float setTmp ;       // 目标温度值
extern float curTmp ;              // 当前温度值
extern float SS;				// 目标湿度值
extern float SETSS;		// 目标湿度值

extern char control_state;//0自动模式 1手动模式
extern char LED_switch;// 0关闭 1打开
extern char fan_switch;
extern char humidifier_switch;

extern int page ;
extern char text[50];

extern uint16_t select_object;

 void oled_show(void);
#endif