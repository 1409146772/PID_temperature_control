#include "my_oled_show.h"
#include "my_pid.h"

// 定义在MY_oled_show.h中声明的全局变量
char control_state = 0;     // 0自动模式 1手动模式
char LED_switch = 0;        // 0关闭 1打开
char fan_switch = 0;
char humidifier_switch = 0;

// 定义其他需要的全局变量
float setTmp = 25.0;        // 目标温度值
float curTmp = 0.0;         // 当前温度值
float SS = 0.0;             // 当前湿度值
float SETSS = 50.0;         // 目标湿度值

int page = 0;
char text[50];
uint16_t select_object = 0;

// 定义在MY_pid.h中声明的全局变量
int TMP_PWM = 0;            // 温度控制的PWM值
int MAX_TMP_PWM = 10000;
realizePID rPID = {0};      // PID参数
realizeError rError = {0};  // 误差相关参数

uint8_t rxbuf[55] = {0};
uint8_t flag_rev_num = 0;