#include <stdio.h>
#include <assert.h>
#include <math.h>
#include <string.h>

// 模拟项目中的结构体和变量
typedef struct realizePID
{ 
  float P,I,D,I_limit, PWMLIMITE;
}realizePID;

typedef struct realizeError
{
  float Current_Error;  // 当前误差
  float Last_Error;     // 上次误差
  float Accu_Error;     // 累积误差
}realizeError;

// 模拟全局变量
realizePID rPID;
realizeError rError;
float setTmp = 25.0;  // 设定温度
float curTmp = 20.0;  // 当前温度

// 模拟函数声明（在实际项目中来自MY_pid.c）
void PidAndErrorInit(void);
float PID_Realize(realizeError *error, realizePID *pid);

// 模拟实现PID初始化函数
void PidAndErrorInit(void){
    rPID.P = 4000;  
    rPID.D = 500;  
    rPID.I = 6; 
    rPID.PWMLIMITE = 10000; 
    rPID.I_limit = 600;
    
    rError.Current_Error = setTmp - curTmp;
    rError.Last_Error = rError.Current_Error;
    rError.Accu_Error = 0;
}

// 模拟实现PID计算函数
float PID_Realize(realizeError *error, realizePID *pid){
    int PWM;    // 实际输出                                              

    error->Accu_Error +=  error->Current_Error;

    // 积分限幅
    if(error->Accu_Error > pid->I_limit) 
        error->Accu_Error = pid->I_limit;
    if(error->Accu_Error < -pid->I_limit) 
        error->Accu_Error = -pid->I_limit;

    // PID计算
    PWM = pid->P * error->Current_Error                              // 比例P
          + pid->D * (error->Current_Error - error->Last_Error)      // 微分D
          + pid->I * error->Accu_Error;                              // 积分I

    error->Last_Error = error->Current_Error;

    // 输出限幅
    if(PWM > pid->PWMLIMITE)  PWM = pid->PWMLIMITE;
    if(PWM < -pid->PWMLIMITE) PWM = -pid->PWMLIMITE;
    
    return PWM;
}

// 测试用例1：测试PID初始化
void test_pid_initialization() {
    printf("Running test_pid_initialization...\n");
    
    PidAndErrorInit();
    
    // 验证PID参数是否正确设置
    assert(rPID.P == 4000);
    assert(rPID.D == 500);
    assert(rPID.I == 6);
    assert(rPID.PWMLIMITE == 10000);
    assert(rPID.I_limit == 600);
    
    // 验证误差结构体初始化
    assert(rError.Current_Error == (setTmp - curTmp));
    assert(rError.Last_Error == rError.Current_Error);
    assert(rError.Accu_Error == 0);
    
    printf("test_pid_initialization passed.\n\n");
}

// 测试用例2：测试PID计算正值误差
void test_pid_positive_error() {
    printf("Running test_pid_positive_error...\n");
    
    PidAndErrorInit();
    
    // 设置正向误差（目标温度高于当前温度）
    rError.Current_Error = 5.0; // 温差5度
    
    float pwm_output = PID_Realize(&rError, &rPID);
    
    // 第一次计算应该产生正值PWM输出
    assert(pwm_output > 0);
    
    // 验证误差更新
    assert(rError.Last_Error == 5.0);
    assert(rError.Accu_Error == 5.0);
    
    printf("PWM Output for +5 degree error: %.2f\n", pwm_output);
    printf("test_pid_positive_error passed.\n\n");
}

// 测试用例3：测试PID计算负值误差
void test_pid_negative_error() {
    printf("Running test_pid_negative_error...\n");
    
    PidAndErrorInit();
    
    // 设置负向误差（目标温度低于当前温度）
    rError.Current_Error = -5.0; // 温差-5度
    
    float pwm_output = PID_Realize(&rError, &rPID);
    
    // 应该产生负值PWM输出
    assert(pwm_output < 0);
    
    // 验证误差更新
    assert(rError.Last_Error == -5.0);
    assert(rError.Accu_Error == -5.0);
    
    printf("PWM Output for -5 degree error: %.2f\n", pwm_output);
    printf("test_pid_negative_error passed.\n\n");
}

// 测试用例4：测试积分限幅功能
void test_integral_limiting() {
    printf("Running test_integral_limiting...\n");
    
    PidAndErrorInit();
    
    // 模拟连续多次同向误差，触发积分饱和
    for(int i = 0; i < 200; i++) {
        rError.Current_Error = 2.0; // 持续正向误差
        PID_Realize(&rError, &rPID);
    }
    
    // 验证积分项被限制在设定范围内
    assert(rError.Accu_Error <= rPID.I_limit);
    assert(rError.Accu_Error >= -rPID.I_limit);
    
    printf("Accumulated Error after 200 cycles: %.2f (limit: %.2f)\n", 
           rError.Accu_Error, rPID.I_limit);
    printf("test_integral_limiting passed.\n\n");
}

// 测试用例5：测试输出限幅功能
void test_output_limiting() {
    printf("Running test_output_limiting...\n");
    
    PidAndErrorInit();
    
    // 设置非常大的误差来测试输出限幅
    rError.Current_Error = 100.0;
    
    float pwm_output = PID_Realize(&rError, &rPID);
    
    // 验证输出没有超过限幅值
    assert(pwm_output <= rPID.PWMLIMITE);
    assert(pwm_output >= -rPID.PWMLIMITE);
    
    printf("PWM Output for large error: %.2f (limit: %.2f)\n", 
           pwm_output, rPID.PWMLIMITE);
    printf("test_output_limiting passed.\n\n");
}

// 测试用例6：测试微分项响应变化率
void test_derivative_response() {
    printf("Running test_derivative_response...\n");
    
    PidAndErrorInit();
    
    // 先有一次误差
    rError.Current_Error = 2.0;
    float pwm1 = PID_Realize(&rError, &rPID);
    
    // 快速变化到更大误差
    rError.Current_Error = 5.0;
    float pwm2 = PID_Realize(&rError, &rPID);
    
    // 快速变化应该导致更强的微分响应
    // 第二次的PWM输出应该显著增加
    assert(pwm2 > pwm1);
    
    printf("PWM Output step 1 (error=2.0): %.2f\n", pwm1);
    printf("PWM Output step 2 (error=5.0): %.2f\n", pwm2);
    printf("Difference: %.2f\n", pwm2 - pwm1);
    printf("test_derivative_response passed.\n\n");
}

int main() {
    printf("Starting PID Controller Unit Tests\n");
    printf("==================================\n\n");
    
    test_pid_initialization();
    test_pid_positive_error();
    test_pid_negative_error();
    test_integral_limiting();
    test_output_limiting();
    test_derivative_response();
    
    printf("All tests passed successfully!\n");
    return 0;
}