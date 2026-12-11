// 幅度值UI界面更新，因为涉及负数，需要判断正负
static void UI_ampl_update(void)
{
	uint8_t neg = 0;
	int32_t V = g_ampl;  // g_ampl 是全局变量，取绝对值操作不能使用他本身
	if(V < 0)
	{
		neg = 1;
		V = -g_ampl;
	}
	
	OLED_ShowString(48, 3, (uint8_t *)(neg ? "-" : " "), 2);
	
	OLED_ShowNum(56, 3, V, 4, 12);
}

// 参数UI界面更新
void UI_value_update(void)
{
	UI_ampl_update();
	OLED_ShowNum(56, 1, g_freq, 4, 12);
	OLED_ShowNum(56, 5, g_duty, 4, 12);
}



// 光标UI界面更新
static void UI_cursor_update(void)
{
	OLED_ShowString(0, 1, (uint8_t *)(g_param == PARAM_FREQ ? ">" : " "), 2);
	OLED_ShowString(0, 3, (uint8_t *)(g_param == PARAM_AMPL ? ">" : " "), 2);
	OLED_ShowString(0, 5, (uint8_t *)(g_param == PARAM_DUTY ? ">" : " "), 2);
	OLED_ShowString(0, 7, (uint8_t *)(g_param == PARAM_WAVE ? ">" : " "), 2);
}

// 波形UI界面更新
static void UI_wave_update(void)
{
	OLED_ShowString(48, 7, (uint8_t *)wave_name[g_wave], 4);
}
