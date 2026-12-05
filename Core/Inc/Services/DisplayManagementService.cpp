/*
 * DisplayManagementService.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include <DisplayManagementService.h>

DisplayManagementService::DisplayManagementService(SSD1315 &lcd, InputService &input,
												   StorageManagementService &storage,
												   ControlPort &control) :
		lcd(lcd),
		input(input),
		ctx(storage, control, input),
		fbMutex(NULL),
		displayThread(NULL),
		redrawRequest(0),
		depth(0),
		lastRender(0)
{
	for (UInt8 i = 0; i < StackDepth; i++) stack[i] = NULL;
}

void DisplayManagementService::Attach(osMutexId framebufferMutex, osThreadId thread)
{
	fbMutex = framebufferMutex;
	displayThread = thread;
}

MenuPage *DisplayManagementService::PageById(UInt8 id)
{
	switch (id) {
	case PageMain:        return &mainMenu;
	case PageProgramSide: return &programSide;
	case PageStepEditor:  return &stepEditor;
	case PageIndexSide:   return &indexSide;
	case PageMaskEditor:  return &maskEditor;
	case PageCheckpoint:  return &checkpoint;
	case PagePid:         return &pid;
	case PageSensor:      return &sensor;
	case PageCalibration: return &calibration;
	case PageMotorOffset: return &motorOffset;
	case PageSelfTest:    return &selfTest;
	case PagePrescaler:   return &prescaler;
	case PageAbout:       return &about;
	case PageSettings:    return &settings;
	case PageReset:       return &reset;
	default:              return &home;
	}
}

UInt8 DisplayManagementService::InitPanel()
{
	if (fbMutex) osMutexWait(fbMutex, osWaitForever);
	UInt8 ok = lcd.Init();
	if (fbMutex) osMutexRelease(fbMutex);
	return ok;
}

void DisplayManagementService::ShowSplash(const char *title, const char *subtitle)
{
	if (fbMutex) osMutexWait(fbMutex, osWaitForever);
	lcd.Clear();
	UInt8 length = 0;
	while (title[length]) length++;
	Ui::BigText(lcd, (UInt8)((SSD1315::Width - length * 12) / 2), 16, title);
	if (subtitle != NULL) Ui::Center(lcd, 5, subtitle);
	if (fbMutex) osMutexRelease(fbMutex);
	RequestFlush();
}

void DisplayManagementService::Start(UInt8 page)
{
	ctx.now = osKernelSysTick();
	ctx.Replace(page);
	Navigate();
	ctx.dirty = 1;
}

void DisplayManagementService::Navigate()
{
	for (UInt8 guard = 0; guard < 4 && ctx.navAction != MenuContext::NavNone; guard++) {
		UInt8 action = ctx.navAction;
		UInt8 id = ctx.navPage;
		ctx.navAction = MenuContext::NavNone;
		ctx.dirty = 1;

		switch (action) {
		case MenuContext::NavPush:
			if (depth < StackDepth) {
				stack[depth++] = PageById(id);
				Top()->OnEnter(ctx);
			}
			break;

		case MenuContext::NavPop:
			if (depth > 1) {
				Top()->OnExit(ctx);
				depth--;
				Top()->OnResume(ctx);
			}
			break;

		case MenuContext::NavReplace:
			while (depth > 0) {
				Top()->OnExit(ctx);
				depth--;
			}
			stack[depth++] = PageById(id);
			Top()->OnEnter(ctx);
			break;

		default:
			break;
		}
	}
	ctx.navAction = MenuContext::NavNone;
}

void DisplayManagementService::Tick()
{
	ctx.now = osKernelSysTick();

	input.Poll();
	ctx.control.ReadTelemetry(ctx.model.telemetry);

	if (redrawRequest) {
		redrawRequest = 0;
		ctx.dirty = 1;
	}

	if (depth == 0) return;

	Top()->OnTick(ctx);
	Navigate();

	if (input.TakePressEdge()) {
		if (Top()->OnPressEdge(ctx)) {
			input.Swallow();
			ctx.dirty = 1;
		}
		Navigate();
	}

	for (InputEvent event = input.Pop(); event != EventNone; event = input.Pop()) {
		Top()->OnInput(ctx, event);
		ctx.dirty = 1;
		Navigate();
	}

	if (ctx.messageUntil != 0 && (Int32)(ctx.now - ctx.messageUntil) >= 0) {
		ctx.messageUntil = 0;
		ctx.message.Clear();
		ctx.dirty = 1;
	}

	UInt16 refresh = Top()->RefreshMs(ctx);
	if (refresh != 0 && (UInt32)(ctx.now - lastRender) >= refresh) ctx.dirty = 1;

	if (ctx.dirty && (UInt32)(ctx.now - lastRender) >= MinRenderIntervalMs) Render();
}

void DisplayManagementService::DrawMessage()
{
	lcd.FillRect(6, 18, 116, 22, 0);
	lcd.FillRect(6, 18, 116, 1, 1);
	lcd.FillRect(6, 39, 116, 1, 1);
	lcd.FillRect(6, 18, 1, 22, 1);
	lcd.FillRect(121, 18, 1, 22, 1);
	Ui::Center(lcd, 3, ctx.message.c_str());
}

void DisplayManagementService::Render()
{
	if (fbMutex != NULL && osMutexWait(fbMutex, 0) != osOK) return;

	lcd.Clear();
	Top()->Render(ctx, lcd);
	if (!ctx.message.IsEmpty()) DrawMessage();

	if (fbMutex != NULL) osMutexRelease(fbMutex);

	ctx.dirty = 0;
	lastRender = ctx.now;
	RequestFlush();
}

void DisplayManagementService::RequestFlush()
{
	if (displayThread != NULL) osSignalSet(displayThread, (int32_t)SignalFlush);
}

void DisplayManagementService::RunDisplayTask()
{
	UInt8 failures = 0;

	for (;;) {
		osSignalWait((int32_t)SignalFlush, lcd.IsReady() ? (UInt32)osWaitForever : (UInt32)PanelRetryMs);

		osMutexWait(fbMutex, osWaitForever);
		UInt8 ok;
		if (!lcd.IsReady()) {
			ok = lcd.Init();
			if (ok) redrawRequest = 1;
		} else {
			ok = lcd.Flush();
			if (ok) {
				failures = 0;
			} else if (++failures >= FlushRetryLimit) {
				failures = 0;
				ok = lcd.Init();
				if (ok) redrawRequest = 1;
			}
		}
		osMutexRelease(fbMutex);

		if (!ok && lcd.IsReady()) {
			osDelay(20);
			osSignalSet(osThreadGetId(), (int32_t)SignalFlush);
		}
	}
}
