#include "ec11.h"

static GPIO_InitTypeDef		GPIO_InitStructure;
static NVIC_InitTypeDef		NVIC_InitStructure;
static EXTI_InitTypeDef		EXTI_InitStructure;

static volatile uint8_t		ec11_prev_status = 3;
static volatile int16_t		ec11_accum  = 0;	/* 半格累加：4 次有效跳变 == 一格 */
static volatile int16_t		ec11_raw    = 0;	/* 原始 ±1 累加，调试用 */
static volatile uint32_t	ec11_edges  = 0;	/* 有效跳变次数，调试用 */
static volatile uint8_t		ec11_lost   = 0;	/* 非法跳变(一次跨两态)次数，调试用 */

// 格雷码查表：行 = 上次状态，列 = 本次状态，索引 = (prev << 2) | curr
static const int8_t ec11_table[16] = 
{
	0, -1, +1, 0,
	+1, 0, 0, -1,
	-1, 0, 0, +1,
	0, +1, -1, 0
};

void ec11_init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	ec11_prev_status = (uint8_t)((EC11_A) << 1| EC11_B);
	ec11_accum = 0;
	ec11_raw = 0;
	ec11_edges = 0;
	ec11_lost = 0;
	
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOC, EXTI_PinSource11);  // 把EXTI11绑定到 PC11
	
	EXTI_InitStructure.EXTI_Line = EXTI_Line11;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;  // 配置为中断模式
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;  // 双边沿触发
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);
	
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource6);  // 把EXTI6 绑定到PA6
	
	EXTI_InitStructure.EXTI_Line = EXTI_Line6;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt; // 中断模式
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling; // 双边沿触发
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);  // 优先级组配置
	
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI15_10_IRQn;  // 指定中断函数
	NVIC_Init(&NVIC_InitStructure);
	
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
	NVIC_Init(&NVIC_InitStructure);
}

static void ec11_update(void)
{
	uint8_t curr = (uint8_t)((EC11_A << 1) | EC11_B);	// 把A、B的0、1状态拼接起来
	int8_t  dir; // 方向变量

	if(curr == ec11_prev_status) // AB空闲状态为11，空闲时处于高电平，判断相等则直接返回
		return;

	/*不相等了说明旋钮在变化，判断旋转的方向
	 根据格雷码状态机来进行判断，先把稳定态和上一次的状态进行一个拼接，
	 得到4bit的数据作为索引，去到状态机内进行比对，顺时针为1，逆时针为-1，其他状况都为0.
	*/
	dir = ec11_table[(ec11_prev_status << 2) | curr]; 
	
	/*	旋钮每旋转一次就要产生一次脉冲，A、B相的方波脉冲有90°的相位差距，
	所以每旋转一次就会有4次不用的状态，所以不能只判断一次状态，要判断4次
	状态，判断一次后，把curr更新到prev，再进行下一次的判断
	*/
	ec11_prev_status = curr;			

	/* 如果不等于0，说明旋转正常，旋转一格会产生四次状态
	*/
	if(dir != 0)
	{
		ec11_accum += dir;
		ec11_edges++;
		
		// 把accum钳位到4
		if(ec11_accum >  EC11_EDGES_PER_DETENT) ec11_accum =  EC11_EDGES_PER_DETENT;
		if(ec11_accum < -EC11_EDGES_PER_DETENT) ec11_accum = -EC11_EDGES_PER_DETENT;
	}
	else
	{
		ec11_accum = 0;
		if(ec11_lost < 255)
			ec11_lost++;
	}
}

int8_t ec11_get_step(void)
{
	int8_t step = 0;
	
	// 关闭isr，accum是中断和循环内共享的变量，防止在循环内进行读改写时被中断打断导致丢失累加值
	__disable_irq();
	
	// 判断accum是否到了4次
	if(ec11_accum >= EC11_EDGES_PER_DETENT)
	{
		step = 1; // 如果是+4，step为正
		ec11_accum -= EC11_EDGES_PER_DETENT; // 清零
	}
	else if(ec11_accum <= -EC11_EDGES_PER_DETENT)
	{
		step = -1; // 如果是-4，step为负
		ec11_accum += EC11_EDGES_PER_DETENT; // 清零
	}
	__enable_irq();
	// 使能isr
	
	return EC11_INVERT ? (int8_t)(-step) : step;
}

uint8_t ec11_press_event(void)
{
	static uint8_t stable = 1;  
	static uint8_t cnt = 0;
	uint8_t raw = EC11_press;
	uint8_t ev = 0;
	
	if(raw != stable)
	{
		if(++cnt > 20)
		{
			cnt =0;
			stable = raw;
			if(raw == 0)
				ev = 1;
		}
	}
	else 
		cnt = 0;
	return ev;
	
}

// 封装ISR，在主函数的ISR内只需要调用这一个函数

void ec11_exti_A_isr(void)
{
	if(EXTI_GetITStatus(EXTI_Line6) != RESET)
	{
		EXTI_ClearITPendingBit(EXTI_Line6);
		ec11_update();
	}
}


void ec11_exti_B_isr(void)
{
	if(EXTI_GetITStatus(EXTI_Line11) != RESET)
	{
		EXTI_ClearITPendingBit(EXTI_Line11);
		ec11_update();
	}
}

