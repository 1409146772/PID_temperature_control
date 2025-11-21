/**
 * @file    main.c
 * @brief   温度控制系统主程序文件
 * @details 实现基于STM32的温度控制系统，包括PID控制算法、温湿度监测、OLED显示等功能
 */

//===================================================================================
// 头文件包含
//===================================================================================
#include "sysinc.h"
#include "ds18b20.h"
#include "dht11.h"
#include "string.h"

#include "my_oled_show.h"
#include "my_pid.h"
#include "MY_Key.h"
#include "MY_uart.h"

//===================================================================================
// 全局变量定义
//===================================================================================

// 控制模式状态：0-自动模式 1-手动模式
char control_state=0;

// LED开关状态：0-关闭 1-打开
char LED_switch=0;

// 风扇开关状态：0-关闭 1-打开
char fan_switch=1;

// 加湿器开关状态：0-关闭 1-打开
char humidifier_switch=0;

//-----------------------------------------------------------------------------------
// 串口通信相关变量
//-----------------------------------------------------------------------------------

/** @brief 串口中断接收数据缓冲区 */
u8 rxbuf[55] = {1, 9, 3, 4};

/** @brief 串口接收数据标志位 */
uint8_t flag_rev = 0;

/** @brief 串口接收数据计数器 */
uint8_t flag_rev_num = 0;

/** @brief 要发送的传感器数据包 */
uint8_t hexData[] = {0xA5, 0x26, 0x50, 0x55, 0x30, 0x00, 0x00, 0x00, 0x00,0x00, 0x00, 0x00, 0x00, 0x5a};

//-----------------------------------------------------------------------------------
// PID控制相关变量
//-----------------------------------------------------------------------------------

/** @brief PID控制器参数结构体 */
realizePID rPID;

/** @brief PID误差参数结构体 */
realizeError rError;

/** @brief 温度控制PWM输出值 */
int TMP_PWM = 0;

/** @brief 最大温度控制PWM输出值 */
int MAX_TMP_PWM = 9999;

//-----------------------------------------------------------------------------------
// 环境监测相关变量
//-----------------------------------------------------------------------------------

/** @brief 当前测量湿度值(单位: %RH) */
float SS = 0;

/** @brief 设定目标湿度值(单位: %RH) */
float SETSS = 50.0;

/** @brief 设定目标温度值(单位: ℃) */
float setTmp = 36.7;

/** @brief 当前测量温度值(单位: ℃) */
float curTmp = 0;

//-----------------------------------------------------------------------------------
// 系统时间相关变量
//-----------------------------------------------------------------------------------

/** @brief 系统运行时间计数(秒) */
uint64_t time_sec = 0;

//-----------------------------------------------------------------------------------
// 显示与界面相关变量
//-----------------------------------------------------------------------------------

/** @brief 页面索引 */
int page = 0;

/** @brief 文本缓冲区 */
char text[50];

/** @brief OLED显示刷新标志位 */
char oled_show_flag = 0;

/** @brief 数据处理标志位 */
char data_manage_flag = 0;

/** @brief 选择的对象索引 */
uint16_t select_object = 0;

//===================================================================================
// 函数声明
//===================================================================================
void timer3(void);
void uart1(uint16_t Res);

//===================================================================================
// 主函数
//===================================================================================

/**
 * @brief 主函数
 * @retval int
 */
int main(void)
{ 
    // 系统初始化
    NVIC_init();                       // 中断管理初始化
    SYSTICK_DelayInit();               // 系统滴答定时器初始化    
    
    // 串口初始化
    UART_QuickInit(HW_UART1, 9600, 2, 2, ENABLE);   // UART1初始化，波特率9600
    UART_CallbackInstall(HW_UART1, uart1);          // 注册串口中断回调函数
    
    // GPIO初始化
    GPIO_QuickInit(HW_GPIOC, GPIO_Pin_13, GPIO_Mode_Out_PP); // 初始化LED连接的GPIO
    GPIO_QuickInit(HW_GPIOB, GPIO_Pin_9, GPIO_Mode_Out_PP);  // 初始化风扇连接的GPIO
    GPIO_QuickInit(HW_GPIOB, GPIO_Pin_8, GPIO_Mode_Out_PP);  // 初始化加湿器连接的GPIO
    
    // PID控制器初始化
    PidAndErrorInit();  // PID和误差参数初始化
    
    // OLED显示屏初始化
    IIC_Init();         // IIC协议初始化 
    OLED_Init();        // OLED屏幕初始化
    SYSTICK_DelayMs(500);
    OLED_CLS();         // 清屏

    // 按键初始化
    Key_Init();
    
    // DS18B20温度传感器初始化
    while(DS18B20_Init()) { 
        printf("未检测到温度传感器"); 
        SYSTICK_DelayMs(900); 
    }
    printf("成功检测到温度传感器");    
    
    // 加热装置PWM输出初始化
    TIM_PWM_Init(TIM2, PWM_CH2, 1000, ENABLE);  // PWM初始化，频率1KHz
    TIM_SetCompare(TIM2, PWM_CH2, 0);           // 设置初始PWM占空比为0
    
    // 定时器初始化
    TIM_ms_Init(TIM3, 1, TIM_IT_Update, 2, ENABLE);  // TIM3初始化，1ms中断一次
    TIMER_CallbackInstall(HW_TIMER3, timer3);        // 注册定时器中断回调函数
    
    // DHT11温湿度传感器GPIO初始化
    DHT11_GPIO_Init();
    
    // 主循环
    while(1)
    {
        // 按键扫描处理
        key_scan();
        // LED状态控制
        if(LED_switch == 1) {
            PCout(13) = 1;
        } else {
            PCout(13) = 0;
        }
        
        // 风扇状态控制
        if(fan_switch == 1) {
            PBout(9) = 1;
        } else {
            PBout(9) = 0;
        }
        
        // 加湿器状态控制
        if(humidifier_switch == 1) {
            PBout(8) = 1;
        } else {
            PBout(8) = 0;
        }
        
        // 数据处理和控制算法执行
        if(data_manage_flag == 1) {
            // 温度采集和PID控制
            curTmp = (float)(DS18B20_Get_Temp()) / 10;      // 获取当前温度
            rError.Current_Error = setTmp - curTmp;         // 计算当前误差
            TMP_PWM = (int)PID_Realize(&rError, &rPID);     // PID算法计算PWM值
            
            // PWM输出限制
            if(TMP_PWM < 0) {
                TMP_PWM = 0;
            }
            TIM_SetCompare(TIM2, PWM_CH2, TMP_PWM);         // 设置加热PWM输出值
            
            // 湿度采集
            DHT11_Read_Data();                              // 读取DHT11数据
            SS = Get_humidity();                            // 获取当前湿度值

            // 自动湿度控制
            if(control_state == 0) {                        // 自动模式下
                if(SS < SETSS) {
                    humidifier_switch = 1;                  // 湿度低于设定值，开启加湿器
                } else {
                    humidifier_switch = 0;                  // 湿度达到设定值，关闭加湿器
                }
            }

            // 传感器数据打包并通过串口发送
            PackSensorData(hexData, curTmp, SS, time_sec);
            for(uint16_t i = 0; i < 14; i++) {
                // 发送一个字节
                USART_SendData(USART1, hexData[i]);
                // 等待发送缓冲区为空
                while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
            }
            
            // 向上位机发送温度数据
            printf("qh-0-%.1f-ed\n", curTmp);
            
            // 清除数据处理标志
            data_manage_flag = 0;
        }

        // OLED显示刷新
        if(oled_show_flag == 1) {
            oled_show();           // 更新OLED显示
            oled_show_flag = 0;    // 清除显示刷新标志
        }
    }
}

//===================================================================================
// 中断服务函数
//===================================================================================

/** @brief TIM3计数器 */
uint64_t TIM3_CNT = 0;

/** @brief TIM3大计数器 */
uint64_t TIM3_CNT_big = 0;

/**
 * @brief 定时器3中断服务函数
 * @note  每1ms调用一次
 */
void timer3()
{	
    if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) {  // 判断TIM3更新中断发生
        
        TIM3_CNT++;
        if(1000 == TIM3_CNT) {
            TIM3_CNT = 0; 
            TIM3_CNT_big++;
            time_sec++;                                   // 每1秒增加时间计数
        }

        // 风扇控制逻辑（每小时开启10分钟）
        if(TIM3_CNT_big == 3600) {                        // 一小时后
            TIM3_CNT_big = 0;
            if(control_state == 0) {
                fan_switch = 1;                           // 自动模式下开启风扇
            }
        }
        
        if(TIM3_CNT_big == 360) {                         // 十分钟后
            if(control_state == 0) {
                fan_switch = 0;                           // 自动模式下关闭风扇
            }
        }

        // 周期性任务调度
        if(TIM3_CNT % 100 == 0) {                         // 每100ms执行一次
            data_manage_flag = 1;                         // 设置数据处理标志
            oled_show_flag = 1;                           // 设置显示刷新标志
        }
        
        /*
        if(TIM3_CNT % 200 == 0) {                         // 每200ms执行一次（已注释）
            //data_manage_flag = 1;
            //oled_show_flag = 1;
        }
        
        if(TIM3_CNT % 500 == 0) {                         // 每500ms执行一次（已注释）
            // data_manage_flag = 1;
            // oled_show_flag = 1;
        }
        */

        // 按键处理
        Key_Tick();
        
        // 清除TIM3更新中断标志位 
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    }
} 

/**
 * @brief 串口1中断服务函数
 * @param[in] Res 接收到的数据
 */
void uart1(uint16_t Res)
{		
    if(Res == 'q') { 
        flag_rev = 1; 
        flag_rev_num = 0; 
    }  // 如果收到'q'则开始接收数据帧
    
    if(flag_rev == 1 && flag_rev_num < 50) {
        rxbuf[flag_rev_num++] = Res;                      // 存储接收到的数据
        //UART_WriteByte(HW_UART1, rxbuf[flag_rev_num-1]);
        if(Res == 'e') { 
            flag_rev = 0; 
            getPraVue();                                  // 收到'e'表示接收完一帧数据
        }
    }
}