/*********************************************************************************
 *  MIT License
 *  
 *  Copyright (c) 2026 Gregg E. Berman
 *  
 *  https://github.com/HomeSpan/SpanCast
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


/////////////////////////////////////////////////
//                                             //
//    SpanCast：基本发送端示例                 //
//    -----------------------------------      //
//                                             //
//    * 本机每隔 5 秒                          //
//        向另一台设备发送一次                 //
//        整数计数值                           //
//                                             //
/////////////////////////////////////////////////

#include "SpanCast.h"

void setup(){

  Serial.begin(115200);
  delay(2000);

  Serial.printf("\n\nSpanCast Basic Transmitter Example\n\n");

  int counter=0;                                // 定义并初始化一个整数计数器
  SpanCast::configure(3);                       // 配置 SpanCast，将本机的设备 ID 设为 3
  SpanCast myLink(5, sizeof(counter), 0);       // 创建 SpanCast 对象，建立通往设备 ID 为 5 的对端的链路

  do {
    Serial.printf("Transmitting counter=%d to other device...",counter);

    boolean status = myLink.send(&counter);   // 发送计数值并保存返回的状态

    if(status)                                // 根据返回状态显示发送成功或失败
      Serial.printf("Success!\n");
    else
      Serial.printf("Failed!\n");

    counter++;                                // 计数器加 1
    delay(5000);                              // 延时 5 秒
  } while(1);                                 // 无限循环
}

void loop() {}                                          // loop() 函数中无需执行任何操作
