#include "at24cxx.h"
#include "delay.h"
#include "stdio.h"


// 标准库 IIC

#define 	IIC_SCL		PBout(8)
#define		IIC_SDA_W	PBout(9)
#define		IIC_SDA_R	PBin(9)

static I2C_InitTypeDef	I2C_InitStructure;
static GPIO_InitTypeDef	GPIO_InitStructure;

// IIC_SCL PB8
// IIC_SDA PB9


// at24cxx初始化
void at24cxx_init(void)
{
	// 使能GPIOB时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

	// 使能IIC1
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
	
	// 把IIC1的SCL和SDA服用到PB8，PB9
	GPIO_PinAFConfig(GPIOB, GPIO_Pin_9, GPIO_AF_I2C1);
	GPIO_PinAFConfig(GPIOB, GPIO_Pin_8, GPIO_AF_I2C1);
	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF; 
	GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	
	// IIC1属性配置
	I2C_InitStructure.I2C_Mode = I2C_Mode_I2C; // IIC模式
	I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2; // 时钟占空比，快速模式下使用
	I2C_InitStructure.I2C_OwnAddress1 = 0x00;          // 从机地址，不要和已存在的冲突（主模式不需要）
	I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;        // 启用ACK
	I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;  // 7bit地址
	I2C_InitStructure.I2C_ClockSpeed = 100000; // 100KHz
	I2C_Init(I2C1, &I2C_InitStructure);
	
	I2C_Cmd(I2C1, ENABLE);
}

// 页写入
void at24cxx_page_write(uint8_t addr, uint8_t *buf, uint32_t size)
{
	int32_t i;
	
	// 起始信号
	I2C_GenerateSTART(I2C1, ENABLE);
	// 等地啊EV5时间（起始条件发送成功）
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT));
	
	// 发送地址0xA0, 写方向
	I2C_Send7bitAddress(I2C1, 0xA0, I2C_Direction_Transmitter);
	// 等待EV6事件
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
	
	I2C_SendData (I2C1, addr);
	
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED));
	
	// 写入数据
	// 2k最多发送8字节
	for(i=0; i<size; i++)
	{
		I2C_SendData(I2C1, buf[i]);
		
		while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED));
	}
	
	I2C_GenerateSTOP(I2C1, ENABLE);
	
	
}


// 随机读取
void at24cxx_random_read(uint8_t addr, uint8_t *buf, uint32_t size)
{
	int32_t i;
	
	// 第一次起始信号
	I2C_GenerateSTART(I2C1, ENABLE);
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT));
	
	// 发送地址0xA0,写方向
	I2C_Send7bitAddress(I2C1, 0xA0, I2C_Direction_Transmitter);
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
	
	// 写入要操作的内存地址
	I2C_SendData(I2C1, addr);
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED));
	
	// 第二次起始信号
	I2C_GenerateSTART(I2C1, ENABLE);
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT));
	
	// 发送地址0xA1, 读方向
	I2C_Send7bitAddress(I2C1, 0xA1, I2C_Direction_Receiver);
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED));
	
	
	for(i=0; i<size; i++)
	{
		while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_RECEIVED));
		buf[i] = I2C_ReceiveData(I2C1);
	}
	
	I2C_AcknowledgeConfig(I2C1, DISABLE);
	
	while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_RECEIVED));
	buf[i] = I2C_ReceiveData(I2C1);
	
	I2C_AcknowledgeConfig(I2C1, ENABLE);
	
	// 停止信号
	I2C_GenerateSTOP(I2C1, ENABLE);
	
}









