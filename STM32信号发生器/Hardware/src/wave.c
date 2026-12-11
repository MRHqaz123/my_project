#include "wave.h"
#include "tlv5618.h"

uint16_t wave_buf[N_POINTS];

// 生成方波
void wave_build_square(uint16_t ampl, uint16_t duty)
{
	uint16_t i;
	
	// 先转32位是为了防止数据溢出产生截断,计算过后再转为16位
	uint16_t high_cnt = (uint16_t)((uint32_t)N_POINTS * duty / 100);  // 求高电平占256个点中的多少个点
	
	uint16_t code_high = CODE_MID + ampl; // 高电平，CODE_MID = 2048,是最大幅度和最小幅度的中点
	uint16_t code_low  = CODE_MID - ampl; // 低电平，正负电平减去相同数值，对称
	
	for(i = 0; i < 256; i++)
	{
		if(i < high_cnt)
			wave_buf[i] = code_high;
		else
			wave_buf[i] = code_low;
	}
}

// 生成三角波
void wave_build_triangle(uint16_t ampl, uint16_t duty)
{
	uint16_t i;
	uint16_t half = N_POINTS / 2;  // 找到中间值
	uint16_t code;
	uint16_t rise, fall;           // 上升、下降
	
	uint16_t code_min = CODE_MID - ampl;  // 计算出幅度的最大值和最小值
	uint16_t code_max = CODE_MID + ampl;
	
	if(duty < 1) duty = 1;
	if(duty > 99) duty = 99;
	
	rise = (uint16_t)((uint32_t)N_POINTS * duty / 100); // 计算上升沿占256点中有多少个点
	
	if(rise < 1)
		rise = 1;
	if(rise > N_POINTS - 1)
		rise = N_POINTS - 1;
	fall = N_POINTS - rise;   // 下降沿就等于256-rise
	
	for(i = 0; i < 256; i++)
	{
		if(i < rise)
			// 根据占空比来计算上升沿，(code_max - code_min)计算峰峰值为多少，再乘以上升沿的百分比
			code = (uint16_t)((uint32_t)(code_min + (code_max - code_min) * i / rise));     
		else
			// 下降沿有fall个点，用最大值依次减 峰峰值 * 1/fall、2/fall...fall/fall。
			code = (uint16_t)((uint32_t)(code_max - (code_max - code_min) * (i-rise) / fall));
		
		if(code > code_max)
			code = code_max;
		
		wave_buf[i] = code; // 存入波形数组
	}
}

// 产生锯齿波
void wave_build_saw(uint16_t ampl)
{
	uint16_t i;
	
	uint16_t code_min = CODE_MID - ampl;
	uint16_t code_max = CODE_MID + ampl;
	uint16_t code;
	
	for(i = 0; i < N_POINTS; i++)
	{
		code = code_min + (uint16_t)((uint32_t)(code_max - code_min) * i / N_POINTS); // 上升沿就是 256个点
		
		if(code > code_max)
			code = code_max;
		
		wave_buf[i] = code;
	}
}

// 产生正弦波
/*
	正弦波产生的逻辑：delta是满幅度输出时，对应点数和中点的距离
但是不输出满幅度的值，就需要乘以一个比例。 传参传进来的ampl就是
需要输出的幅度，满幅度是2047，那就用 ampl/2047 得到需要输出
的幅度和满幅度之间的比例关系，再用delta * (ampl / 2047)，就得到
实际输出的点数和中点的距离，加上中点，就得到了对应的code。
*/
void wave_build_sin(uint16_t ampl)
{
	uint16_t i;
	
	
	for(i = 0; i < 256; i++)
	{
		int32_t delta = (int32_t)sin_table[i] - CODE_MID;          
		int32_t code = CODE_MID + (int32_t)(delta * ampl / 2047);  // (delta * ampl / 2047) 这样写是为了防止截断，ampl和2047都是整数，
		
		if(code < 0)
			code = 0;
		if(code > 4095)
			code = 4095;
		
		wave_buf[i] = code;
	}
}
