#include "sysinc.h"
#include "ds18b20.h"
#include "PID_Realize.h"
#include "dht11.h"
#include "string.h"

u8 rxbuf[55]={1,9,3,4};  //串口中断接收数据BUFF

realizePID rPID;        //pid参数
realizeError rError;    //误差参数

float targetTemp = 37.0;  //目标温度值
float curTmp = 0;       //当前温度值
int TMP_PWM = 0;        //控制温度的PWM输出
int MAX_TMP_PWM = 9999;        //控制温度的PWM输出

u8 flag_rev = 0;         //串口中断接收标志位
u8 flag_rev_num = 0;   //串口数据索引
int page=1;
char text[50];

void timer3(void);
void uart1(uint16_t Res);
void extiB1(void);//减按键处理函数
void extiB2(void);//加按键处理函数
void extiB3(void) ;//设置按键处理函数
void extiB4(void) ;
void oledInit(void);  //oled屏幕初始化函数
void keyInit(void);   //按键初始化函数
void PidAndErrorInit(void); //PID与Error参数初始化函数
void getPID(void);

int main(void){ 
	NVIC_init();                       //中断向量初始化
	SYSTICK_DelayInit();	    	       //延时函数初始化	
	
	UART_QuickInit(HW_UART1, 9600, 2, 2, ENABLE);   //串口初始化
	UART_CallbackInstall(HW_UART1, uart1);          //串口中断函数注册
	
	GPIO_QuickInit(HW_GPIOC, GPIO_Pin_13, GPIO_Mode_Out_PP);//初始化与LED连接的硬件接口
	PidAndErrorInit();  //PID与Error参数初始化
	oledInit();   //oled屏幕初始化
	keyInit();    //按键初始化
  
	while( DS18B20_Init() ){ printf("未检测到温度传感器" ); SYSTICK_DelayMs(900); }  //温度传感器初始化
	printf("成功检测到温度传感器" );	
	
	TIM_PWM_Init(TIM2, PWM_CH2, 1000, ENABLE);  //PWM初始化
	TIM_SetCompare(TIM2, PWM_CH2, 0);           //设置PWM占空比
	
//	 // 初始化 TIM4_CH3 (PB8)，110kHz PWM
//    TIM_PWM_Init(TIM4, PWM_CH3, 110000, ENABLE);
//    TIM_SetCompare(TIM4, PWM_CH3, 2000);
// 1. 使能 GPIOB 时钟
//    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

//    // 2. 配置 PB8 为推挽输出
//    GPIO_InitTypeDef GPIO_InitStruct;
//    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;
//    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;  // 推挽输出
//    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz; // 高速模式
//    GPIO_Init(GPIOB, &GPIO_InitStruct);

//    // 3. 设置 PB8 为高电平
//    GPIO_SetBits(GPIOB, GPIO_Pin_8);
	
	
	TIM_ms_Init(TIM3, 1000, TIM_IT_Update,2, ENABLE);	 //定时器初始化
 	TIMER_CallbackInstall(HW_TIMER3, timer3);   //定时器中断回调函数
	
	DHT11_GPIO_Init();
	
	while(1);   //空循环
}

float TT,SS;
float SETSS=50.0;
//定时器处理函数
void timer3()
{	
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET){  //检查TIM3更新中断发生与否
		
		  curTmp = (float)(DS18B20_Get_Temp())/10;     //求得当前温度
			rError.Current_Error = targetTemp - curTmp;  //求得当前误差
			TMP_PWM = (int)PID_Realize( &rError, &rPID ); //根据PID参数求得输出的PWM
		
			if(TMP_PWM < 0){ TMP_PWM = 0; }
			TIM_SetCompare(TIM2, PWM_CH2, TMP_PWM);   //设置PWM值
			
			DHT11_Read_Data();
			TT=Get_temperature();
			SS=Get_humidity();
			if(page==1)
			{
				sprintf(text,"NOWTEMP:%.1f",curTmp);
				OLED_P8x16Str(0, 0,  text); 
				sprintf(text,"SETTEMP:%.1f",targetTemp);
				OLED_P8x16Str(0, 2,  text); 
				sprintf(text,"NOWHUM:%.1f",SS);
				OLED_P8x16Str(0, 4,  text); 
				sprintf(text,"SETHUM:%.1f%",SETSS);
				OLED_P8x16Str(0, 6,  text);
			}
			else if(page==2)
			{
				sprintf(text,"TMP_PWM:%d    ",TMP_PWM);
				OLED_P8x16Str(0, 0,  text);
				sprintf(text,"P:%.1f%           ",rPID.P);
				OLED_P8x16Str(0, 2,  text);
				sprintf(text,"I:%.1f%           ",rPID.I);
				OLED_P8x16Str(0, 4,  text);
				sprintf(text,"D:%.1f%           ",rPID.D);
				OLED_P8x16Str(0, 6,  text);
			}
			
		  PCout(13)= !PCout(13);
			//printf(" CURTMP = %.1f , PWM = %d  , curError = %.1f,  tarTMP = %.1f\n", curTmp, TMP_PWM , rError.Current_Error, targetTemp );
			printf("qh-0-%.1f-ed\n", curTmp );  //发送数据到上位机 
		
	  	TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除TIMx更新中断标志 
	}
} 


 //oled屏幕初始化函数
void oledInit(){
	IIC_Init();  //IIC协议初始化 
	OLED_Init();  //oled屏幕初始化
	SYSTICK_DelayMs(1000);
	OLED_CLS();   //清屏
//	OLED_P8x16Num(0, 0, curTmp, 1); OLED_P8x16Num(40, 0, targetTemp, 1);
//	OLED_P8x16Str(80,0,"    ");
//	OLED_P8x16Num(80, 0, TMP_PWM, 0);
//	OLED_P8x16Str(0,2," P:"); OLED_P8x16Num(32, 2, rPID.P, 1);  //显示P值
//	OLED_P8x16Str(0,4," I:"); OLED_P8x16Num(32, 4, rPID.I, 1);  //显示I值
//	OLED_P8x16Str(0,6," D:"); OLED_P8x16Num(32, 6, rPID.D, 1);  //显示D值
}

//按键初始化函数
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

//PID与Error参数初始化函数
void PidAndErrorInit(){
	rPID.P = 4000;  rPID.D = 500;  rPID.I = 6; rPID.PWMLIMITE = MAX_TMP_PWM; 
//	rPID.I_limit = 300;
	rPID.I_limit = 600;
	rError.Current_Error = targetTemp - (float)(DS18B20_Get_Temp())/10;
	rError.Last_Error = rError.Current_Error;
}


//得到参数指令分类
void  getPraVue(){
	int pra = rxbuf[3]-48;
	//printf("pra is %d \n", pra);
	switch(pra){
		case 0: break;
		case 1: getPID(); break;
		case 2:  break;
		case 3:  break;
	}
}

//串口中断函数
void uart1(uint16_t Res)
{		
	if(Res == 'q'){ flag_rev = 1; flag_rev_num = 0; }  //如果接收到q，则开始接收数据
	
	if(flag_rev == 1 && flag_rev_num < 50 ){
		rxbuf[flag_rev_num++] = Res;   //接收数据
		//UART_WriteByte(HW_UART1,rxbuf[flag_rev_num-1]);
		if(Res == 'e'){ flag_rev = 0; getPraVue(); }  //接收到e，结束接收数据，一帧数据接收完毕
	}
}

//设置按键处理函数
void extiB1(void) {      
	SYSTICK_DelayMs(5);
	if(PAin(12) == 1){
		printf("zwczwc \n");
		page++;
		if(page>2)page=1;
	}	
}

//加按键处理函数
void extiB2(void) { 			
	SYSTICK_DelayMs(5);	
	if(PAin(11) == 1)
	{
		page++;
		if(page>2)page=1;
		OLED_CLS();   //清屏
	}
}

//目标温度--
void extiB3(void) { 		
unsigned long cnt=0;	
	SYSTICK_DelayMs(5);	
	if(PAin(8) == 1){
		if(page==1)
		{
			targetTemp+=0.1;
			while(PAin(8) == 1)
			{
				cnt++;
				if(cnt>=999999)
				{
					cnt=859999;
					targetTemp+=0.1;
					sprintf(text,"SETTEMP:%.1f",targetTemp);
					OLED_P8x16Str(0, 2,  text); 
				}
			}
			sprintf(text,"SETTEMP:%.1f",targetTemp);
			OLED_P8x16Str(0, 2,  text); 
		} 
	}
}


//目标温度--
void extiB4(void) { 			
	unsigned long cnt=0;
	SYSTICK_DelayMs(5);	
	if(PBin(15) == 1){
		if(page==1)
		{
			targetTemp-=0.1;
			while(PBin(15) == 1)
			{
				cnt++;
				if(cnt>=999999)
				{
					cnt=859999;
					targetTemp-=0.1;
					sprintf(text,"SETTEMP:%.1f",targetTemp);
					OLED_P8x16Str(0, 2,  text); 
				}
			}
			sprintf(text,"SETTEMP:%.1f",targetTemp);
			OLED_P8x16Str(0, 2,  text); 
		}  
	}
}


//字符串转数字函数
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

//字符串中得到PID函数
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
	targetTemp = getNum(buf);
	
	if( rxbuf[flag_rev_num++] == ',' ){
			for(i =0; i < 15 ; i++){
				buf[i] = 121; buf[i+1] = 121; buf[i+2] = 121;
				buf[i] = rxbuf[flag_rev_num]; flag_rev_num++;
				//printf("%c", buf[i]);
				if(rxbuf[flag_rev_num] == '-'){ break;}
			}
	}
	rPID.PWMLIMITE = getNum(buf);
	
	printf("qh-1-%.1f,%.1f,%.1f,%.1f,%.1f-ed", rPID.P, rPID.I, rPID.D, targetTemp, rPID.PWMLIMITE );
	OLED_P8x16Str(0,2," P:"); OLED_P8x16Num(32, 2, rPID.P, 1);
	OLED_P8x16Str(0,4," I:"); OLED_P8x16Num(32, 4, rPID.I, 1);
	OLED_P8x16Str(0,6," D:"); OLED_P8x16Num(32, 6, rPID.D, 1);
}


