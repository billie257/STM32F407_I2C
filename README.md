# README

基于stm32 standard peripheral libraries的I2C SPI练习

## 实现效果

![aht30_lcd](assets/aht30_lcd.jpg)



## 核心功能

* 功能点 1：实现了DevEBox 基础板stm32f407zgt6的I2C温度传感器的温度和湿度数值读取，并且显示在LCD屏幕上；
* 功能点 2： 将I2C的硬件驱动操作使用条件编译，方便更换MCU；
* 功能点 3：完善状态校验与错误码返回，并且使用串口debug；
* 功能点 4：通过传入AHT30 *aht30句柄，实现了多实例支持。可在系统挂载多个AHT30传感器，只需传入不同的结构体。

## 运行环境与依赖

* **操作系统**：Windows 11
* **依赖库**：stm32 standard peripheral libraries
* **硬件**：USB转串口 CH340，AHT30温湿度传感器，ST7789 RGB LCD TFT 2.4英寸屏幕
* **调试器**：JLink SW







