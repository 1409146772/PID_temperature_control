/*
 * 立创开发板软硬件资料与相关扩展板软硬件资料官网全部开源
 * 开发板官网：www.lckfb.com
 * 技术支持常驻论坛，任何技术问题欢迎随时交流学习
 * 立创论坛：https://oshwhub.com/forum
 * 关注bilibili账号：【立创开发板】，掌握我们的最新动态！
 * 不靠卖板赚钱，以培养中国工程师为己任
 * Change Logs:
 * Date           Author       Notes
 * 2024-03-29     LCKFB-LP    first version
 */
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

extern int TMP_PWM ;               // 加热温度的PWM值
extern realizePID rPID;               // PID参数

 void oled_show(void);
#endif