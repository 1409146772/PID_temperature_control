#include "sysinc.h"
#include "ds18b20.h"
#include "dht11.h"
#include "string.h"

#include "my_oled_show.h"
#include "my_pid.h"
#include "MY_Key.h"
//===================================================================================
// 全局变量定义
//===================================================================================
u8 rxbuf[55] = {1, 9, 3, 4};  //串口中断接收数据BUFF

realizePID rPID;                // PID参数
realizeError rError;            // 误差参数

float setTmp = 37.0;       		// 目标温度值
float curTmp = 0;               // 当前温度值
float SS=0;						// 目标湿度值
float SETSS = 50.0;				// 目标湿度值

int TMP_PWM = 0;               	// 加热温度的PWM值
int MAX_TMP_PWM = 9999;        	// 最大加热温度的PWM值

uint8_t flag_rev = 0;           // 串口中断接收标志位
uint8_t flag_rev_num = 0;       // 接收数据计数

int page = 0;
char text[50];

char oled_show_flag = 0;
char data_manage_flag = 0;
uint16_t select_object = 0;

// 要发送的十六进制数据数组
uint8_t hexData[] = {0xA5, 0x26, 0x50, 0x55, 0x30, 0x12,0x34, 0x56, 0x78,0x5a};

//===================================================================================
// 函数声明
//===================================================================================
void timer3(void);
void uart1(uint16_t Res);
void getPID(void);
void getPraVue(void);

// 数据包结构体
typedef struct {
    uint8_t header;     // 包头 0xA5
    uint8_t temp_int;   // 温度整数部分
    uint8_t temp_frac;  // 温度小数部分
    uint8_t hum_int;    // 湿度整数部分  
    uint8_t hum_frac;   // 湿度小数部分
    uint32_t timestamp; // 时间戳（4字节）
    uint8_t footer;     // 包尾 0x5A
} SensorDataPacket_t;

// 打包传感器数据
void PackSensorData(uint8_t *buffer, float temperature, float humidity, uint32_t time_sec)
{
    // 包头
    buffer[0] = 0xA5;
    
    // 温度数据转换（26.50 -> 0x26 0x50）
    uint8_t temp_int = ((uint8_t)temperature)/10*16+((uint8_t)temperature)%10;
    uint8_t temp_frac = ((uint8_t)((temperature - (uint8_t)temperature) * 10))*16;
    buffer[1] = temp_int;   // 温度整数
    buffer[2] = temp_frac;  // 温度小数
    
    // 湿度数据转换（55.3 -> 0x55 0x30）
    uint8_t hum_int = ((uint8_t)humidity)/10*16+((uint8_t)humidity)%10;
    uint8_t hum_frac = ((uint8_t)((humidity - (uint8_t)humidity) * 10))*16;
    buffer[3] = hum_int;    // 湿度整数
    buffer[4] = hum_frac;   // 湿度小数
    
    // 时间戳（大端序）
    buffer[5] = (time_sec >> 24) & 0xFF;  // 最高字节
    buffer[6] = (time_sec >> 16) & 0xFF;
    buffer[7] = (time_sec >> 8) & 0xFF;
    buffer[8] = time_sec & 0xFF;         // 最低字节
    
    // 包尾
    buffer[9] = 0x5A;
}
uint64_t time_sec;
//===================================================================================
// 主函数
//===================================================================================
int main(void)
{ 
	NVIC_init();                       // 中断管理初始化
	SYSTICK_DelayInit();	           // 定时器初始化	
	
	UART_QuickInit(HW_UART1, 9600, 2, 2, ENABLE);   // 串口初始化
	UART_CallbackInstall(HW_UART1, uart1);          // 串口中断函数注册
	
	GPIO_QuickInit(HW_GPIOC, GPIO_Pin_13, GPIO_Mode_Out_PP); // 初始化LED连接的硬件接口

	GPIO_QuickInit(HW_GPIOB, GPIO_Pin_9, GPIO_Mode_Out_PP); // 初始化fan连接的硬件接口

	GPIO_QuickInit(HW_GPIOB, GPIO_Pin_8, GPIO_Mode_Out_PP); // 初始化hum连接的硬件接口
	
	PidAndErrorInit();  // PID和Error参数初始化
	
	//oled初始化
	IIC_Init();      // IIC协议初始化 
	OLED_Init();     // OLED屏幕初始化
	SYSTICK_DelayMs(500);
	OLED_CLS();      // 清屏

	//keyInit();          // 按键初始化
  	Key_Init();
	//DS18B20初始化
	while( DS18B20_Init() ){ 
		printf("未检测到温度传感器" ); 
		SYSTICK_DelayMs(900); 
	}  // 温度传感器初始化
	printf("成功检测到温度传感器" );	
	
	//加热垫输出PWM
	TIM_PWM_Init(TIM2, PWM_CH2, 1000, ENABLE);  // PWM初始化
	TIM_SetCompare(TIM2, PWM_CH2, 0);           // 设置PWM占空比
	
	
	TIM_ms_Init(TIM3, 1, TIM_IT_Update, 2, ENABLE);	 // 定时器初始化
 	TIMER_CallbackInstall(HW_TIMER3, timer3);            // 定时器中断回调函数
	
	DHT11_GPIO_Init();
	
	while(1)
	{
		if(LED_switch==1)PCout(13) = 1;
		else PCout(13) = 0;
		if(fan_switch==1)PBout(9) = 1;
		else PBout(9) = 0;
		if(humidifier_switch==1)PBout(8) = 1;
		else PBout(8) = 0;

		if(oled_show_flag==1 )//0.2s刷新一次屏幕
		{
			oled_show();
			//PCout(13) = !PCout(13);
			oled_show_flag=0;
		}
		if(data_manage_flag==1)//0.2s处理一次数据
		{
			curTmp = (float)(DS18B20_Get_Temp())/10;     // 获取当前温度
			rError.Current_Error = setTmp - curTmp;  // 获取当前误差
			TMP_PWM = (int)PID_Realize( &rError, &rPID ); // 调用PID计算函数得到PWM
			
			if(TMP_PWM < 0){ TMP_PWM = 0; }
			TIM_SetCompare(TIM2, PWM_CH2, TMP_PWM);   // 设置PWM值
			
			//获取当前湿度
			DHT11_Read_Data();
			SS = Get_humidity();

			if(control_state==0)//自动模式
			{
				if(SS<SETSS)humidifier_switch=1;
				else humidifier_switch=0;
			}

			
			PackSensorData(hexData, curTmp, SS, time_sec);
			for(uint16_t i = 0; i < 10; i++)
			{
				// 等待发送缓冲区为空
				while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
				
				// 发送一个字节
				USART_SendData(USART1, hexData[i]);
			}
			
			
			data_manage_flag=0;

			
		}

		key_scan();
	}
}

//===================================================================================
// 定时器中断处理函数
//===================================================================================
uint64_t TIM3_CNT = 0;
uint64_t TIM3_CNT_big = 0;
void timer3()//1ms中断1次
{	
	
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)
	{  // 判断TIM3中断发生标志
		
		TIM3_CNT++;
		if(1000==TIM3_CNT){
			TIM3_CNT=0; 
			TIM3_CNT_big++;
			time_sec++;
		}

		if(TIM3_CNT_big==3600)//一小时
		{
			TIM3_CNT_big=0;
			if(control_state==0)fan_switch=1;
		}
		if(TIM3_CNT_big==360)//十分钟
		{
			if(control_state==0)fan_switch=0;
		}

		if(TIM3_CNT%100==0)
		{
			data_manage_flag=1;
			//oled_show_flag=1;
		}
		if(TIM3_CNT%200==0)
		{
			//data_manage_flag=1;
			oled_show_flag=1;
		}
		if(TIM3_CNT%500==0)
		{
			// data_manage_flag=1;
			// oled_show_flag=1;
		}

		Key_Tick();
		
	  	TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  // 清除TIMx更新中断标志位 
	}
} 

//===================================================================================
// 串口中断处理函数
//===================================================================================
void uart1(uint16_t Res)
{		
	if(Res == 'q'){ flag_rev = 1; flag_rev_num = 0; }  // 如果收到q则开始接收数据
	
	if(flag_rev == 1 && flag_rev_num < 50 ){
		rxbuf[flag_rev_num++] = Res;   // 存储数据
		//UART_WriteByte(HW_UART1,rxbuf[flag_rev_num-1]);
		if(Res == 'e'){ flag_rev = 0; getPraVue(); }  // 收到e表示接收完一帧数据结束
	}
}
