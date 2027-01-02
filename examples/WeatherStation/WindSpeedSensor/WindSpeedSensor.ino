/*********************************************************************************
 *  MIT License
 *  
 *  Copyright (c) 2026 Gregg E. Berman
 *  
 *  https://github.com/HomeSpan/HomeSpan
 *  
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software and associated documentation files (the "Software"), to deal
 *  in the Software without restriction, including without limitation the rights
 *  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *  copies of the Software, and to permit persons to whom the Software is
 *  furnished to do so, subject to the following conditions:
 *  
 *  The above copyright notice and this permission notice shall be included in all
 *  copies or substantial portions of the Software.
 *  
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 *  
 ********************************************************************************/

#include "SpanCast.h"  

#define TEMP_HUM_DEVICE_ID      1   // 温湿度传感器的 SpanCast 设备 ID
#define WIND_SPEED_DEVICE_ID    2   // 风速传感器的 SpanCast 设备 ID
#define BAROMETER_DEVICE_ID     3   // 气压传感器的 SpanCast 设备 ID

#define UPDATE_FREQUENCY     8000   // 本机发送更新数据的时间间隔（毫秒）

// 声明指向 SpanCast 对象的全局指针，以便在 setup() 中创建对象并在 loop() 中使用它们。

SpanCast *barometerSensor;
SpanCast *tempHumSensor;

// 用一个结构体统一保存本机传感器和远程传感器的所有气象数据。
// 先填入默认初始值，并将各项数据的活跃标志设为 false，暂不显示这些数据。

struct WeatherData {
  struct {
    float temperature=-10;
    uint8_t humidity=30;
  } tempHum;
  boolean tempHumActive=false;
  
  uint8_t windSpeed=10;
  boolean windSpeedActive=false;

  char barometerMessage[64]="Steady";
  boolean barometerMessageActive=false;
} weatherData;

// 定义全局计时变量，用于判断下次发送数据的时间。

uint32_t updateTime=millis()-UPDATE_FREQUENCY;     // 利用无符号减法的回绕特性，使下方的计时逻辑在启动时即可触发。

//////////////////////

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.printf("\n\nSpanCast Version: %s\n",SpanCast::version());

  // 为本机配置 SpanCast，使用以下可选设置：
  //  * 将网络 ID 设为 4
  //  * 禁用全局加密
  //  * 设置信道掩码，将 WiFi 信道固定为 5

  SpanCast::configure(WIND_SPEED_DEVICE_ID,{.network=4,.encrypt=false,.channelMask=SpanCast::list({5})});

  // 为远程传感器创建 SpanCast 对象。注意，与温湿度传感器通信的链路已重新启用加密。

  tempHumSensor = new SpanCast(TEMP_HUM_DEVICE_ID,sizeof(weatherData.windSpeed),sizeof(weatherData.tempHum),{.encrypt=true});
  barometerSensor = new SpanCast(BAROMETER_DEVICE_ID,sizeof(weatherData.windSpeed),sizeof(weatherData.barometerMessage));

  // 将本机传感器数据的活跃标志设为 true。

  weatherData.windSpeedActive=true;

  Serial.printf("Wind Speed Sensor Ready.\n\n");
}

//////////////////////

void loop() {

  // 检查远程传感器是否有新数据。若有，先输出接收消息，再调用 displayData() 显示所有气象数据。

  if(barometerSensor->get(weatherData.barometerMessage)){
    Serial.printf("Received from Barometer Sensor: Barometer=%s\n",weatherData.barometerMessage);
    weatherData.barometerMessageActive=true;
    displayData();
  }

  if(tempHumSensor->get(&weatherData.tempHum)){
    Serial.printf("Received from Temp/Hum Sensor: Temp=%0.1f, Hum=%d\n",weatherData.tempHum.temperature,weatherData.tempHum.humidity);
    weatherData.tempHumActive=true;
    displayData();
  }

  // 如果到了更新本机传感器读数的时间……

  if(millis()-updateTime > UPDATE_FREQUENCY){

    // 更新本机数据并输出消息

    if(++weatherData.windSpeed>30)
      weatherData.windSpeed=10;

    Serial.printf("New Wind Speed Reading: %d\n",weatherData.windSpeed);

    // 将更新后的数据发送给其他传感器

    Serial.printf("Sending Wind Speed Reading to Temp/Hum Sensor... ");
    if(tempHumSensor->send(&weatherData.windSpeed))
      Serial.printf("Succeeded\n");
    else
      Serial.printf("Failed\n");

    Serial.printf("Sending Wind Speed Reading to Barometer Sensor... ");
    if(barometerSensor->send(&weatherData.windSpeed))
      Serial.printf("Succeeded\n");
    else
      Serial.printf("Failed\n");

    // 显示更新后的气象数据
  
    displayData();

    // 更新计时器

    updateTime=millis();        
  }

  // 检查标记为活跃的远程传感器。若已超过规定时间仍未收到新数据，则将该传感器标记为非活跃。

  if(weatherData.barometerMessageActive && !barometerSensor->isActive()){
    Serial.printf("Have not received data from Barometer Sensor in quite a while!\n");
    weatherData.barometerMessageActive=false;
  }

  if(weatherData.tempHumActive && !tempHumSensor->isActive()){
    Serial.printf("Have not received data from Temp/Hum Sensor in quite a while!\n");
    weatherData.tempHumActive=false;
  }
}

//////////////////////

void displayData(){

  // 显示所有气象数据。对于标记为非活跃的传感器，用 "---" 代替其读数。

  Serial.printf("\n---------------------------\n");

  if(weatherData.tempHumActive){
    Serial.printf("Temperature:  %0.1fC\n",weatherData.tempHum.temperature);
    Serial.printf("Humidity:     %d%%\n",weatherData.tempHum.humidity);
  } else {
    Serial.printf("Temperature:  ---\n");
    Serial.printf("Humidity:     ---\n");
  }

  if(weatherData.windSpeedActive)
    Serial.printf("Wind Speed:   %d km/hr\n",weatherData.windSpeed);
  else
    Serial.printf("Wind Speed:   ---\n");

  if(weatherData.barometerMessageActive)
    Serial.printf("Barometer:    %s\n",weatherData.barometerMessage);
  else
    Serial.printf("Barometer:    ---\n");

  Serial.printf("---------------------------\n\n");
}

//////////////////////

