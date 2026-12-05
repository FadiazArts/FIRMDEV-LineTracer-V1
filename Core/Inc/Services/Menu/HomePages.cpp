/*
 * HomePages.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <Menu/MenuPages.h>

void HomePage::OnEnter(MenuContext &ctx)
{
	(void)ctx;
	runView = 0;
	lowBattery = 0;
}

UInt8 HomePage::OnPressEdge(MenuContext &ctx)
{
	if (!runView) return 0;

	ctx.control.Stop();
	runView = 0;
	lowBattery = 0;
	ctx.Invalidate();
	return 1;
}

void HomePage::OnInput(MenuContext &ctx, InputEvent event)
{
	if (runView) return;

	ProgramHeader &header = ctx.model.header;

	switch (event) {
	case EventEnter:
		ctx.Push(PageMain);
		break;

	case EventInc:
		if (header.checkpointSel < Robot::CheckpointCount - 1) {
			header.checkpointSel++;
			ctx.SaveHeader();
		}
		break;

	case EventDec:
		if (header.checkpointSel > 0) {
			header.checkpointSel--;
			ctx.SaveHeader();
		}
		break;

	case EventBack:
		switch (ctx.StartRun()) {
		case StartOk:
			runView = 1;
			seenRun = 0;
			startMs = ctx.Now();
			break;
		case StartLowBattery:
			runView = 1;
			lowBattery = 1;
			break;
		case StartNoStorage:
			ctx.Message("EEPROM error");
			break;
		case StartPoolFull:
			ctx.Message("GoTo: max 3 prog", 1500);
			break;
		case StartLoadError:
			ctx.Message("Load error");
			break;
		default:
			ctx.Message("Busy");
			break;
		}
		break;

	default:
		break;
	}
}

void HomePage::Render(MenuContext &ctx, SSD1315 &lcd)
{
	if (runView) RenderRun(ctx, lcd);
	else RenderIdle(ctx, lcd);
}

void HomePage::RenderIdle(MenuContext &ctx, SSD1315 &lcd)
{
	const UiModel &m = ctx.model;
	String text;

	String right = Ui::Volts(m.vbatMv);
	Ui::Title(lcd, "FIRMDEV", right.c_str());

	Ui::SensorBars(lcd, 8, 31, m.telemetry);
	Ui::SensorBoxes(lcd, 41, 6, m.telemetry.sensByte);

	text.Format("CP%u-i%u", (unsigned)m.header.checkpointSel,
			 (unsigned)m.header.checkpoint[m.header.checkpointSel]);
	lcd.DrawText(0, 6, text.c_str());
	text = Ui::ProgramName(m.run.config.progSel, m.header.inverted);
	lcd.DrawText((UInt8)(SSD1315::Columns - text.Length()), 6, text.c_str());

	if (m.telemetry.sensorFault) {
		Ui::Center(lcd, 7, "SENSOR FAULT");
	} else if (m.storageStatus == StorageManagementService::MountNoDevice) {
		Ui::Center(lcd, 7, "EEPROM ERROR");
	} else {
		lcd.DrawText(0, 7, "B3:Run   B4:Menu");
	}
}

void HomePage::RenderRun(MenuContext &ctx, SSD1315 &lcd)
{
	const UiModel &m = ctx.model;
	const ControlTelemetry &t = m.telemetry;
	String text;

	if (lowBattery) {
		Ui::Title(lcd, "FIRMDEV");
		Ui::Center(lcd, 2, "Low Battery!");
		text = Ui::Volts(m.vbatMv);
		Ui::BigText(lcd, (UInt8)((SSD1315::Width - text.Length() * 12) / 2), 32, text.c_str());
		return;
	}

	if (t.mode == ModeRun) seenRun = 1;
	UInt8 starting = !seenRun && (UInt32)(ctx.Now() - startMs) < StartGraceMs;
	UInt8 running = (t.mode == ModeRun);

	if (starting) text = Ui::ProgramName(m.run.program, m.header.inverted);
	else text = Ui::ProgramName(t.program, t.inverted);
	Ui::Title(lcd, "RUN", text.c_str());

	text.Format("i%u", (unsigned)(starting ? m.run.startIndex : t.index));
	Ui::BigText(lcd, 0, 12, text.c_str());

	const char *status;
	if (starting)                           status = "READY";
	else if (t.timeout)                     status = "TIMEOUT";
	else if (!running)                      status = t.sensorFault ? "FAULT" : "STOP";
	else if (t.phase == PhasePreDelay)      status = "READY";
	else if (t.phase == PhaseScan)          status = "SCAN";
	else if (t.phase >= PhaseTerminate)     status = "STOP";
	else                                    status = "RUN";
	Ui::BigText(lcd, 0, 34, status);

	if (!starting && (!running || t.timeout || t.phase >= PhaseTerminate)) {
		String time = Ui::RunTime(t.runTime);
		text.Format("Time %s", time.c_str());
	} else {
		text.Format("Pos %d", (int)t.linePos);
	}
	lcd.DrawText(0, 7, text.c_str());
}

namespace {
	const char *const ResetNames[4] = { "Conf", "PID", "Prog", "All" };
}

void ResetPage::OnEnter(MenuContext &ctx)
{
	scope = ctx.model.resetScope;
	if (scope < StorageManagementService::ResetConfig || scope > StorageManagementService::ResetAll) {
		scope = StorageManagementService::ResetConfig;
	}
	state = StateSelect;
}

void ResetPage::OnTick(MenuContext &ctx)
{
	if (state != StateErasingShown) return;

	osDelay(60);

	UiModel &m = ctx.model;
	UInt8 ok = ctx.storage.FactoryReset(scope, m.run.config, m.run.pid, m.run.masks);
	ctx.ReloadAll();
	m.pidSel = 0;
	m.stepIndex = 0;
	ctx.control.ApplyConfig(m.run.config);

	ctx.Message(ok ? "Reset done" : "EEPROM error", 1000);
	ctx.Replace(PageHome);
}

void ResetPage::OnInput(MenuContext &ctx, InputEvent event)
{
	if (state >= StateErasing) return;

	if (state == StateSelect) {
		switch (event) {
		case EventNext:
		case EventInc:
			if (scope < StorageManagementService::ResetAll) scope++;
			break;
		case EventPrev:
		case EventDec:
			if (scope > StorageManagementService::ResetConfig) scope--;
			break;
		case EventEnter:
			state = StateConfirm;
			break;
		case EventBack:
			ctx.Message("CANCEL");
			ctx.Replace(PageHome);
			break;
		default:
			break;
		}
		return;
	}

	if (event == EventEnter) {
		state = StateErasing;
	} else if (event == EventBack) {
		ctx.Message("CANCEL");
		ctx.Replace(PageHome);
	}
}

void ResetPage::Render(MenuContext &ctx, SSD1315 &lcd)
{
	(void)ctx;
	String text;

	Ui::Title(lcd, "RESET MENU");

	if (state >= StateErasing) {
		Ui::Center(lcd, 3, "Erasing...");
		if (state == StateErasing) state = StateErasingShown;
		return;
	}

	if (state == StateConfirm) {
		text.Format("Reset %s?", ResetNames[scope - 1]);
		Ui::Center(lcd, 2, text.c_str());
		Ui::Center(lcd, 3, "CONFIRM");
		lcd.DrawText(0, 6, "N:BTN3        Y:BTN4");
		return;
	}

	for (UInt8 i = 0; i < 4; i++) {
		Ui::Row(lcd, (UInt8)(2 + i), ResetNames[i], "", (UInt8)(i + 1 == scope));
	}
	lcd.DrawText(0, 7, "B4:Select  B3:Exit");
}

void AboutPage::OnInput(MenuContext &ctx, InputEvent event)
{
	if (event == EventBack || event == EventEnter) ctx.Pop();
}

void AboutPage::Render(MenuContext &ctx, SSD1315 &lcd)
{
	String text;

	Ui::Title(lcd, "VBAT / ABOUT");

	text = Ui::Volts(ctx.model.vbatMv);
	Ui::BigText(lcd, (UInt8)((SSD1315::Width - text.Length() * 12) / 2), 12, text.c_str());

	Ui::Center(lcd, 4, "FIRMDEV V1 " FIRMDEV_FIRMWARE_VERSION);
}
