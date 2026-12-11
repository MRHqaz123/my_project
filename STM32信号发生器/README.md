# 00_Template 工程模板

## 一、新建工程

### 1. 打开keil

1. 点击最上方**Project**，选择 **New μVision Project**。
2. 选择存放路径，输入工程文件名，点击**保存**。
3. 选择你的开发板，可以在 **Search**  栏输入型号进行选择，以**STM32F407ZE**为例。

### 2. 选择运行环境

- 选择开发板型号后，跳出弹窗**Manage Run-Time Enviroment**，采用标准库开发勾选以下内容

1. **CMSIS-CORE**
2. **Device-Startup**
3. **Device-StdPeriph Drivers- Freamework**
4. **Device-StdPeriph Drivers- GPIO**
5. **Device-StdPeriph Drivers- RCC**

- 只采用寄存器开发勾选以下内容

1. **CMSIS-CORE**
2. **Device-Startup**

### 3. 配置调试选项

- 点击上方![魔法棒](./魔法棒.png)

1. **Device**选项卡下可以重新选择开发板型号
2. 点击到**Debug**选项卡，将**Use**选择为**J-LINK/J-TRACE Cortext**。（注意：不是 **Use Simulator**）
3. 点击**Use**后面的**settings**，将**Adapter**的**Port**切换为**SW**。此时**SW Device**板块应该会识别到开发板（开发板已经连接到电脑）
4. 在当前窗口切换选项卡到**Flash DownLoad**，将**Reset and Run**勾选上。（如果不勾选，下载代码后要进行复位操作）

### 4. 文件名规范化

1. 将**Target**文件夹改为工程功能，例如**demo**。
2. 将**Source Group1**文件夹改为**USER**。

### 5. 添加代码文件

1. 点击![空白文件](./添加空白文件.png)添加空白文件，**Ctrl+S**保存，命名为**main.c**。
2. 点击![添加工程文件](./管理工程文件.png)，点击**Files：**下方的**Add Files**，将**main.c**文件添加到**USER**组内。

### 6.完成

此时可以进行编译和下载操作了