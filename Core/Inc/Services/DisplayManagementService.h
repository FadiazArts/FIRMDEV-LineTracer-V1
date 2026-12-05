/*
 * DisplayManagementService.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_DISPLAYMANAGEMENTSERVICE_H_
#define INC_SERVICES_DISPLAYMANAGEMENTSERVICE_H_

#include <cmsis_os.h>
#include <Menu/MenuCore.h>
#include <Menu/MenuPages.h>

class DisplayManagementService {
public:
	static constexpr UInt32 SignalFlush          = 0x01;
	static constexpr UInt8  StackDepth           = 5;
	static constexpr UInt32 MinRenderIntervalMs  = 40;
	static constexpr UInt32 PanelRetryMs         = 1000;
	static constexpr UInt8  FlushRetryLimit      = 5;

	DisplayManagementService(SSD1315 &lcd, InputService &input,
							 StorageManagementService &storage, ControlPort &control);

	void Attach(osMutexId framebufferMutex, osThreadId displayThread);

	MenuContext &Context() { return ctx; }

	UInt8 InitPanel();
	void ShowSplash(const char *title, const char *subtitle);

	void Start(UInt8 page);

	void Tick();

	void RunDisplayTask();

private:
	SSD1315 &lcd;
	InputService &input;
	MenuContext ctx;

	osMutexId fbMutex;
	osThreadId displayThread;
	volatile UInt8 redrawRequest;

	MenuPage *stack[StackDepth];
	UInt8 depth;
	UInt32 lastRender;

	HomePage        home;
	MainMenuPage    mainMenu;
	ProgramSidePage programSide;
	StepEditorPage  stepEditor;
	IndexSidePage   indexSide;
	MaskEditorPage  maskEditor;
	CheckpointPage  checkpoint;
	PidPage         pid;
	SensorPage      sensor;
	CalibrationPage calibration;
	MotorOffsetPage motorOffset;
	SelfTestPage    selfTest;
	PrescalerPage   prescaler;
	AboutPage       about;
	SettingsPage    settings;
	ResetPage       reset;

	MenuPage *PageById(UInt8 id);
	MenuPage *Top() { return depth ? stack[depth - 1] : (MenuPage *)&home; }
	void Navigate();
	void Render();
	void DrawMessage();
	void RequestFlush();
};

#endif
