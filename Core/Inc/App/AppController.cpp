/*
 * AppController.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include <main.h>
#include <i2c.h>
#include <tim.h>
#include <AppController.h>

AppController::AppController() :
		buzzer(BUZZER_GPIO_Port, BUZZER_Pin, 0x01),
		btn1(BTN1_GPIO_Port, BTN1_Pin),
		btn2(BTN2_GPIO_Port, BTN2_Pin),
		btn3(BTN3_GPIO_Port, BTN3_Pin),
		btn4(BTN4_GPIO_Port, BTN4_Pin),
		btn5(BTN5_GPIO_Port, BTN5_Pin),
		btn6(BTN6_GPIO_Port, BTN6_Pin),
		mux({ MUX_0_GPIO_Port, MUX_0_Pin },
			{ MUX_1_GPIO_Port, MUX_1_Pin },
			{ MUX_2_GPIO_Port, MUX_2_Pin },
			{ MUX_3_GPIO_Port, MUX_3_Pin },
			LineSensorCount),
		lineDetector(mux, LineSensorCount),
		storage(&hi2c1, EepromAddress),
		storageManagement(storage),
		clickToneIndex(-1)
{
}

void AppController::init()
{
	__HAL_TIM_SET_AUTORELOAD(&htim2, SampleTimerPeriod - 1);
	lineDetector.Start();
	HAL_TIM_Base_Start_IT(&htim2);

	clickToneIndex = loadClickTone();
}

Int8 AppController::loadClickTone()
{
	UInt8 count = storageManagement.LoadInto(buzzer);

	if (count == 0) return -1;

	return 0;
}

void AppController::loop()
{
	btn1.Listening();
	btn2.Listening();
	btn3.Listening();
	btn4.Listening();
	btn5.Listening();
	btn6.Listening();

	if (btn1.isPressed() || btn2.isPressed() || btn3.isPressed() ||
		btn4.isPressed() || btn5.isPressed() || btn6.isPressed()) {
		onButtonClick();
	}

	buzzer.Routine();
}

void AppController::onButtonClick()
{
	if (clickToneIndex < 0) return;

	buzzer.Play((UInt8)clickToneIndex);
}

static AppController app;

extern "C" void App_Init(void)
{
	app.init();
}

extern "C" void App_Loop(void)
{
	app.loop();
}
