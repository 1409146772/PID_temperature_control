#include <stdio.h>
#include <assert.h>
#include <string.h>

// 模拟DHT11数据处理相关变量和函数
float temperature = 0;
float humidity = 0;

// 模拟DHT11读取的数据格式（40位数据）
// 假设收到的数据为: humidity(8bit整数) + humidity(8bit小数) + 
//                 temperature(8bit整数) + temperature(8bit小数) + checksum(8bit)
unsigned long long simulate_dht11_data(float hum_int, float hum_dec, float temp_int, float temp_dec) {
    unsigned long long val = 0;
    unsigned char verify_num = 0;
    
    // 构造40位数据
    val |= ((unsigned char)hum_int) << 32;     // 湿度整数部分
    val |= ((unsigned char)hum_dec) << 24;     // 湿度小数部分
    val |= ((unsigned char)temp_int) << 16;    // 温度整数部分
    val |= ((unsigned char)temp_dec) << 8;     // 温度小数部分
    
    // 计算校验和
    verify_num = (unsigned char)hum_int + (unsigned char)hum_dec + 
                 (unsigned char)temp_int + (unsigned char)temp_dec;
    val |= verify_num;
    
    return val;
}

// 模拟从DHT11读取数据的函数（简化版）
unsigned int DHT11_Read_Data_Simulation(unsigned long long raw_data)
{
    unsigned char verify_num = 0;
    
    // 提取校验和
    verify_num = (raw_data >> 32) + ((raw_data >> 24) & 0xff) + 
                 ((raw_data >> 16) & 0xff) + ((raw_data >> 8) & 0xff);
    
    // 校验
    if(verify_num != (raw_data & 0xff)) {
        // 校验失败
        return 0;
    } else {
        // 校验成功，解析数据
        humidity = ((raw_data >> 32) & 0xff);  // 湿度整数部分
        float hum_decimal = ((raw_data >> 24) & 0xff);  // 湿度小数部分
        humidity = humidity + hum_decimal * 0.1;
        
        temperature = ((raw_data >> 16) & 0xff);  // 温度整数部分
        float temp_decimal = ((raw_data >> 8) & 0xff);  // 温度小数部分
        temperature = temperature + temp_decimal * 0.1;
        
        return 1; // 成功
    }
}

// 获取温度
float Get_temperature(void) {
    return temperature;
}

// 获取湿度
float Get_humidity(void) {
    return humidity;
}

// 测试用例1：测试正常温湿度数据读取
void test_normal_dht11_reading() {
    printf("Running test_normal_dht11_reading...\n");
    
    // 模拟DHT11返回的数据：温度25.3℃，湿度60.0%
    unsigned long long test_data = simulate_dht11_data(60, 0, 25, 3);
    
    unsigned int result = DHT11_Read_Data_Simulation(test_data);
    
    // 验证读取成功
    assert(result != 0);
    
    // 验证温度和湿度值
    assert(Get_temperature() == 25.3f);
    assert(Get_humidity() == 60.0f);
    
    printf("Temperature: %.1f°C, Humidity: %.1f%%\n", Get_temperature(), Get_humidity());
    printf("test_normal_dht11_reading passed.\n\n");
}

// 测试用例2：测试边界值（高温高湿）
void test_extreme_dht11_reading() {
    printf("Running test_extreme_dht11_reading...\n");
    
    // 模拟极端情况：温度50.0℃，湿度90.0%
    unsigned long long test_data = simulate_dht11_data(90, 0, 50, 0);
    
    unsigned int result = DHT11_Read_Data_Simulation(test_data);
    
    assert(result != 0);
    assert(Get_temperature() == 50.0f);
    assert(Get_humidity() == 90.0f);
    
    printf("Temperature: %.1f°C, Humidity: %.1f%%\n", Get_temperature(), Get_humidity());
    printf("test_extreme_dht11_reading passed.\n\n");
}

// 测试用例3：测试低温低湿情况
void test_low_dht11_reading() {
    printf("Running test_low_dht11_reading...\n");
    
    // 模拟极端情况：温度0.0℃，湿度10.5%
    unsigned long long test_data = simulate_dht11_data(10, 5, 0, 0);
    
    unsigned int result = DHT11_Read_Data_Simulation(test_data);
    
    assert(result != 0);
    assert(Get_temperature() == 0.0f);
    assert(Get_humidity() == 10.5f);
    
    printf("Temperature: %.1f°C, Humidity: %.1f%%\n", Get_temperature(), Get_humidity());
    printf("test_low_dht11_reading passed.\n\n");
}

// 测试用例4：测试校验和错误的情况
void test_dht11_checksum_error() {
    printf("Running test_dht11_checksum_error...\n");
    
    // 创建带错误校验和的数据
    unsigned long long val = 0;
    val |= 60ULL << 32;   // 湿度整数部分
    val |= 0ULL << 24;    // 湿度小数部分
    val |= 25ULL << 16;   // 温度整数部分
    val |= 3ULL << 8;     // 温度小数部分
    val |= 0xFF;          // 错误的校验和
    
    unsigned int result = DHT11_Read_Data_Simulation(val);
    
    // 应该返回0表示校验失败
    assert(result == 0);
    
    printf("Checksum error detected correctly.\n");
    printf("test_dht11_checksum_error passed.\n\n");
}

// 测试用例5：测试浮点精度
void test_dht11_precision() {
    printf("Running test_dht11_precision...\n");
    
    // 模拟精确到小数点后一位的数据
    unsigned long long test_data = simulate_dht11_data(45, 7, 22, 8);
    
    unsigned int result = DHT11_Read_Data_Simulation(test_data);
    
    assert(result != 0);
    // 注意：DHT11只支持整数，小数部分是0.x的形式
    assert(Get_temperature() == 22.8f);
    assert(Get_humidity() == 45.7f);
    
    printf("Temperature: %.1f°C, Humidity: %.1f%%\n", Get_temperature(), Get_humidity());
    printf("test_dht11_precision passed.\n\n");
}

int main() {
    printf("Starting DHT11 Sensor Data Processing Unit Tests\n");
    printf("================================================\n\n");
    
    test_normal_dht11_reading();
    test_extreme_dht11_reading();
    test_low_dht11_reading();
    test_dht11_checksum_error();
    test_dht11_precision();
    
    printf("All DHT11 tests passed successfully!\n");
    return 0;
}