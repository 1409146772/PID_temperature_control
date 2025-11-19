#ifndef _MY_pid_H_
#define _MY_pid_H_

#include "stm32f10x.h"
#include "PID_Realize.h"

typedef struct realizePID
{ 
  float P,I,D,I_limit, PWMLIMITE;
}realizePID;

  
typedef struct realizeError
{
  float Current_Error;  //当前误差
  float Last_Error;   //上次误差
	float Accu_Error;  //累计误差
}realizeError;

extern int TMP_PWM ;               // 加热温度的PWM值
extern int MAX_TMP_PWM;
extern realizePID rPID;               // PID参数
extern realizeError rError;           // 误差参数

extern uint8_t rxbuf[55];

void PidAndErrorInit(void);
float PID_Realize( realizeError *error, realizePID *pid);

//串口修改pid相关

extern uint8_t flag_rev_num;

void getPraVue(void);
float getNum(u8 rb[]);
void getPID(void);
#endif