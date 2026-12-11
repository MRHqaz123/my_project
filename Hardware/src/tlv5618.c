
#include "tlv5618.h"
#include "wave.h"

static 	GPIO_InitTypeDef		GPIO_InitStructure;
static 	SPI_InitTypeDef			SPI_InitStructure;

/* 把 SPI1 上的 W25Q128 Flash 释放掉，避免数据被写进 Flash */
// 把W25Q128的片选CS引脚拉高，避免数据传输到Flash内
static void SPI1_ReleaseFlash(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_14;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_SetBits(GPIOB, GPIO_Pin_14);  // 拉高W25Q128的片选CS引脚，防止该片选CS被拉低导致数据写入Flash内。
}

static void TLV5618_GPIO_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOG, ENABLE);

    /* ---- PB3 = SCK, PB5 = MOSI，复用为 SPI1 ---- */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_3 | GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;    // 复用模式，复用为SPI1
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF_SPI1);  // 复用模式配置，配置PB3为SPI1
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_SPI1);  // 同上
	
	// 配置片选CS引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOG, &GPIO_InitStructure);

    TLV5618_CS_H();
}

static void TLV5618_SPI_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
	
	SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8;  // 84MHz / 8 = 10.5MHz APB2总线是84MHz，SPI没有TIM的x2补偿机制
	SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;                        // 第一个边沿接收数据
	SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;            // 高电平为空闲状态
	SPI_InitStructure.SPI_DataSize = SPI_DataSize_16b;     // 一次传输半字数据
	SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;    // 双线 全双工 
	SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;     // 高位先发
	SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;              // 片选由软件控制
	SPI_InitStructure.SPI_Mode = SPI_Mode_Master;      // 把SPI外设设置为主机模式
	SPI_InitStructure.SPI_CRCPolynomial = 7;        // CRC检测，7表示无效
	
	SPI_Init(SPI1, &SPI_InitStructure);       // 初始化SPI
	
	SPI_Cmd(SPI1, ENABLE);  // 使能SPI1
}


void tlv5618_init(void)
{
	// 先保护Flash
	SPI1_ReleaseFlash();
	
	// 初始化GPIO，复用引脚到SPI
	TLV5618_GPIO_Init();
	
	// 初始化SPI
	TLV5618_SPI_Init();
	
	/*顺序不能反了，先配置引脚，再使能外设*/
}
/* 发送一个 16 位字（4 位控制 + 12 位数据） */
void tlv5618_write_word(uint16_t word)
{
	TLV5618_CS_L();
	delay_us(1); // 延时保持稳定
	
	SPI_I2S_SendData(SPI1, word);  // 标准库函数通过SPI通信发送半字数据
	
	// TXE是DR寄存器为空 标志，当DR寄存器不为空时为低电平，说明还没有发送完成，循环等待数据发送完毕
	while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);  

	// BSY 是 总线忙 标志，总线忙表示移位寄存器还在传输，此时BSY处于高电平，循环等待移位寄存器发送完毕
	while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_BSY) == SET);   
	
	// 延时保持稳定
	delay_us(1);
	
	TLV5618_CS_H();
}

/* TLV5618模块需要16位数据，搞4位位模式选择，低12位是数据位，
主函数内只负责产生12位的数据位，这两个函数负责拼接好模式位组成半字数据，
然后并调用write_word()函数进行发送。
*/
void tlv5618_writeA(uint16_t code)
{
	if(code > TLV5618_CODE_MAX)
		code = TLV5618_CODE_MAX;
	tlv5618_write_word(TLV5618_CTRL_A_FAST | code);      // 将16位数据的 前4位模式选择 和 后12位数据 按位或，组成完整的半字数据
}

void tlv5618_writeB(uint16_t code)
{
	if(code > TLV5618_CODE_MAX)
		code = TLV5618_CODE_MAX;
	tlv5618_write_word(TLV5618_CTRL_B_FAST | code);
}









