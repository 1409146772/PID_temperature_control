#include "sysinc.h"
#include "my_oled_show.h"
#include "my_pid.h"



/**
 * @brief OLED显示函数
 * @details 根据当前页面(page)显示不同的内容
 *          page=0: 显示温度和湿度参数设置界面
 *          page=1: 显示设备控制状态界面
 *          page=2: 显示PID控制参数界面
 */
void oled_show(void) { 
    // 页面0：参数设置界面
    // 显示当前温度、设定温度、当前湿度、设定湿度
    if(page == 0)
    {
        // 显示当前温度值
        sprintf(text,"  NOWTEMP:%2.1f   ",curTmp);
        OLED_P8x16Str(0, 0,  text); 
        
        // 根据是否选中设定温度项，显示不同的前缀(->表示选中)
        if(select_object==0)
            sprintf(text,"->SETTEMP:%2.1f",setTmp);  // 选中设定温度项
        else 
            sprintf(text,"  SETTEMP:%2.1f    ",setTmp); // 未选中设定温度项
        OLED_P8x16Str(0, 2,  text); 
        
        // 显示当前湿度值
        sprintf(text,"  NOWHUM:%2.1f    ",SS);
        OLED_P8x16Str(0, 4,  text); 
        
        // 根据是否选中设定湿度项，显示不同的前缀(->表示选中)
        if(select_object==1)
            sprintf(text,"->SETHUM:%2.1f",SETSS);    // 选中设定湿度项
        else 
            sprintf(text,"  SETHUM:%2.1f     ",SETSS); // 未选中设定湿度项
        OLED_P8x16Str(0, 6,  text);
    }
    // 页面1：设备控制状态界面
    // 显示控制模式、LED状态、风扇状态、加湿器状态
    else if(page == 1)
    {
        // 根据是否选中控制模式项，显示不同的前缀(->表示选中)
        if(select_object==1)
        {
            // 选中控制模式项，显示当前控制模式(自动/手动)
            if(0==control_state)
                sprintf(text,"->state:AUTO  ");   // 自动模式
            else 
                sprintf(text,"->state:MANUAL ");  // 手动模式
        }
        else
        {
            // 未选中控制模式项
            if(0==control_state)
                sprintf(text,"  state:AUTO  ");   // 自动模式
            else 
                sprintf(text,"  state:MANUAL ");  // 手动模式
        }
        OLED_P8x16Str(0, 2,  text);

        // 根据是否选中LED控制项，显示不同的前缀(->表示选中)
        if(select_object==0)
        {
            // 选中LED控制项，显示当前LED状态(开/关)
            if(0==LED_switch)
                sprintf(text,"->LED:OFF       ");  // LED关闭
            else 
                sprintf(text,"->LED:ON       ");   // LED打开
        }
        else
        {
            // 未选中LED控制项
            if(0==LED_switch)
                sprintf(text,"  LED:OFF       ");   // LED关闭
            else 
                sprintf(text,"  LED:ON       ");    // LED打开
        }
        OLED_P8x16Str(0, 0,  text);

        // 根据是否选中风扇控制项，显示不同的前缀(->表示选中)
        if(select_object==2)
        {
            // 选中风扇控制项，显示当前风扇状态(开/关)
            if(0==fan_switch)
                sprintf(text,"->FAN:OFF       ");   // 风扇关闭
            else 
                sprintf(text,"->FAN:ON       ");    // 风扇打开
        }
        else
        {
            // 未选中风扇控制项
            if(0==fan_switch)
                sprintf(text,"  FAN:OFF       ");    // 风扇关闭
            else 
                sprintf(text,"  FAN:ON       ");     // 风扇打开
        }
        OLED_P8x16Str(0, 4,  text);

        // 根据是否选中加湿器控制项，显示不同的前缀(->表示选中)
        if(select_object==3)
        {
            // 选中加湿器控制项，显示当前加湿器状态(开/关)
            if(0==humidifier_switch)
                sprintf(text,"->HUM:OFF       ");    // 加湿器关闭
            else 
                sprintf(text,"->HUM:ON       ");     // 加湿器打开
        }
        else
        {
            // 未选中加湿器控制项
            if(0==humidifier_switch)
                sprintf(text,"  HUM:OFF       ");     // 加湿器关闭
            else 
                sprintf(text,"  HUM:ON       ");      // 加湿器打开
        }
        OLED_P8x16Str(0, 6,  text);
    }
    // 页面2：PID参数显示界面
    // 显示当前PWM输出值以及PID控制器的P、I、D参数
    else if(page == 2)
    {
        // 显示当前温度控制PWM输出值
        sprintf(text,"TMP_PWM:%d    ",TMP_PWM);
        OLED_P8x16Str(0, 0,  text);
        
        // 显示PID控制器的比例系数P
        sprintf(text,"P:%.1f       ",rPID.P);
        OLED_P8x16Str(0, 2,  text);
        
        // 显示PID控制器的积分系数I
        sprintf(text,"I:%.1f         ",rPID.I);
        OLED_P8x16Str(0, 4,  text);
        
        // 显示PID控制器的微分系数D
        sprintf(text,"D:%.1f         ",rPID.D);
        OLED_P8x16Str(0, 6,  text);
    }
}