#include "key.h"
#include "delay.h"

static	GPIO_InitTypeDef GPIO_InitStructure;
static 	EXTI_InitTypeDef EXTI_InitStructure;
static 	NVIC_InitTypeDef NVIC_InitStructure;


#ifdef 		KEY_GPIO
void key_init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_0;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_2;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_3;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_4;
	GPIO_Init(GPIOE, &GPIO_InitStructure);

}
	
int32_t key_scan(void)
{
	if(KEY0 == 0)
	{
		delay_ms(20);
		if(KEY0 == 0)
		{
			while(KEY0 == 0); // 如果延时后按键还是按下状态，则卡住不动，避免按下1次触发多次
			
			delay_ms(10);
			return 0;
		}
	}
	else if(KEY1 == 0)
	{
		delay_ms(20);
		if(KEY1 == 0)
		{
			while(KEY1 == 0);
			
			delay_ms(10);
			return 1;
		}
	}
	
	else if(KEY2 == 0)
	{
		delay_ms(20);
		if(KEY2 == 0)
		{
			while(KEY2 == 0);
			
			delay_ms(10);
			return 2;
		}
	}
	
	else if(KEY3 == 0)
	{
		delay_ms(20);
		if(KEY3 == 0)
		{
			while(KEY3 == 0);
			
			delay_ms(10);
			return 3;
		}
	}
		return 4;
}

#endif

#ifdef		KEY_EXTI

// 中断服务函数的全局变量，必须使用volatile修饰
volatile uint32_t key0_event_flag = 0;
volatile uint32_t key1_event_flag = 0;
volatile uint32_t key2_event_flag = 0;
volatile uint32_t key3_event_flag = 0;


void key_init(void)
{
      // GPIOF, GPIOE时钟使能
      // SYSCFG 时钟使能
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
    
      // 配置PA0输入浮空
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4;
    GPIO_Init(GPIOE, &GPIO_InitStructure); 
    
      // 连接中断线对应的端口引脚
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource0);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource2);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource3);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource4);
    
       // 配置EXTI0, 2, 3, 4
    EXTI_InitStructure.EXTI_Line = EXTI_Line0;  // 配置中断线
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt; // 配置中断类型
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;  // 上升沿
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;   // 使能
    EXTI_Init(&EXTI_InitStructure); // 初始化外部中断配置
    
    EXTI_InitStructure.EXTI_Line = EXTI_Line2 | EXTI_Line3 | EXTI_Line4;  // 配置中断线
    EXTI_Init(&EXTI_InitStructure); // 初始化外部中断配置
    
      // 使能外部中断通道，优先级
    NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;    // 中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x0F;    // 抢占优先级
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x0F;   // 响应优先级
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; // 使能
    NVIC_Init(&NVIC_InitStructure); // 初始化配置
    
    NVIC_InitStructure.NVIC_IRQChannel = EXTI2_IRQn;    // 中断通道
    NVIC_Init(&NVIC_InitStructure); // 初始化配置
    
    NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;    // 中断通道
    NVIC_Init(&NVIC_InitStructure); // 初始化配置
    
    NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;    // 中断通道
    NVIC_Init(&NVIC_InitStructure); // 初始化配置
}


  // EXTI0 中断服务函数
void EXTI0_IRQHandler(void)
{
      // 判断状态为是否挂起
    if(EXTI_GetITStatus(EXTI_Line0) != RESET)
    {
        key0_event_flag = 1;
        
          // 清除挂起标志位
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}

  // EXTI2 中断服务函数
void EXTI2_IRQHandler(void)
{
      // 判断状态为是否挂起
    if(EXTI_GetITStatus(EXTI_Line2) != RESET)
    {
        key1_event_flag = 1;
        
          // 清除挂起标志位
        EXTI_ClearITPendingBit(EXTI_Line2);
    }
}

  // EXTI3 中断服务函数
void EXTI3_IRQHandler(void)
{
      // 判断状态为是否挂起
    if(EXTI_GetITStatus(EXTI_Line3) != RESET)
    {
        key2_event_flag = 1;
        
          // 清除挂起标志位
        EXTI_ClearITPendingBit(EXTI_Line3);
    }
}

  // EXTI4 中断服务函数
void EXTI4_IRQHandler(void)
{
      // 判断状态为是否挂起
    if(EXTI_GetITStatus(EXTI_Line4) != RESET)
    {
        key3_event_flag = 1;
        
          // 清除挂起标志位
        EXTI_ClearITPendingBit(EXTI_Line4);
    }
}




#endif





