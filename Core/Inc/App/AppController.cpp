/*
 * AppController.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include <main.h>
#include <adc.h>
#include <i2c.h>
#include <tim.h>
#include <FreeRTOS.h>
#include <task.h>
#include <AppController.h>

namespace {
	uint32_t controlStack[256];
	uint32_t uiStack[384];
	uint32_t displayStack[160];
	osStaticThreadDef_t controlTcb;
	osStaticThreadDef_t uiTcb;
	osStaticThreadDef_t displayTcb;

	uint8_t commandQueueStorage[ControlLoop::QueueLength * sizeof(uint32_t)];
	osStaticMessageQDef_t commandQueueControl;
	osStaticMutexDef_t framebufferMutexControl;
}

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
		motor(&htim1),
		oled(&hi2c2),
		vbat(&hadc2),
		input(btn1, btn2, btn3, btn4, btn5, btn6, buzzer),
		control(lineDetector, motor),
		display(oled, input, storageManagement, control),
		controlThread(NULL),
		uiThread(NULL),
		displayThread(NULL),
		commandQueue(NULL),
		framebufferMutex(NULL)
{
}

void AppController::init()
{
	static_assert(sizeof(controlStack) / sizeof(controlStack[0]) == ControlStackWords, "stack size");
	static_assert(sizeof(uiStack) / sizeof(uiStack[0]) == UiStackWords, "stack size");
	static_assert(sizeof(displayStack) / sizeof(displayStack[0]) == DisplayStackWords, "stack size");

	motor.Init();
	input.Init();
	storageManagement.Init();

	osMutexDef_t mutexDef = { 0, &framebufferMutexControl };
	framebufferMutex = osMutexCreate(&mutexDef);

	osMessageQDef_t queueDef = { ControlLoop::QueueLength, sizeof(uint32_t),
								 commandQueueStorage, &commandQueueControl };
	commandQueue = osMessageCreate(&queueDef, NULL);
	control.SetQueue(commandQueue);

	osThreadDef_t controlDef = { (char *)"Control", ControlTaskEntry, osPriorityHigh, 0,
								 ControlStackWords, controlStack, &controlTcb };
	osThreadDef_t displayDef = { (char *)"Display", DisplayTaskEntry, osPriorityBelowNormal, 0,
								 DisplayStackWords, displayStack, &displayTcb };
	osThreadDef_t uiDef      = { (char *)"Ui", UiTaskEntry, osPriorityNormal, 0,
								 UiStackWords, uiStack, &uiTcb };

	vTaskSuspendAll();
	controlThread = osThreadCreate(&controlDef, this);
	displayThread = osThreadCreate(&displayDef, this);
	display.Attach(framebufferMutex, displayThread);
	uiThread = osThreadCreate(&uiDef, this);
	lineDetector.SetFrameListener(controlThread);
	xTaskResumeAll();

	__HAL_TIM_SET_AUTORELOAD(&htim2, SampleTimerPeriod - 1);
	lineDetector.Start();
	HAL_TIM_Base_Start_IT(&htim2);
}

void AppController::loop()
{
	osDelay(1000);
}

void AppController::ControlTaskEntry(void const *argument)
{
	AppController *app = (AppController *)argument;
	app->control.Run();
}

void AppController::DisplayTaskEntry(void const *argument)
{
	AppController *app = (AppController *)argument;
	app->display.RunDisplayTask();
}

void AppController::UiTaskEntry(void const *argument)
{
	AppController *app = (AppController *)argument;
	app->UiTask();
}

UInt8 AppController::ResetButtonsHeld()
{
	return HAL_GPIO_ReadPin(BTN3_GPIO_Port, BTN3_Pin) == GPIO_PIN_RESET &&
		   HAL_GPIO_ReadPin(BTN4_GPIO_Port, BTN4_Pin) == GPIO_PIN_RESET;
}

void AppController::SampleBattery()
{
	UInt16 millivolts = vbat.Sample();
	display.Context().model.vbatMv = millivolts;
	control.PublishVbat(millivolts);
}

void AppController::Boot()
{
	MenuContext &ctx = display.Context();
	UInt8 resetHeld = ResetButtonsHeld();

	display.InitPanel();
	display.ShowSplash("FIRMDEV", "V1  " FIRMDEV_FIRMWARE_VERSION);

	vbat.Init();
	SampleBattery();

	UInt8 status = storageManagement.Mount(ctx.model.run.config, ctx.model.run.pid, ctx.model.run.masks);
	ctx.model.storageStatus = status;
	if (status != StorageManagementService::MountNoDevice) {
		if (storageManagement.LoadInto(buzzer) > 0) input.SetClickTone(0);
	}
	ctx.LoadHeader();
	control.ApplyConfig(ctx.model.run.config);

	osDelay(SplashMs);

	if (resetHeld) {
		display.ShowSplash("RESET", "release the buttons");
		osDelay(ResetHoldMs);
		while (ResetButtonsHeld()) osDelay(10);
		osDelay(20);
	}

	if (status == StorageManagementService::MountNoDevice) {
		display.Start(PageHome);
		ctx.Message("EEPROM error", 3000);
	} else if (status == StorageManagementService::MountUnformatted) {
		ctx.model.resetScope = StorageManagementService::ResetAll;
		display.Start(PageReset);
	} else if (resetHeld) {
		ctx.model.resetScope = StorageManagementService::ResetConfig;
		display.Start(PageReset);
	} else {
		display.Start(PageHome);
	}
}

void AppController::UiTask()
{
	Boot();

	UInt32 wake = osKernelSysTick();
	UInt32 lastBattery = wake;

	for (;;) {
		display.Tick();
		buzzer.Routine();

		UInt32 now = osKernelSysTick();
		if ((UInt32)(now - lastBattery) >= VbatPeriodMs) {
			lastBattery = now;
			SampleBattery();
		}

		osDelayUntil(&wake, InputService::TickMs);
	}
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

extern "C" void __cxa_pure_virtual(void)
{
	while (1) {
	}
}
