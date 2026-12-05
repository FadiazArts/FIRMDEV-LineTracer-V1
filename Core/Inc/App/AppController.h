/*
 * AppController.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_APP_APPCONTROLLER_H_
#define INC_APP_APPCONTROLLER_H_

#ifdef __cplusplus

#include <cmsis_os.h>
#include <Helper/Typedef.h>

#include <ButtonDriver.h>
#include <BuzzerDriver.h>
#include <DisplayDriver.h>
#include <MultiplexerDriver.h>
#include <MotorDriver.h>
#include <StorageDriver.h>
#include <VoltageSensorDriver.h>

#include <InputService.h>
#include <LineDetectorService.h>
#include <StorageManagementService.h>
#include <DisplayManagementService.h>
#include <ControlLoop.h>

class AppController {
public:
	AppController();

	void init();
	void loop();

private:
	static constexpr UInt16 EepromAddress     = 0x50;
	static constexpr UInt32 SampleTimerPeriod = 6400;
	static constexpr UInt8  LineSensorCount   = Robot::SensorCount;

	static constexpr UInt32 ControlStackWords = 256;
	static constexpr UInt32 UiStackWords      = 384;
	static constexpr UInt32 DisplayStackWords = 160;

	static constexpr UInt32 VbatPeriodMs      = 100;
	static constexpr UInt32 SplashMs          = 300;
	static constexpr UInt32 ResetHoldMs       = 1000;

	BuzzerDriver buzzer;
	Button btn1;
	Button btn2;
	Button btn3;
	Button btn4;
	Button btn5;
	Button btn6;
	CD74HC4067 mux;
	LineDetectorService lineDetector;
	StorageDriver storage;
	StorageManagementService storageManagement;
	MotorDriver motor;
	SSD1315 oled;
	VoltageSensor vbat;
	InputService input;
	ControlLoop control;
	DisplayManagementService display;

	osThreadId controlThread;
	osThreadId uiThread;
	osThreadId displayThread;
	osMessageQId commandQueue;
	osMutexId framebufferMutex;

	void Boot();
	void UiTask();
	void SampleBattery();
	static UInt8 ResetButtonsHeld();

	static void ControlTaskEntry(void const *argument);
	static void UiTaskEntry(void const *argument);
	static void DisplayTaskEntry(void const *argument);
};

#endif

#ifdef __cplusplus
extern "C" {
#endif

void App_Init(void);
void App_Loop(void);

#ifdef __cplusplus
}
#endif

#endif
