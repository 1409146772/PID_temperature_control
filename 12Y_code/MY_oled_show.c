#include "sysinc.h"
#include "my_oled_show.h"
#include "my_pid.h"

char control_state=0;//0自动模式 1手动模式
char LED_switch=0;// 0关闭 1打开
char fan_switch=1;
char humidifier_switch=0;
void oled_show(void) { 
    if(page == 0)
    {
        sprintf(text,"  NOWTEMP:%2.1f   ",curTmp);
        OLED_P8x16Str(0, 0,  text); 
        if(select_object==0)sprintf(text,"->SETTEMP:%2.1f",setTmp);
        else sprintf(text,"  SETTEMP:%2.1f    ",setTmp);
        OLED_P8x16Str(0, 2,  text); 
        sprintf(text,"  NOWHUM:%2.1f    ",SS);
        OLED_P8x16Str(0, 4,  text); 
        if(select_object==1)sprintf(text,"->SETHUM:%2.1f",SETSS);
        else sprintf(text,"  SETHUM:%2.1f     ",SETSS);
        OLED_P8x16Str(0, 6,  text);
    }
    else if(page == 1)
    {
        if(select_object==1)
        {
            if(0==control_state)sprintf(text,"->state:AUTO  ");//自动模式
            else sprintf(text,"->state:MANUAL ");//手动模式
        }
        else
        {
            if(0==control_state)sprintf(text,"  state:AUTO  ");//自动模式
            else sprintf(text,"  state:MANUAL ");//手动模式
        }
        OLED_P8x16Str(0, 2,  text);

        if(select_object==0)
        {
            if(0==LED_switch)sprintf(text,"->LED:OFF       ");//关闭LED
            else sprintf(text,"->LED:ON       ");//打开LED
        }
        else
        {
            if(0==LED_switch)sprintf(text,"  LED:OFF       ");//关闭LED
            else sprintf(text,"  LED:ON       ");//打开LED
        }
        OLED_P8x16Str(0, 0,  text);

        if(select_object==2)
        {
            if(0==fan_switch)sprintf(text,"->FAN:OFF       ");//关闭风扇
            else sprintf(text,"->FAN:ON       ");//打开风扇
        }
        else
        {
            if(0==fan_switch)sprintf(text,"  FAN:OFF       ");//关闭风扇
            else sprintf(text,"  FAN:ON       ");//打开风扇
        }
        OLED_P8x16Str(0, 4,  text);

        if(select_object==3)
        {
            if(0==humidifier_switch)sprintf(text,"->HUM:OFF       ");//关闭加湿器
            else sprintf(text,"->HUM:ON       ");//打开加湿器
        }
        else
        {
            if(0==humidifier_switch)sprintf(text,"  HUM:OFF       ");//关闭加湿器
            else sprintf(text,"  HUM:ON       ");//打开加湿器
        }
        OLED_P8x16Str(0, 6,  text);
    }
    else if(page == 2)
    {
        sprintf(text,"TMP_PWM:%d    ",TMP_PWM);
        OLED_P8x16Str(0, 0,  text);
        sprintf(text,"P:%.1f       ",rPID.P);
        OLED_P8x16Str(0, 2,  text);
        sprintf(text,"I:%.1f         ",rPID.I);
        OLED_P8x16Str(0, 4,  text);
        sprintf(text,"D:%.1f         ",rPID.D);
        OLED_P8x16Str(0, 6,  text);
    }
}