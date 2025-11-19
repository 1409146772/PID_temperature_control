
#ifndef _MY_OLED_SHOW_H_
#define _MY_OLED_SHOW_H_

#include "stm32f10x.h"
#include "PID_Realize.h"

extern float setTmp ;       // 目标温度值
extern float curTmp ;              // 当前温度值
extern float SS;				// 目标湿度值
extern float SETSS;		// 目标湿度值

extern int page ;
extern char text[50];

extern uint16_t select_object;

 void oled_show(void);
#endif