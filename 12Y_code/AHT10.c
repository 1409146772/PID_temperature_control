/*
 * 立创开发板软硬件资料与相关扩展板软硬件资料官网全部开源
 * 开发板官网：www.lckfb.com
 * 技术支持常驻论坛，任何技术问题欢迎随时交流学习
 * 立创论坛：https://oshwhub.com/forum
 * 关注bilibili账号：【立创开发板】，掌握我们的最新动态！
 * 不靠卖板赚钱，以培养中国工程师为己任
 * Change Logs:
 * Date           Author       Notes
 * 2024-04-01     LCKFB-LP    first version
 */

#include "AHT10.h"
#include "gpio.h"
#include "stdio.h"
#include "systick.h"
#include "stm32f10x.h"
#include "stm32f10x_gpio.h"
#include "sysinc.h"

//IO方向设置
#define SDA_IN()  {GPIOB->CRL&=0X0FFFFFFF;GPIOB->CRL|=8<<28;}  // PB7 输入模式
#define SDA_OUT() {GPIOB->CRL&=0X0FFFFFFF;GPIOB->CRL|=3<<28;}  // PB7 输出模式

//IO操作函数	 
#define SCL    PBout(6)  // SCL 引脚 PB6
#define SDA    PBout(7)  // SDA 引脚 PB7	 
#define READ_SDA   PBin(7)   // 输入 SDA 引脚 PB7

//#define SCL=1; GPIO_SetBits(GPIOB,GPIO_Pin_6);
//#define SCL=0; GPIO_SetReBits(GPIOB,GPIO_Pin_6);
//#define SDA=1; GPIO_SetBits(GPIOB,GPIO_Pin_7);
//#define SDA=0; GPIO_SetReBits(GPIOB,GPIO_Pin_7);

float Temperature = 0;
float Humidity = 0;

/******************************************************************
 * 函 数 名 称：IIC_Start
 * 函 数 说 明：IIC起始时序
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void IIC_Start_AHT10(void)
{
        SDA_OUT();

        SDA=1;
        SCL=1;
        SYSTICK_DelayUs(4);

        SDA=0;
        SYSTICK_DelayUs(4);
        SCL=0;

}
/******************************************************************
 * 函 数 名 称：IIC_Stop
 * 函 数 说 明：IIC停止信号
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void IIC_Stop_AHT10(void)
{
        SDA_OUT();

        SCL=0;
        SDA=0;
        SYSTICK_DelayUs(4);

        SCL=1;
        SDA=1;
        SYSTICK_DelayUs(4);

}

/******************************************************************
 * 函 数 名 称：IIC_Send_Ack
 * 函 数 说 明：主机发送应答或者非应答信号
 * 函 数 形 参：0发送应答  1发送非应答
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void IIC_Send_Ack(unsigned char ack)
{
        SDA_OUT();
        SCL=0;
        SDA=0;
        SYSTICK_DelayUs(2);
        if(!ack) SDA=0;
        else     SDA=1;
        SCL=1;
        SYSTICK_DelayUs(2);
        SCL=0;
        SDA=1;
}

/******************************************************************
 * 函 数 名 称：I2C_WaitAck
 * 函 数 说 明：等待从机应答
 * 函 数 形 参：无
 * 函 数 返 回：0有应答  1超时无应答
 * 作       者：LC
 * 备       注：无
******************************************************************/
unsigned char I2C_WaitAck(void)
{
        char ack = 0;
        unsigned char ack_flag = 10;

        SDA=1;
                SYSTICK_DelayUs(1);
                SCL=1;
                SYSTICK_DelayUs(1);

        SDA_IN();
        SYSTICK_DelayUs(2);

        while( (READ_SDA==1) && ( ack_flag ) )
        {
                ack_flag--;
                SYSTICK_DelayUs(3);
        }

        if( ack_flag <= 0 )
        {
                IIC_Stop_AHT10();
                return 1;
        }
        else
        {
                SCL=0;
                SDA_OUT();
        }
                SDA=0;
        return ack;
}

/******************************************************************
 * 函 数 名 称：Send_Byte
 * 函 数 说 明：写入一个字节
 * 函 数 形 参：dat要写人的数据
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void Send_Byte(uint8_t dat)
{
        int i = 0;
        SDA_OUT();
        SCL=0;//拉低时钟开始数据传输

        for( i = 0; i < 8; i++ )
        {
                SDA=( (dat & 0x80) >> 7 );
                SYSTICK_DelayUs(1);
                SCL=1;
                SYSTICK_DelayUs(2);
                SCL=0;
                SYSTICK_DelayUs(2);
                dat<<=1;
        }
}

/******************************************************************
 * 函 数 名 称：Read_Byte
 * 函 数 说 明：IIC读时序
 * 函 数 形 参：无
 * 函 数 返 回：读到的数据
 * 作       者：LC
 * 备       注：无
******************************************************************/
unsigned char Read_Byte(void)
{
        unsigned char i,receive=0;
        SDA_IN();//SDA设置为输入
        for(i=0;i<8;i++ )
        {
                SCL=0;
                SYSTICK_DelayUs(2);
                SCL=1;
                SYSTICK_DelayUs(2);
                receive<<=1;
                if( READ_SDA )
                {
                        receive|=1;
                }
                SYSTICK_DelayUs(1);
        }
        SCL=0;
        return receive;
}

/******************************************************************
 * 函 数 名 称：AHT10Reset
 * 函 数 说 明：软件复位
 * 函 数 形 参：
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void AHT10Reset(void)
{
        IIC_Start_AHT10();
        Send_Byte(0x70);
        I2C_WaitAck();
        Send_Byte(0xba);
        I2C_WaitAck();
        IIC_Stop_AHT10();
}

/******************************************************************
 * 函 数 名 称：AHT10_GPIO_Init
 * 函 数 说 明：AHT10的引脚初始化
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LC
 * 备       注：无
******************************************************************/
void AHT10_GPIO_Init(void)
{
				GPIO_InitTypeDef GPIO_InitStructure;
				RCC_APB2PeriphClockCmd(	RCC_APB2Periph_GPIOB, ENABLE );	
					 
				GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7;
				GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD ;  																		 //推挽输出
				GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
				GPIO_Init(GPIOB, &GPIO_InitStructure);
				GPIO_SetBits(GPIOB,GPIO_Pin_6|GPIO_Pin_7); 																			

        SYSTICK_DelayMs(50);//延时50ms让传感器稳定
        IIC_Start_AHT10();
        Send_Byte(0x70);  //获取状态
        //初始化校准
        Send_Byte(0xe1);
        Send_Byte(0x08);
        Send_Byte(0x00);
        IIC_Stop_AHT10();
        SYSTICK_DelayMs(50);//延时50ms让传感器稳定
}

/**********************************************************
 * 函 数 名 称：AHT10_Read
 * 函 数 功 能：读取AHT10的温湿度数据
 * 传 入 参 数：无
 * 函 数 返 回：0读取成功
 * 作       者：LC
 * 备       注：无
**********************************************************/
unsigned char AHT10_Read(void)
{
        char timeout = 0;
        unsigned char buff[6] = {0};
        unsigned int dat = 0;

        IIC_Start_AHT10();//起始信号
        Send_Byte(0X38<<1 | 0);                  //器件地址+写命令
        I2C_WaitAck();                //等待传感器应答
        Send_Byte(0XAC);//寄存器地址：触发测量命令
        I2C_WaitAck();//等待传感器应答

        Send_Byte(0X33);//发送数据位
        I2C_WaitAck();//等待传感器应答

        Send_Byte(0X00);//发送数据位
        I2C_WaitAck();//等待传感器应答

        IIC_Stop_AHT10();        //停止信号

        do{
                        SYSTICK_DelayMs(1);//超时判断，等待传感器采集数据
                        timeout++;
                        IIC_Start_AHT10();//重新发送起始信号
                        Send_Byte(0X71);//器件地址+写命令
        }while( I2C_WaitAck() == 1 && timeout < 5 );

        buff[0] = Read_Byte();//读取状态字
        IIC_Send_Ack(0);//主机发送应答

        buff[1] = Read_Byte();//湿度高8位数据
        IIC_Send_Ack(0);//主机发送应答

        buff[2] = Read_Byte();//湿度低8位数据
        IIC_Send_Ack(0);//主机发送应答

        buff[3] = Read_Byte();
        IIC_Send_Ack(0);//主机发送应答

        buff[4] = Read_Byte();
        IIC_Send_Ack(0);//主机发送应答

        buff[5] = Read_Byte();
        IIC_Send_Ack(1);//主机发送应答

        IIC_Stop_AHT10();//停止信号

        SYSTICK_DelayMs(20);

        //高位在前
        dat = (((buff[1]<<12) | (buff[2]<<4)) | (buff[3]>>4));
        Humidity = dat / 1048576.0 * 100.0;

        dat = 0;
        dat = ((buff[3] &0x0F) << 16 ) | ( buff[4] << 8) | buff[5];
        Temperature = (dat/1048576.0) * 200 - 50;

        AHT10Reset();                // AHT10复位
        AHT10_GPIO_Init();        // GPIO重新初始化


				OLED_P8x16Num(0, 0, buff[1], 1); OLED_P8x16Num(40, 0,  buff[2] , 1);
        return 0;
}

/**********************************************************
 * 函 数 名 称：Get_Temperature
 * 函 数 功 能：获取采集后的温度数据
 * 传 入 参 数：无
 * 函 数 返 回：温度数据，单位℃
 * 作       者：LC
 * 备       注：必须先采集与数据，否则返回0或者之前的数据
**********************************************************/
float Get_Temperature(void)
{
        return Temperature;
}

/**********************************************************
 * 函 数 名 称：Get_Humidity
 * 函 数 功 能：获取采集后的湿度数据
 * 传 入 参 数：无
 * 函 数 返 回：湿度数据，单位%RH
 * 作       者：LC
 * 备       注：必须先采集与数据，否则返回0或者之前的数据
**********************************************************/
float Get_Humidity(void)
{
        return Humidity;
}