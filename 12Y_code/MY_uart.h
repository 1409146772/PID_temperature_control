#ifndef __MY_UART_H
#define __MY_UART_H

//===================================================================================
// 数据结构定义
//===================================================================================

/**
 * @brief 传感器数据包结构体
 * @note  用于打包温湿度数据并通过串口发送
 */
typedef struct {
    uint8_t header;     ///< 包头 0xA5
    uint8_t temp_int;   ///< 温度整数部分
    uint8_t temp_frac;  ///< 温度小数部分
    uint8_t hum_int;    ///< 湿度整数部分  
    uint8_t hum_frac;   ///< 湿度小数部分
    uint32_t timestamp; ///< 时间戳（4字节）
    uint8_t footer;     ///< 包尾 0x5A
} SensorDataPacket_t;

void PackSensorData(uint8_t *buffer, float temperature, float humidity, uint32_t time_sec);

#endif
