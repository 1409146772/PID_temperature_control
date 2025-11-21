#include "stm32f10x.h"                  // Device header


//===================================================================================
// 函数定义
//===================================================================================

/**
 * @brief 打包传感器数据
 * @param[in,out] buffer     数据缓冲区指针
 * @param[in]     temperature 温度值
 * @param[in]     humidity   湿度值
 * @param[in]     time_sec   时间戳
 * @retval void
 * @note 将浮点型温湿度数据转换为特定格式并打包成数据包
 */
void PackSensorData(uint8_t *buffer, float temperature, float humidity, uint32_t time_sec)
{
    // 包头
    buffer[0] = 0xA5;
    
    // 温度数据转换（例如：26.50 -> 0x26 0x50）
    uint8_t temp_int = ((uint8_t)temperature)/10*16 + ((uint8_t)temperature)%10;
    uint8_t temp_frac = ((uint8_t)((temperature - (uint8_t)temperature) * 10)) * 16;
    buffer[1] = temp_int;   // 温度整数部分
    buffer[2] = temp_frac;  // 温度小数部分
    
    // 湿度数据转换（例如：55.3 -> 0x55 0x30）
    uint8_t hum_int = ((uint8_t)humidity)/10*16 + ((uint8_t)humidity)%10;
    uint8_t hum_frac = ((uint8_t)((humidity - (uint8_t)humidity) * 10)) * 16;
    buffer[3] = hum_int;    // 湿度整数部分
    buffer[4] = hum_frac;   // 湿度小数部分
    
    // 时间戳（大端序）
    buffer[9] = (time_sec >> 24) & 0xFF;  // 最高字节
    buffer[10] = (time_sec >> 16) & 0xFF;
    buffer[11] = (time_sec >> 8) & 0xFF;
    buffer[12] = time_sec & 0xFF;          // 最低字节
    
    // 包尾
    buffer[13] = 0x5A;
}
