#include "sysinc.h"
#include "my_oled_show.h"
#include "my_pid.h"
void oled_show(void) { 
    if(page == 0)
    {
        sprintf(text,"NOWTEMP:%2.1f   ",curTmp);
        OLED_P8x16Str(0, 0,  text); 
        if(select_object==0)sprintf(text,"SETTEMP:%2.1f <--",setTmp);
        else sprintf(text,"SETTEMP:%2.1f    ",setTmp);
        OLED_P8x16Str(0, 2,  text); 
        sprintf(text,"NOWHUM:%2.1f    ",SS);
        OLED_P8x16Str(0, 4,  text); 
        if(select_object==1)sprintf(text,"SETHUM:%2.1f  <--",SETSS);
        else sprintf(text,"SETHUM:%2.1f     ",SETSS);
        OLED_P8x16Str(0, 6,  text);
    }
    else if(page == 1)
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