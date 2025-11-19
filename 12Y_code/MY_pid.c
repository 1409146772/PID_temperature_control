#include "sysinc.h"
#include "my_pid.h"
#include "my_oled_show.h"
//===================================================================================
// PID和Error参数初始化函数
//===================================================================================
void PidAndErrorInit(void){
	rPID.P = 4000;  
	rPID.D = 500;  
	rPID.I = 6; 
	rPID.PWMLIMITE = MAX_TMP_PWM; 
	rPID.I_limit = 600;
	rError.Current_Error = setTmp - curTmp;
	rError.Last_Error = rError.Current_Error;
}

/* 
 *  @brief         增量式PID
 *  @since         v1.0
 *  @error         误差参数
 *  @pid           PID参数
 *  @curPlace      当前位置
 *  @tarPoint      目标位置 
 */
float PID_Realize( realizeError *error, realizePID *pid){
 
	int PWM;    //实际输出                                              
	
	error->Accu_Error +=  error->Current_Error;
 
	error->Accu_Error = error->Accu_Error > pid->I_limit ?  pid->I_limit:error->Accu_Error;//积分限幅
  error->Accu_Error = error->Accu_Error < -pid->I_limit ? -pid->I_limit:error->Accu_Error;
	
	PWM =     pid->P * error->Current_Error                           //比例P
			      + pid->D * (error->Current_Error - error->Last_Error)   //微分D
            + pid->I * error->Accu_Error;;                                 //积分I
	
	error->Last_Error = error->Current_Error;		  	                  // 更新上次误差
	if(PWM > pid->PWMLIMITE)  PWM = pid->PWMLIMITE;
	if(PWM < -pid->PWMLIMITE) PWM = -pid->PWMLIMITE;
	return PWM;	// 返回实际值 
}

//===================================================================================
// 获取命令参数函数
//===================================================================================
void getPraVue(void){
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
void getPID(void){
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
}
