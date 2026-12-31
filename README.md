# SpanCast：轻松实现点对点消息通信

SpanCast 是一套面向 ESP32 设备的轻量级点对点消息通信系统，简单易用。它以可直接使用的库形式集成在 [Arduino-ESP32 Core](https://github.com/espressif/arduino-esp32) 环境中，让你能直接在 Arduino IDE 中编写程序。SpanCast 基于乐鑫（Espressif）的 ESP-NOW 协议，利用 ESP32 设备自身的 WiFi 无线模块，在设备间直接双向传输长度固定的短消息，*无需中心 WiFi 网络*。

### SpanCast 的主要功能

* **自动管理信道**

  * 确保所有设备同步到同一 WiFi 信道
  * 可按需限制允许使用的信道
  * 支持在使用 SpanCast 进行点对点通信的同时连接中心 WiFi 网络，以访问互联网
* **简洁的网络拓扑**
  * 可为每台设备配置唯一的 SpanCast 设备 ID
  * 可选择指定唯一的网络 ID，将 SpanCast 设备划分到不同网络中
  * 用户*无需*知道任何设备的 MAC 地址，也无需将 MAC 地址硬编码到程序中
* **自动管理消息传输**
  * 内置数据队列，队列深度由用户指定
  * 支持 ESP-NOW 原生消息加密
  * 即使消息未加密，也会额外验证消息的真实性，以增强安全性
  * 内置去重机制，防止因未收到确认而重发消息时重复触发提醒
* **在 [Arduino-ESP8266 Core](https://github.com/esp8266/arduino) 环境下全面支持旧款 ESP8266 设备**

此外……

* **SpanCast 已针对 [HomeSpan](https://github.com/HomeSpan/HomeSpan) 做了优化，两者可以无缝配合**

  * 可基于 ESP32 创建自定义的独立传感器和控制器，直接接入 Apple HomeKit
  * 得益于 ESP-NOW 的低功耗，这些设备可以*使用电池供电*

### SpanCast 当前版本

| 正式版 | **1.0.0** |
|:---:|:---:|
| 发布日期| **2026 年 11 月 27 日** |
| 支持的 ESP32 芯片 | **ESP32, S2, S3, C3, C5, C6** 
| [Arduino-ESP32 Core](https://github.com/espressif/arduino-esp32) 最低版本要求 | **3.3.0** | 
| 已通过 SpanCast 全面测试的最新 Core 版本 | **4.0.0** |

*对于旧款 ESP8266 芯片，请使用 [Arduino-ESP8266 Core](https://github.com/esp8266/arduino) 的最终版本 3.1.2（可在 Arduino IDE 中获取）*

# SpanCast 快速入门

SpanCast 由一个 C++ *类*实现，同时提供类级静态函数和对象级非静态方法。  要使用 SpanCast，只需在程序开头添加 `#include "SpanCast.h"`。

## 第 1 步：配置 SpanCast 并分配 SpanCast *设备 ID*

在创建 SpanCast 对象之前，需要先配置 SpanCast，并为本机分配一个唯一的 16 位 SpanCast *设备 ID*。  SpanCast 使用该 ID 指定消息的目标设备，并识别所收消息来自哪台 SpanCast 设备。  要配置 SpanCast 并设置*设备 ID*，请调用静态函数 `SpanCast::configure(deviceID)`，其中 **deviceID** 是你要分配给本机的*设备 ID*。

## 第 2 步：创建一个或多个 SpanCast 对象

配置完成后，即可创建 SpanCast 对象。每个 SpanCast 对象代表本机与另一台设备之间的一条双向通信链路。要创建 SpanCast 对象（即“链路”），请使用构造函数 `SpanCast(deviceID, sendSize, receiveSize)`。其中，**deviceID** 是**链路另一端**远程设备的*设备 ID*，*sendSize* 是计划发送给该设备的每条消息的大小（字节），*receiveSize* 是预计从该设备接收的每条消息的大小（字节）。

受 ESP-NOW 协议的消息长度限制，**sendSize** 和 **receiveSize** 在 ESP32 设备上的最大允许值为 1434 字节，在 ESP8266 设备上为 214 字节。[^maxSize]  ESP32 与 ESP8266 之间传输消息时，采用较低的上限，即 214 字节。

如果不打算通过此链路向其他设备发送消息，可以将 **sendSize** 设为零。  同样，如果不打算通过此链路接收其他设备的消息，可以将 **receiveSize** 设为零。  但同一条链路的 **sendSize** 和 **receiveSize** 不能同时设为零，否则创建此对象就没有意义了。

[^maxSize]: ESP32 使用的 ESP-NOW v2 协议将每条消息的应用数据量限制为 1470 字节。  ESP8266 使用的 ESP-NOW v1 协议将该上限设为 250 字节。  SpanCast 需要从每条消息中预留 36 字节，分别用于 32 字节的 HMAC 签名和 4 字节的一次性值（nonce），因此每条消息可承载的用户数据在 ESP32 上最多为 1434 字节，在 ESP8266 上最多为 214 字节。

## 第 3 步：发送和接收 SpanCast 数据消息

创建 SpanCast 对象后，只需调用该对象的 `send(void *data)` 方法，即可将指针 **data** 指向的数据从本机发送到链路另一端的设备。  如果发送成功，`send()` 方法返回 `true`，否则返回 `false`。

要接收链路另一端设备的数据，只需调用相应 SpanCast 对象的 `get(void *dataBuf)` 方法。  如果有来自该设备的数据可供读取，`get()` 会返回 `true`，并将收到的消息复制到指针 **dataBuf** 指向的变量中。  如果没有来自该设备的可读数据，`get()` 则返回 `false`，且 **dataBuf** 指向的内容保持不变。  在循环中反复调用 `get()`，就能轻松“轮询”其他 SpanCast 设备发往本机的消息。

## 基本的发送端和接收端示例

仅使用上述功能，就能编写一对程序，让一台设备每隔 5 秒向另一台设备发送一个简单的整数计数值。  在本示例中，将发送端的*设备 ID* 设为 3，接收端的*设备 ID* 设为 5。  以下是发送端的程序：

```C++
#include "SpanCast.h"

void setup(){

  Serial.begin(115200);
  delay(2000);

  Serial.printf("\n\nSpanCast Basic Transmitter Example\n\n");

  int counter=0;                                // define and initialize a simple integer counter
  SpanCast::configure(3);                       // configure SpanCast and set Device ID=3
  SpanCast myLink(5, sizeof(counter), 0);       // construct SpanCast object with link to device with Device ID=5

  do {
    Serial.printf("Transmitting counter=%d to other device...",counter);

    boolean status = myLink.send(&counter);   // transmit counter and save the returned status

    if(status)                                // indicate whether transmission succeeded or failed
      Serial.printf("Success!\n");
    else
      Serial.printf("Failed!\n");

    counter++;                                // increment counter
    delay(5000);                              // delay 5 seconds
  } while(1);                                 // repeat indefinitely
}

void loop() {}                                          // nothing is needed in the loop() function
```

以下是接收端的程序：

```C++
#include "SpanCast.h"

void setup(){

  Serial.begin(115200);
  delay(2000);

  Serial.printf("\n\nSpanCast Basic Receiver Example\n\n");

  int counter;                                  // define a simple integer counter (no need to initialize)
  SpanCast::configure(5);                       // configure SpanCast and set Device ID=5
  SpanCast myLink(3, 0, sizeof(counter));       // construct SpanCast object with link to device with Device ID=3

  do {
    if( myLink.get(&counter) )                                              // check if a message has been received from the other device     
      Serial.printf("Received counter=%d from other device...",counter);    // if so, print it
  } while(1);                                   // repeat indefinitely
}

void loop() {}                                  // nothing is needed in the loop() function
```

请注意两个程序中 SpanCast 构造函数的区别。  发送端的第二个参数 **sendSize** 设为计数器所占的字节数，第三个参数 **receiveSize** 设为零。  接收端的 **sendSize** 设为零，而 **receiveSize** 设为计数器所占的字节数。

> [!TIP]
> 这两个程序均随 SpanCast 库提供，可在 Arduino IDE 的 *File → Examples → SpanCast → Basic* 菜单下找到。

# SpanCast 可选设置

SpanCast 提供多种可选设置，用于调整系统的默认行为。为了便于使用，所有影响 SpanCast 全局行为的设置都封装在同一个结构体 `SpConfig_t` 中，可作为可选的*第二个*参数传给 `SpanCast::configure()`。该结构体及各项设置未指定时的默认值如下：

```C++
struct SpConfig_t {
  uint8_t network=1;
  String password="spancast123";
  boolean encrypt=true;
  uint16_t channelMask=0;
  uint8_t numTries=3;
}
```
同样，所有影响特定 SpanObject 行为的设置都封装在同一个结构体 `SpCast_t` 中，可作为可选的*第四个*参数传给 `SpanCast()` 构造函数。  该结构体及各项设置未指定时的默认值如下：

```C++
struct SpCast_t {
  boolean encrypt=false;
  size_t queueDepth=0;
  uint32_t timeout=60000;
}
```

请注意，*无需*先为这些结构体单独创建实例，再将其作为可选参数传给相应函数。  SpanCast 允许直接向各函数传入用花括号括起来的指定初始化器列表，只需写出要更改的设置。  例如：

```C++
// using designated initializers to specify optional settings:

SpanCast::configure(3, { .password="MyPassword", .numTries=2 } );
SpanCast remoteDevice(5, sizeof(int), 0, { .queueDepth=2 } );
```

请记住，在 C++ 中，指定初始化器的顺序*必须*与成员在结构体定义中的声明顺序一致。  可以跳过一些设置（此时采用上面的默认值），但如果顺序颠倒（例如先指定 **numTries**，再指定 **password**），就会导致编译错误。

## 调用 `SpanCast::configure()` 时的可选设置

以下各节详细介绍全局设置结构体 `SpConfig_t`，它可作为可选的第二个参数传给 `SpanCast::configure()`。

### SpanCast 网络 ID（*network* 设置）

通过 **network** 参数将设备的*网络 ID* 从默认值 1 改为其他任意 8 位数值，即可创建逻辑上相互独立的 SpanCast 网络。  同一*网络 ID* 下的所有设备必须具有唯一的 SpanCast *设备 ID*，而不同*网络 ID* 下的设备可以使用相同的设备 ID。

例如，假设有一组 5 台设备用作温度传感器，另一组 5 台设备用作远程按钮。只要这两组设备之间*无需*通过 SpanCast 互相通信，就可以将其中一组的*网络 ID* 改为 2（或其他值），这样两组设备都可以使用 1–5 作为*设备 ID*，无需担心冲突。

请注意，通过 `configure()` 更改 **network** 设置会影响本机的*网络 ID* 以及程序中构造的所有 SpanCast 对象。  对 SpanCast 对象调用 `send()` 时，SpanCast 会结合该对象对应的*设备 ID* 和程序中分配的*网络 ID* 来确定发送目标并接收传入的消息。无论*设备 ID* 如何设置，网络 ID 不同的设备之间都无法收发消息。

### SpanCast 加密（*password* 和 *encrypt* 设置）

默认情况下，SpanCast 将底层 ESP-NOW 协议配置为加密所有传输的消息。  默认密码为 "spancast123"，你可以（也应该）在调用 `configure()` 时设置 **password** 参数，将其改为只有自己知道的密码。  也可在调用 `configure()` 时将 **encrypt** 参数设为 `false`，为程序中构造的所有 SpanCast 对象完全禁用加密。

加密除了能明显提高安全性，还会影响消息传输成功或失败的判定，以及 SpanCast 如何在发送端和接收端报告传输结果。两端的行为有一些重要区别。  

如前所述，使用 `send()` 通过 SpanCast 链路发送消息时，传输成功会返回 `true`，失败则返回 `false`。  但此状态仅表示发送端是否收到了接收端在传输层发出的底层确认，表明接收端确实收到了预期的全部字节。  接收端先发出确认，随后才检查消息本身、判断是否加密并尝试解密。  因此，即使接收端无法解密或正确处理收到的消息（例如没有匹配的 SpanCast 链路来接收消息），`send()` 仍会返回 `true`。   只有当目标接收设备未通电、超出发送设备的通信范围，或收发两端的 WiFi 信道自动同步失败（见下一节）时，`send()` 才会返回 `false`。

从成功收到消息的接收端来看，WiFi 传输层先向发送端发回确认响应，表示已收到消息（从而使发送端的 `send()` 返回 `true`），随后底层 ESP-NOW 协议才会检查消息本身。

如果收到的消息标记为已加密，ESP-NOW 会尝试使用调用 `configure()` 时设置的 SpanCast **password** 解密消息。  解密成功后，ESP-NOW 将解密后的消息交给 SpanCast 进一步处理。  如果 **password** 错误，或接收端的 SpanCast 链路未启用加密，导致 ESP-NOW 无法解密消息，ESP-NOW 会*静默失败*，不会向 SpanCast 提供任何失败提示（这是 ESP-NOW 协议的一个局限）。  因此，首次测试新的 SpanCast 网络时，可以考虑在所有设备上*暂时*禁用加密，以确保 ESP-NOW 始终将消息交给 SpanCast，便于利用 SpanCast 丰富的诊断信息（下文详述）进行调试。

如果收到的消息标记为未加密，无论接收设备是否启用了加密，甚至无论是否已创建相应的 SpanCast 链路对象来接收消息，ESP-NOW 都会自动将消息交给 SpanCast 进一步处理。  SpanCast 能妥善处理这些情况及其他情况，并通过详细的诊断信息报告相关问题。

然而，ESP-NOW 不会告知 SpanCast 所传递的消息原本就未加密，还是原本已加密且已成功解密。因此，SpanCast 无法判断配置为加密的链路是否收到了未加密的消息。为应对这一潜在的安全隐患，SpanCast 为每条发出的消息增加了一层独立的消息认证。  每当收到消息时，SpanCast 都会检查消息内嵌的认证数据。如果认证失败，就会报告诊断警告并丢弃该消息，停止后续处理。  这意味着无论是否启用加密，`get()` 函数都只会返回通过 SpanCast 认证的消息。

> [!IMPORTANT]
> SpanCast 用于消息认证的密钥由调用 `configure()` 时设置的 **password** 派生而来。因此，即使禁用了加密，也只有 **password** 设置一致的设备之间才能成功传递消息。

### WiFi 信道自动同步（*channelMask* 和 *numTries* 设置）

2.4 GHz WiFi 网络使用编号为 1–14 的 14 个相互重叠的信道，可用信道受地区限制。北美地区通常允许使用信道 1–11，北美以外地区可以使用信道 1–13，日本在某些情况下还允许使用信道 14。  为确保一台设备能够可靠接收另一台设备发送的 WiFi 信号，两台设备的 WiFi 无线模块必须设置为同一信道。[^wifi]

[^wifi]: 如果两台设备距离很近，即使 WiFi 信道相差一到两个编号（例如信道 5 和 6），消息也可能成功送达。  不过，接收质量会降低。  为获得最佳的信号质量和覆盖范围，应始终将设备设为同一信道。

默认情况下，SpanCast 不会更改设备使用的 WiFi 信道。  调用 `send()` 和 `get()` 方法时，SpanCast 会在当时设定的 WiFi 信道上发送和监听数据。  对于要接入中心 WiFi 网络的 SpanCast 设备（例如通过 `WiFi.begin()` 连接），这种设置最为合适，因为 WiFi 库本身会负责设置信道，使设备与中心网络的 WiFi 路由器保持信道同步。  此时，SpanCast 直接使用 WiFi 库选定的信道。

SpanCast 还可以在每次调用 `send()` 方法时动态切换设备 WiFi 无线模块的信道，尝试与接收设备的 WiFi 信道匹配。  如果某台 SpanCast 设备自身未连接中心 WiFi 网络，却需要向已接入该网络的另一台 SpanCast 设备发送数据，就适合启用这个选项。

调用 `configure()` 时，将可选参数 **channelMask** 设为非零值即可启用此功能。  **channelMask** 是一个 16 位掩码，用于指定 SpanCast 发送消息时可使用的信道。  对于 **channelMask** 中的第 N 位（N 为 1 至 14），如果该位*已置位*，SpanCast 就会尝试通过 WiFi 信道 N 发送消息。  如果第 N 位*未置位*，SpanCast 就不会使用该信道。  例如，将 **channelMask** 设为 64（0x0040），表示只使用 WiFi 信道 6。  将 **channelMask** 设为 4094（0x0FFE），则表示可以使用信道 1–11 中的任意一个。请注意，由于不存在 WiFi 信道 0 和 15，**channelMask** 的第 0 位和第 15 位不起作用，通常保留为零。

启用自动同步后，每次使用 `send()` 发送消息时都会执行 WiFi 信道自动同步。  SpanCast 首先尝试使用当前设定的 WiFi 信道发送消息。  如果发送成功，`send()` 就会退出并返回 `true`。  如果发送失败，SpanCast 会在同一信道上重试。  SpanCast 会不断重发消息，直至成功或尝试次数达到 **numTries** 指定的值。该参数默认为 3，可在调用 `configure()` 时设为任意大于零的值。[^numTries]

[^numTries]: 如果将 **numTries** 设为零，SpanCast 会在调用 `configure()` 时将其重设为 1

如果尝试 **numTries** 次后仍未发送成功，SpanCast 会根据 **channelMask** 参数，将 WiFi 无线模块切换到下一个允许的信道，并重复上述过程。  这样，SpanCast 会循环尝试 **channelMask** 允许的所有 WiFi 信道，直到发送成功或每个允许的信道都至少尝试过一次。  例如，若 **channelMask** 仅允许信道 {1,3,5,6,9}，而调用 `send()` 时的 WiFi 信道恰好为 5，SpanCast 就会先尝试信道 5，再依次尝试 6、9、1，最后是 3。  一旦发送成功，`send()` 就会将当前信道保存到非易失性存储（NVS）中，退出并返回 `true`。  这样，即使设备断电后重新上电，下次调用 `send()` 时也会使用最近一次发送成功的信道。[^channelStartup]  只要接收设备不更改所用信道，后续调用 `send()` 时通常无需再逐个探测信道。

[^channelStartup]: 只要 **channelMask** 非零，SpanCast 就会在调用 `configure()` 时读取非易失性存储（NVS）中保存的上次所用 WiFi 信道，并将 WiFi 信道设为该值。只有一种例外：如果当前 **channelMask** 不允许使用该信道，SpanCast 就会改用 **channelMask** 允许的编号最小的信道。  例如，修改程序以缩小 **channelMask** 允许的信道范围后，原先使用并保存到 NVS 中的信道可能不再被允许。

不过，如果尝试信道 3（本例中 **channelMask** 允许的最后一个信道）后仍然发送失败，SpanCast 就会将信道恢复到起始值 5，结束 `send()` 并返回 `false`。

#### *channelMask* 设置的应用场景

最常见的网络拓扑是将一台或多台独立的 SpanCast 设备用作远程传感器，向已连接中心 WiFi 网络的 SpanCast 中心设备发送数据。该中心设备还可能连接到 HomeKit，或者仅运行一个 Web 服务器来显示远程传感器的读数。  在这种拓扑中，连接中心 WiFi 网络的设备应将 **channelMask** 设为零，或直接省略该设置（默认值为零）。  其他所有设备的 **channelMask** 应设为覆盖所在地区允许的全部信道。  这样，每台远程设备向中心设备发送数据时，都会自动将自己的 WiFi 信道与中心设备同步。  最终所有设备都会同步到同一个 WiFi 信道，使各远程设备之间也能通过 SpanCast 直接传输数据。 

如果网络中的设备*均未*连接中心 WiFi 网络，则有多种配置方式可供选择：

1. 选定一个 WiFi 信道，并将每台设备的 **channelMask** 设置为仅允许该信道。  每台设备始终只在该信道上发送和监听消息。  这种配置的优点是设备之间无需同步信道，因此即使某些设备只接收数据、从不发送数据（这种设备没有机会主动与其他设备同步），也不会受到影响。  缺点是如果想改用其他信道，需要逐台更新 **channelMask** 并重新上传使用新值的程序。

1. 任选一台设备作为信道同步的“基准设备”。为网络选定一个 WiFi 信道，仅在基准设备上将 **channelMask** 设置为只允许该信道。  然后，将其他所有设备的 **channelMask** 设置为覆盖所在地区允许的全部信道。  这种配置的优点是只需在一台设备上设置信道，其他所有设备都会自动同步到该信道。  如果日后想更换信道，只需更新基准设备上的程序，其他设备下次向基准设备发送数据时就会重新同步到新信道。  其局限在于，每台设备都必须向基准设备发送数据，或者至少向另一台会向基准设备发送数据的设备发送数据，依此类推，形成通往基准设备的发送路径。

1. 任选一台设备作为信道同步的“基准设备”，但不指定该设备的 **channelMask**。  然后，将其他所有设备的 **channelMask** 设置为覆盖所在地区允许的全部信道。  这种配置与上一种基本相同，区别在于基准设备的 WiFi 信道由 Arduino-ESP32 Core 的默认启动值决定（通常为信道 1），无需手动指定。

1. 所有设备均不指定 **channelMask**，这样每台设备都会使用 Arduino-ESP32 Core 确定的同一默认启动值（通常为信道 1）。  上文的基本发送端和接收端示例采用的就是这种方法。

#### 其他注意事项

* 只有设备发送数据时才会进行 WiFi 信道同步。  如果某台 SpanCast 设备只接收数据，又*不是*基准设备（即信道固定或信道由中心 WiFi 网络单独控制的设备），就无法将自身信道与网络中的其他设备同步。  这种情况下，应创建一个占位变量，定期向网络中已与其他设备同步的某台设备或基准设备发送短消息（1 字节即可）。  对方设备*无需*读取或处理此占位变量。  只要第一台设备向对方发送了数据，就能与对方同步信道，即使对方根本没有用于接收第一台设备数据的 SpanCast 对象实例也无妨。 

* 任何 SpanCast 设备网络中都应至少有一台基准设备，其 **channelMask** 设为零（也可省略，因为默认值为零），或设为仅允许一个信道。  如果网络中每台设备的 **channelMask** 都允许在同步期间使用多个信道，那么每台设备都会尝试与其他设备同步 WiFi 信道，却没有固定信道可供参考，整个网络很可能无法稳定在某个特定信道上。

* ESP32 和 ESP8266 微控制器均内置芯片的地区编码及该地区允许使用的信道信息。  配置时，SpanCast 会根据这些信息，从 **channelMask** 中剔除芯片所编码地区不允许使用的信道。  例如，若芯片编码的地区为北美，而你将 **channelMask** 设为 0x3FFE（允许信道 1–13），那么调用 `SpanCast::configure()` 时，**channelMask** 会被重设为 0x0FFE，以排除北美不允许使用的信道 12 和 13。  注意：虽然这样很方便，但不要直接将 **channelMask** 设为 0xFFFF，让 SpanCast 根据芯片的地区编码自动过滤禁用信道。ESP32 和 ESP8266 芯片销往全球，无法保证你拿到的设备预设的地区编码与实际使用地区一致。  最好将 **channelMask** 设置为仅允许你确认在当地获准使用的信道。  由于各地都允许使用 WiFi 信道 1–11，可以先在基准设备以外的所有设备上将 **channelMask** 设为允许这些信道。

#### 信道掩码辅助函数

SpanCast 提供两个辅助函数，可将信道范围或信道列表转换为 **channelMask**：

* `static uint16_t range(uint8_t start, uint8_t end)`

  * 返回允许使用 [**start**,**end**] 范围内所有信道的 **channelMask**
  * 示例：`SpanCast::configure(3,{.channelMask=SpanCast::range(1,11)});`

* `static uint16_t list(std::initializer_list<uint8_t> list)`

  * 返回仅允许使用 **list** 中指定信道的 **channelMask**
  * 示例：`SpanCast::configure(3,{.channelMask=SpanCast::list( {1,3,5,6,9} )});`

## 调用 `SpanCast()` 构造函数时的可选设置

以下各节详细介绍每条链路的设置结构体 *`spCast_t`，它可作为可选的第四个参数传给 `SpanCast()` 构造函数。

### 按链路设置加密（*encrypt* 设置）

该设置允许你为部分 SpanCast 链路启用加密，为其他链路禁用加密，同时保留全局控制能力。  对于某条链路，*只要*首次调用 `configure()` 时指定的全局 **encrypt** 设置为 `true`（默认值），*或者*该链路的 SpanCast 构造函数中指定的 **encrypt** 设置为 `true`，就会启用加密。  *只有*全局 **encrypt** 设置*和*该链路的 SpanCast 构造函数中指定的 **encrypt** 设置均为 `false` 时，才会禁用该链路的加密。

如果调用构造函数时未指定各 SpanCast 对象的链路级 **encrypt** 设置，其默认值为 `false`，因此通常由全局 **encrypt** 设置决定某条链路是否加密。  若只想为部分 SpanCast 链路启用加密，请先在调用 `configure()` 时将全局 **encrypt** 设为 `false`，然后仅在需要加密的链路的构造函数中将链路级 **encrypt** 设为 `true`。

### 消息接收队列（*queueDepth* 设置）

构造 SpanCast 链路对象时，如果 **receiveSize** 非零，SpanCast 就会创建一个 FIFO（先进先出）*接收队列*，用来存储发往该链路的消息，供 `get()` 方法稍后读取。  各链路的 **queueDepth** 设置决定了该队列的容量和行为。

* 如果 **queueDepth** 设为零（默认值），SpanCast 只保留最后收到的消息。若在 `get()` 读取该消息之前有新消息到达，新消息就会覆盖旧消息。  这样可以确保调用 `get()` 时始终能取得该链路最近收到的消息。

* 如果 **queueDepth** 设为大于零的数值，SpanCast 就会在队列中预留可容纳 **queueDepth** 条消息的空间。  每次调用 `get()` 都会按先进先出顺序取出一条消息，队列中的剩余消息数随之减少。  但如果调用 `get()` 之前队列已经存满，SpanCast 会丢弃随后收到的新消息，直到再次调用 `get()` 腾出空间。

在典型程序中，调用 `get()` 的频率远高于收到消息的频率，因此默认设置（**queueDepth**=0）通常就能满足需要。

### 接收状态：活跃与非活跃（*timeout* 设置）

SpanCast 会为每条链路记录最近一次收到消息的时间，以判断应当发送这些消息的远程设备是否处于活跃状态。  消息通过初步验证时即记录该时间，与消息是否已存入链路的接收队列（例如队列可能已满），以及是否已通过调用 `get()` 方法取出无关。

调用任意 SpanCast 对象的 `isActive()` 方法即可读取 SpanCast 判定的活跃状态。  如果该链路在最近 **timeout** 毫秒内收到过消息，此函数就返回 `true`，否则返回 `false`。

如果构造 SpanCast 链路时未指定 **timeout**，其默认值为 60,000 毫秒（即 60 秒）。  是否使用 `isActive()` 完全由你决定。如果要在程序中用它判断远程设备是否可能已离线或超出通信范围，就应将 **timeout** 设为*长于*远程设备预期发送周期的时间。  例如，若远程传感器按程序每 30 秒发送一次温度读数，将接收这些消息的链路的 **timeout** 设为 90,000，意味着即使偶尔丢失一条消息，调用 `isActive()` 仍会返回 `true`，但如果长时间未收到该远程设备发来的任何消息，就会返回 `false`。

请注意，设备启动后，在某条链路收到第一条消息之前，该链路的 `isActive()` 始终返回 `false`。  另请注意，`isActive()` 只考虑接收的消息，与发送的消息无关，因此对于配置为仅发送的 SpanCast 链路（即 **receiveSize**=0），始终返回 `false`。

# SpanCast 错误、警告和诊断消息

SpanCast 使用 ESP32 的标准日志库提供 4 个级别的诊断消息：*Error*（错误）、*Warn*（警告）、*Info*（信息）和 *Debug*（调试）。  可在 Arduino IDE 的 *Tools → Core Debug Level* 菜单中选择日志级别。  若希望仅输出少量关键信息，请选择 *Error* 或 *Warn*。  若想查看 SpanCast 内部流程（如 WiFi 信道同步）的运行细节，请选择 *Info*。  *Debug* 级别提供更多细节，适合调试库本身。  注意，更改日志级别后必须重新编译程序才能生效。  

由于旧款 ESP8266 没有日志库，SpanCast 使用 `Serial.printf()` 将日志消息输出到串口监视器。  因此，要查看这些消息，必须在程序开头附近调用 `Serial.begin()`。  此外，针对 ESP8266，Arduino IDE 允许选择 WIFI、OTA 等功能的不同组合来记录日志，并未提供日志“级别”。  为模拟 ESP32 日志库，SpanCast 将以下 ESP8266 日志功能（为 ESP8266 编译时可在 Arduino IDE 的 *Tools → Debug Level* 菜单中选择）映射到相应的 ESP32 日志级别：

|ESP8266 级别|ESP32 日志级别|
|---|---|
|CORE|*Error*|
|WIFI|*Warn*|
|HTTP_UPDATE|*Info*
|UPDATE|*Debug*
|OTA|*Verbose*（SpanCast 未使用）

# SpanCast 链路数量上限

可创建的*未加密*、*仅接收*的 SpanCast 链路数量不限（即 **encrypt**=`false` *且* **sendSize**=0）。对于加密链路（即 **encrypt**=`true`）以及任何可发送数据的链路（即 **sendSize**>0），适用以下限制：

|芯片|加密链路数|链路总数|
|:---:|:---:|:---:|
|ESP32|7|20|
|ESP8266|10|20|

# 进阶示例：“气象站”

除了上文介绍的基本发送端和接收端示例程序外，SpanCast 库还提供了更详细的“气象站”示例，演示风速传感器、温湿度传感器和气压传感器这三台不同设备之间的双向通信。  各设备的程序可在 Arduino IDE 的 *File → Examples → SpanCast → WeatherStation* 菜单下找到。

请注意，这些程序仅使用*模拟*数据，目的是演示如何使用 SpanCast 的各项可选设置，并不实际测量气象数据。  三台设备的总体配置如下：

```mermaid
---
config:
  themeVariables:
    edgeLabelBackground: "#ffffff"
---
flowchart LR
  subgraph "`*Network ID=4*`"
    temp("`**Temp/Humid**
        *Device ID=1*
        *Channels=[1-11]*`")
    wind("`**Wind Speed**
        *Device ID=2*
        *Channel=5*`")
    baro("`**Barometer**
        *Device ID=3*
        *Channels=[1-11]*`")
    temp<-- "encrypted" -->wind
    wind<-- "unencrypted" -->baro
    temp<-- "encrypted" -->baro
  end
```

* 温湿度设备、风速设备和气压计设备的*设备 ID* 分别设为 1、2 和 3

* 三台设备的*网络 ID* 均设为 4。  这样就不会与基本接收端示例程序相互干扰，该程序也将*设备 ID* 设为 3，但保留了默认的*网络 ID* 1

* 风速设备的 WiFi 信道固定为 5

* 温湿度设备和气压计设备的 **channelMask*** 均设置为允许在信道 1 至 11 中自动同步。  这两台设备首次向风速设备发送数据时，会各自自动同步到 WiFi 信道 5，此后即使断电重启，仍会使用该信道进行所有传输。[^channel5]  不过，如果发送失败（例如风速设备被关机），这两台设备的自动同步机制会逐一尝试信道 1 至 11，直到风速设备重新通电

* 温湿度设备仍采用默认设置，在全局启用加密。风速传感器和气压计设备则在全局禁用加密。  不过，为了让这两台设备能读取温湿度设备发来的加密消息，专门在各自与温湿度设备相连的链路上重新启用了加密[^disable]

* 温湿度设备、风速设备和气压计设备分别每隔 5 秒、8 秒和 13 秒更新一次各自的模拟数据。  每次更新后，设备会将新数据发送给另外两台设备，然后在串口监视器上输出本机目前掌握的全部气象数据

* 每台设备都会反复检查是否收到来自其他设备的新数据。如果收到，就在串口监视器上刷新全部气象数据

* 每台设备都会跟踪自上次收到其他设备的数据以来是否已超过 60 秒（默认值）。  如果在此期间未收到新数据，设备会向串口监视器输出警告消息，并将相应数据显示为 "--"，以免使用过期值。

[^channel5]: 如果设备彼此非常靠近，即使 WiFi 信道相差一到两个编号，传输也可能成功。  在这种情况下，如果通过信道 4（甚至信道 3）传输足够可靠，温湿度设备和气压计设备就可能自动同步到该信道。  不过，如果此时逐渐拉开设备之间的距离，随着 SpanCast 发现信道 4（或信道 3）上的传输开始失败，你应该会看到所有设备自动重新同步到 WiFi 信道 5。

[^disable]: 请留意，如果修改程序后没有在某条链路上重新启用加密，例如从风速设备到温湿度设备的链路，就会出现以下情况：温湿度设备仍能正确读取风速设备发来的未加密消息，但温湿度设备发往风速设备的加密消息会被忽略，因为风速传感器在禁用加密的情况下无法读取加密消息。

> [!TIP]
> [HomeSpan](https://github.com/HomeSpan/HomeSpan) 库提供了相关示例程序，演示如何使用 SpanCast 创建能与 HomeKit 直接交互的远程传感器。

# SpanCast 的 MAC 地址和 WiFi 接口

SpanCast 使用乐鑫的 ESP-NOW 协议收发数据。  ESP-NOW 则使用各设备 WiFi 协议栈中分配的唯一 MAC 地址来确定每次传输的目标接收方。  因此，在程序中直接使用 ESP-NOW 时，需要将网络中所有设备的 MAC 地址硬编码到程序中，或者使用通用广播 MAC 地址，将相同的数据同时发送给所有设备。  遗憾的是，这两种方法各有局限：

* 将 MAC 地址硬编码到程序中会使程序失去可移植性。  如果更换网络中的一台设备，所有向新设备发送数据或从新设备接收数据的其他设备，都需要用新设备的 MAC 地址更新各自的程序。

* 使用广播 MAC 地址可以避免在程序中逐个硬编码 MAC 地址，但这意味着需要放弃 ESP-NOW 加密功能。更重要的是，你将难以确认目标接收方是否成功收到了消息。  SpanCast 正是利用这种确认能力，在所有设备间自动同步 WiFi 信道，从而确保 SpanCast 发送的数据能被成功接收。

为解决这些问题，SpanCast 隐藏了 MAC 地址的管理细节。正如前面各节所述，用户只需在各自的程序中为设备分配一个简单、可自定义的 SpanCast *设备 ID*（以及可选的*网络 ID*）。  在内部，SpanCast 会在调用 `configure()` 时，根据指定的*设备 ID* 和*网络 ID*，按以下规则重新设置设备的 MAC 地址：

* MAC 地址的第 0 字节始终设为 F2，符合*单播*地址（最低有效位为零）和*本地管理*地址（次低有效位为一）的要求

* 第 1 字节设为指定的 8 位*网络 ID*

* 第 2 和第 3 字节设为指定的 16 位*设备 ID*（按小端字节序存储）

* 第 4 字节设为第 0 字节与第 2 字节按位异或（XOR）的结果

* 第 5 字节设为第 1 字节与第 3 字节按位异或（XOR）的结果

例如，对于*设备 ID=1*、*网络 ID=4* 的设备（即上文示例中的温湿度设备），SpanCast 会将其 MAC 地址设为 F2:04:01:00:F3:04。  如果日志级别设为 *Info* 或更高，SpanCast 会在调用 `configure()` 时将该地址显示在串口监视器上。

## STA 接口与 AP 接口

ESP32 和 ESP8266 的 WiFi 协议栈都支持 STA 接口（用于将设备连接到中心 WiFi 网络）和 AP 接口（用于将设备配置为接入点）。在 ESP32 上，SpanCast 使用 AP 接口，因此只更改该接口的 MAC 地址，保留 STA 接口的 MAC 地址不变。  这样做很有用，因为许多 WiFi 路由器可以配置为识别已连接或正尝试连接的设备的 MAC 地址，进而显示自定义设备名称，甚至决定是否允许设备加入网络。  使用 AP 接口后，SpanCast 可以自由更改该接口的 MAC 地址，既不会影响 STA 接口的 MAC 地址，也不会影响设备所连接的中心路由器使用 STA 地址来识别设备和管理接入权限。

不过，在 ESP8266 上，更改 AP 接口的 MAC 地址会导致运行不稳定，因此 SpanCast 必须使用 STA 接口。  由于 ESP8266 属于旧款设备，预计这个问题今后也不会得到解决。  即使 ESP8266 同时连接到中心 WiFi 网络，仍然可以使用 SpanCast。  但若中心路由器配置为要求设备使用特定 MAC 地址才能接入，连接就可能无法按预期工作。

幸运的是，虽然 SpanCast 在 ESP32 上使用 AP 接口，在 ESP8266 上使用 STA 接口，但这并不妨碍 SpanCast 在 ESP32 和 ESP8266 设备之间传输数据。传输内容本身不包含发送方所用接口的信息。

> [!IMPORTANT]
> 在程序中调用 `SpanCast::configure()` 时，SpanCast 会启用 AP 接口，同时保持 STA 接口的状态不变。  如果 STA 接口已经启用，它将继续保持启用。  如果已禁用，则继续保持禁用。  常用于将设备连接到中心 WiFi 网络的 `WIFI.begin()` 也采用类似的方式，只是它启用 STA 接口并保持 AP 接口的状态不变。  因此，如果使用 `WIFI.begin()` 或其他仅启用 STA 接口、不会改变 AP 接口状态的 WiFi 连接库，便可在连接中心网络之前或之后调用 `configure()` 启动 SpanCast。
>
> 不过，如果使用的库在尝试连接中心网络时会将设备的 WiFi 模式设为 WIFI_STA（即仅启用 STA），或者在程序中直接调用 `WIFI.mode(WIFI_STA)`，AP 接口就会被禁用。  此时的解决方法是先连接中心网络，*之后*再调用 `SpanCast::configure()`，让 SpanCast 正确启用 AP 接口。
>
>如果必须在使用会*关闭 AP 接口*的库连接中心 WiFi 网络*之前*调用 `SpanCast::configure()`，仍可在调用连接库*之后*调用 `WIFI.enableAP(true)` 重新启用 AP 接口。  编译程序时将日志级别设为 *Warn* 或更高，即可获得有助于排查此类问题的诊断消息。

# SpanCast API 参考

以下概述完整的 SpanCast API，简要介绍每个类级静态函数和对象级非静态方法。  编译程序时，可在 Arduino IDE 的 *Tools → Core Debug Level* 菜单（ESP32）或 *Tools → Debug Level* 菜单（ESP8266）中指定日志级别。错误、警告及其他诊断消息将按照该级别输出到串口监视器。

### 类级静态函数

#### `static boolean configure(uint16_t deviceID [, SpConfig_t cfg])`

* 配置 SpanCast，并将本机的 SpanCast *设备 ID* 设为 **deviceID**
* 创建任何 SpanCast 对象之前，必须先调用此函数
* 配置成功返回 `true`，否则返回 `false`
* 指定*可选*参数 **cfg**，可以覆盖 `SpConfig_t` 结构体中定义的以下任意 SpanCast 全局设置：

  * `uint8_t` **network** - 设置设备的 SpanCast *网络 ID*（默认值=1）

  * `String` **password** - 设置加密密码（默认值="spancast123"）
  * `boolean` **encrypt** - 设为 `true` 时启用全局加密，否则禁用全局加密（默认值=`true`）
  * `uint16_t` **channelMask** - 设置信道位掩码，指定 SpanCast 在 WiFi 信道自动同步期间可使用的信道（1 至 14，忽略第 0 位和第 15 位）。如果仅将其中一位置为 1，SpanCast 将始终使用对应信道。  将 **channelMask** 设为零可禁用自动同步，并禁止 SpanCast 更改 WiFi 信道（默认值=0）
  * `uint8_t` **numTries** - 设置 SpanCast 在任一 WiFi 信道上尝试发送一条消息的次数。连续失败达到该次数后，将尝试其他信道。  仅当 **channelMask** 非零时有效（默认值=3）

* 请注意，**cfg** 可以定义为单独的 `SpConfig_t` 类型变量，也可以直接用花括号括起来的初始化列表表示，按上述顺序指定要覆盖的设置

  * 示例：`SpanCast::configure(5, {.encrypt=false, .numTries=5});`

#### `static uint16_t list(std::initializer_list<uint8_t> list)`

* 返回代表指定 WiFi 信道列表 **list** 的 **channelMask**
* 示例：`SpanCast::configure(5 ,{ .channelMask=SpanCast::list({1,6,11}) });`

#### `static uint16_t range(uint8_t start, uint8_t end)`

* 返回涵盖从 **start** 到 **end** 的所有 WiFi 信道（含两端）的 **channelMask**

* 示例：`SpanCast::configure(5 ,{.channelMask=SpanCast::range(1,11)});`

#### `static int maxMessageSize()`

* 返回 SpanCast 可发送或接收的最大消息长度

* ESP32 设备为 1434 字节，ESP8266 设备为 214 字节

#### `static const char *version()`

* 以标准格式 "X.Y.Z" 的字符串返回 SpanCast 版本号

### 对象级非静态方法

#### `SpanCast(uint16_t deviceID, size_t sendSize, size_t receiveSize [, SpCast_t settings])`

* 该构造函数创建一个新的 SpanCast 对象，代表一条与*设备 ID* 为 **deviceID** 的目标设备通信的链路。该链路可向目标设备发送 **sendSize** 字节的数据，和/或从目标设备接收 **receiveSize** 字节的数据

* 指定*可选*参数 **settings**，可以覆盖 `SpCast_t` 结构体中定义的以下任意 SpanCast 链路级设置：

  * `boolean` **encrypt** - 决定是否为此链路启用消息加密。  *只要* **encrypt** 设为 `true`，*或者*已在全局启用加密，就会为此链路启用加密。  *只有* **encrypt** 设为 `false` *且*已在全局禁用加密（即在调用 `configure()` 时将 **encrypt** 设为 `false`），才会禁用此链路的加密（默认值=`false`）

  * `size_t` **queueDepth** - 将消息接收队列的深度设为 **queueDepth**。值为零时，新消息会覆盖队列中已有的消息。值大于零时，队列最多存储相应数量的消息，队列满后会丢弃所有新消息，直至调用 `get()` 从队列取出消息（默认值=0）
  * `uint32_t` **timeout** - 如果 SpanCast 在 **timeout** 毫秒内未在此链路上收到任何有效消息，就将链路标记为*非活跃*（默认值=60000，即 60 秒）

* 请注意，**settings** 可以定义为单独的 `SpCast_t` 类型变量，也可以直接用花括号括起来的初始化列表表示，按上述顺序指定要覆盖的设置

  * 示例：`SpanCast sensorDevice(7, 0, sizeof(uint16_t), {.queueDepth=3});`

* 如果在 SpanCast 成功配置之前调用构造函数，或检测到所指定的必需参数或可选参数存在无效组合，SpanCast 仍会创建该对象，但会将其标记为*未初始化*

* SpanCast 对象的 `bool()` 运算符已重载。链路已初始化时返回 `true`，未初始化时返回 `false`

  * 示例：`if(!sensorDevice) Serial.printf("Sensor not initialized!");`

#### `boolean send(const void *data)`

* 如果链路未初始化，*或者*链路的 **sendSize** 参数为零，SpanCast 会直接退出该函数并返回 `false`

* 否则，SpanCast 会将 **data** 指向的数据发送到*设备 ID* 等于该链路 **deviceID** 参数的目标设备

  * 如果 SpanCast 收到目标设备 WiFi 协议栈发回的数据接收确认，便会返回 `true`，*无论目标设备能否正确解密数据、处理数据、将数据存入接收队列等*

  * 如果 SpanCast 在 **channelMask** 允许的每个 WiFi 信道上都尝试发送了 **numTries** 次，仍未收到目标设备 WiFi 协议栈发回的数据接收确认，就会返回 `false`[^sendFail]

* 注意，SpanCast 假定 **data** 指向的内存位置有效，且包含至少 **sendSize** 字节的数据（但不会检查！）

[^sendFail]: 目标设备向发送设备发回的数据接收确认本身也可能未能送达。  此时，发送设备会误以为传输失败，并按照协议根据 **numTries** 和 **channelMask** 设置重新发送消息。  为避免在目标设备上调用 `get()` 时返回重复消息，`send()` 方法会为每条消息添加一个唯一的*一次性值（nonce）*。接收端的数据处理程序会丢弃从同一发送设备*连续*收到的、具有相同*一次性值（nonce）* 的后续消息，使 `get()` 只返回重复消息中的第一份。

#### `boolean get(void *dataBuf)`

* 如果链路未初始化，*或者*链路的 **receiveSize** 参数为零，SpanCast 会直接退出该函数并返回 `false`

* 否则，SpanCast 会检查该链路的接收队列中是否有数据

  * 如果有消息可供读取，SpanCast 会将数据从接收队列移至 **dataBuf** 并返回 `true`
  
  * 如果队列为空，SpanCast 不执行任何操作并返回 `false`

* 注意，SpanCast 假定 **dataBuf** 指向的内存位置有效，且至少能存储 **receiveSize** 字节的数据（但不会检查！）

#### `boolean isActive()`

* 如果链路未初始化，*或者*链路的 **receiveSize** 参数为零，SpanCast 会直接退出该函数并返回 `false`

* 否则，如果该链路在最近 **timeout** 毫秒内收到过消息，SpanCast 就返回 `true`，否则返回 `false`

* 设备启动后，在该链路收到至少一条消息之前，此函数始终返回 `false`





