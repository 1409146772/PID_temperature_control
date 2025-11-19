#include "sysinc.h"
#include "ds18b20.h"
#include "dht11.h"
#include "string.h"

#include "my_oled_show.h"

//===================================================================================
// 全局变量定义
//===================================================================================
u8 rxbuf[55] = {1, 9, 3, 4};  //串口中断接收数据BUFF

realizePID rPID;               // PID参数
realizeError rError;           // 误差参数

float setTmp = 37.0;       // 目标温度值
float curTmp = 0;              // 当前温度值
float SS=0;				// 目标湿度值
float SETSS = 50.0;		// 目标湿度值

int TMP_PWM = 0;               // 加热温度的PWM值
int MAX_TMP_PWM = 9999;        // 最大加热温度的PWM值

u8 flag_rev = 0;               // 串口中断接收标志位
u8 flag_rev_num = 0;           // 接收数据计数
int page = 1;
char text[50];

float TT;


//===================================================================================
// 函数声明
//===================================================================================
void timer3(void);
void uart1(uint16_t Res);
void extiB1(void);             // 按键1中断服务函数
void extiB2(void);             // 按键2中断服务函数
void extiB3(void);             // 设置按键3中断服务函数
void extiB4(void);
void oledInit(void);           // OLED屏幕初始化函数
void keyInit(void);            // 按键初始化函数
void PidAndErrorInit(void);    // PID和Error参数初始化函数
void getPID(void);
void getPraVue(void);

//===================================================================================
// 主函数
//===================================================================================

char oled_show_flag = 0;//0表示不显示 1表示显示

int main(void)
{ 
	NVIC_init();                       // 中断管理初始化
	SYSTICK_DelayInit();	           // 定时器初始化	
	
	UART_QuickInit(HW_UART1, 9600, 2, 2, ENABLE);   // 串口初始化
	UART_CallbackInstall(HW_UART1, uart1);          // 串口中断函数注册
	
	GPIO_QuickInit(HW_GPIOC, GPIO_Pin_13, GPIO_Mode_Out_PP); // 初始化LED连接的硬件接口
	PidAndErrorInit();  // PID和Error参数初始化
	
	IIC_Init();      // IIC协议初始化 
	OLED_Init();     // OLED屏幕初始化
	SYSTICK_DelayMs(500);
	OLED_CLS();      // 清屏


	keyInit();          // 按键初始化
  
	while( DS18B20_Init() ){ 
		printf("未检测到温度传感器" ); 
		SYSTICK_DelayMs(900); 
	}  // 温度传感器初始化
	printf("成功检测到温度传感器" );	
	
	TIM_PWM_Init(TIM2, PWM_CH2, 1000, ENABLE);  // PWM初始化
	TIM_SetCompare(TIM2, PWM_CH2, 0);           // 设置PWM占空比
	
	
	TIM_ms_Init(TIM3, 1000, TIM_IT_Update, 2, ENABLE);	 // 定时器初始化
 	TIMER_CallbackInstall(HW_TIMER3, timer3);            // 定时器中断回调函数
	
	DHT11_GPIO_Init();
	
	while(1)
	{
		if(oled_show_flag==1)
		{
			oled_show();
			oled_show_flag=0;
		}

	}
}

//===================================================================================
// 定时器中断处理函数
//===================================================================================
void timer3()
{	
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET){  // 判断TIM3中断发生标志
		
		  curTmp = (float)(DS18B20_Get_Temp())/10;     // 获取当前温度
			rError.Current_Error = setTmp - curTmp;  // 获取当前误差
			TMP_PWM = (int)PID_Realize( &rError, &rPID ); // 调用PID计算函数得到PWM
			
			if(TMP_PWM < 0){ TMP_PWM = 0; }
			TIM_SetCompare(TIM2, PWM_CH2, TMP_PWM);   // 设置PWM值
			
			DHT11_Read_Data();
			TT = Get_temperature();
			SS = Get_humidity();

			oled_show_flag=1;
			
			
		  PCout(13) = !PCout(13);
			//printf(" CURTMP = %.1f , PWM = %d  , curError = %.1f,  tarTMP = %.1f\n", curTmp, TMP_PWM , rError.Current_Error, targetTemp );
			printf("qh-0-%.1f-ed\n", curTmp );  // 上传数据到上位机 
		
	  	TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  // 清除TIMx更新中断标志位 
	}
} 

//===================================================================================
// 按键初始化函数
//===================================================================================
void keyInit(void){
	EXTI_QuickInit(HW_EXTIA, EXTI_Pin_8, 3, 3);   
	EXTI_CallbackInstall(EXTI_Pin_8, extiB3);  
	EXTI_QuickInit(HW_EXTIA, EXTI_Pin_11, 3, 3);  
	EXTI_CallbackInstall(EXTI_Pin_11, extiB2);
	EXTI_QuickInit(HW_EXTIA, EXTI_Pin_12, 3, 3);  
	EXTI_CallbackInstall(EXTI_Pin_12, extiB1);
	EXTI_QuickInit(HW_EXTIB, EXTI_Pin_15, 3, 3); 
	EXTI_CallbackInstall(EXTI_Pin_15, extiB4);
}

//===================================================================================
// PID和Error参数初始化函数
//===================================================================================
void PidAndErrorInit(){
	rPID.P = 4000;  
	rPID.D = 500;  
	rPID.I = 6; 
	rPID.PWMLIMITE = MAX_TMP_PWM; 
//	rPID.I_limit = 300;
	rPID.I_limit = 600;
	rError.Current_Error = setTmp - (float)(DS18B20_Get_Temp())/10;
	rError.Last_Error = rError.Current_Error;
}

//===================================================================================
// 获取命令参数函数
//===================================================================================
void getPraVue(){
	int pra = rxbuf[3]-48;
	//printf("pra is %d \n", pra);
	switch(pra){
		case 0: break;
		case 1: getPID(); break;
		case 2:  break;
		case 3:  break;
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

//===================================================================================
// 按键1中断服务函数
//===================================================================================
void extiB1(void) {      
	SYSTICK_DelayMs(5);
	if(PAin(12) == 1){
		printf("zwczwc \n");
		page++;
		if(page>2)page=1;
	}	
}

//===================================================================================
// 按键2中断服务函数
//===================================================================================
void extiB2(void) { 			
	SYSTICK_DelayMs(5);	
	if(PAin(11) == 1)
	{
		page++;
		if(page>2)page=1;
		OLED_CLS();   // 清屏
	}
}

//===================================================================================
// 目标温度++
//===================================================================================
void extiB3(void) { 		
	unsigned long cnt=0;	
	SYSTICK_DelayMs(5);	
	if(PAin(8) == 1){
		if(page==1)
		{
			setTmp+=0.1;
			while(PAin(8) == 1)
			{
				cnt++;
				if(cnt>=999999)
				{
					cnt=859999;
					setTmp+=0.1;
					sprintf(text,"SETTEMP:%.1f",setTmp);
					OLED_P8x16Str(0, 2,  text); 
				}
			}
			sprintf(text,"SETTEMP:%.1f",setTmp);
			OLED_P8x16Str(0, 2,  text); 
		} 
	}
}

//===================================================================================
// 目标温度--
//===================================================================================
void extiB4(void) { 			
	unsigned long cnt=0;
	SYSTICK_DelayMs(5);	
	if(PBin(15) == 1){
		if(page==1)
		{
			setTmp-=0.1;
			while(PBin(15) == 1)
			{
				cnt++;
				if(cnt>=999999)
				{
					cnt=859999;
					setTmp-=0.1;
					sprintf(text,"SETTEMP:%.1f",setTmp);
					OLED_P8x16Str(0, 2,  text); 
				}
			}
			sprintf(text,"SETTEMP:%.1f",setTmp);
			OLED_P8x16Str(0, 2,  text); 
		}  
	}
}

//===================================================================================
// 字符串转数字函数
//===================================================================================
float getNum(u8 rb[]){
	float data = 0;
	int i;
	for( i = 0; i < 8; i++){
		if( i == 0 && rb[i] == '-' ) continue;
		if(rb[i] != '.' && rb[i] != 121 && rb[i] != ','  ){
			data = (data)*10 + rb[i]-48;
		}else{
			break;
		}
	}
	if(rb[i] == '.'){ data = (data*10 + rb[i+1]-48)/10; }
	if(rb[0] == '-'){ data = -1*data; }
	return data;
}

//===================================================================================
// 从字符串中得到PID参数
//===================================================================================
void getPID(){
	u8 i = 0; flag_rev_num = 5;
	u8 buf[15];
	for(i =0; i < 15 && rxbuf[4] == '-'; i++){
		buf[i] = 121; buf[i+1] = 121;  buf[i+2] = 121;
		buf[i] = rxbuf[flag_rev_num]; flag_rev_num++;
		//printf("%c", buf[i]);
		if(rxbuf[flag_rev_num] == ','){ break;}
	}
	rPID.P = getNum(buf);

	if( rxbuf[flag_rev_num++] == ',' ){
			for(i =0; i < 15 ; i++){
				buf[i] = 121;	buf[i+1] = 121;  buf[i+2] = 121;
				buf[i] = rxbuf[flag_rev_num]; flag_rev_num++;
				printf("%c", buf[i]);
				if(rxbuf[flag_rev_num] == ','){ break;}
			}
	}
	rPID.I = getNum(buf);
	
	if( rxbuf[flag_rev_num++] == ',' ){
			for(i =0; i < 15 ; i++){
				buf[i] = 121;	buf[i+1] = 121;  buf[i+2] = 121;
				buf[i] = rxbuf[flag_rev_num]; flag_rev_num++;
				printf("%c", buf[i]);
				if(rxbuf[flag_rev_num] == ','){ break;}
			}
	}
	rPID.D = getNum(buf);
	
		
	if( rxbuf[flag_rev_num++] == ',' ){
			for(i =0; i < 15 ; i++){
				buf[i] = 121;	buf[i+1] = 121;  buf[i+2] = 121;
				buf[i] = rxbuf[flag_rev_num]; flag_rev_num++;
				printf("%c", buf[i]);
				if(rxbuf[flag_rev_num] == ','){ break;}
			}
	}
	setTmp = getNum(buf);
	
	if( rxbuf[flag_rev_num++] == ',' ){
			for(i =0; i < 15 ; i++){
				buf[i] = 121; buf[i+1] = 121; buf[i+2] = 121;
				buf[i] = rxbuf[flag_rev_num]; flag_rev_num++;
				//printf("%c", buf[i]);
				if(rxbuf[flag_rev_num] == '-'){ break;}
			}
	}
	rPID.PWMLIMITE = getNum(buf);
	
	printf("qh-1-%.1f,%.1f,%.1f,%.1f,%.1f-ed", rPID.P, rPID.I, rPID.D, setTmp, rPID.PWMLIMITE );
	OLED_P8x16Str(0,2," P:"); OLED_P8x16Num(32, 2, rPID.P, 1);
	OLED_P8x16Str(0,4," I:"); OLED_P8x16Num(32, 4, rPID.I, 1);
	OLED_P8x16Str(0,6," D:"); OLED_P8x16Num(32, 6, rPID.D, 1);
}