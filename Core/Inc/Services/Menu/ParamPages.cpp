/*
 * ParamPages.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <Menu/MenuPages.h>

namespace {
	void SetSpec(FieldSpec &spec, const char *label, UInt8 kind, Int16 min, Int16 max,
				 const char *const *names = NULL)
	{
		spec.label = label;
		spec.kind = kind;
		spec.min = min;
		spec.max = max;
		spec.names = names;
	}

	String PidSelName(UInt8 sel)
	{
		String text("S");
		if (sel != 0) {
			text.Clear();
			text.Append(sel);
		}
		return text;
	}

	enum PidChange : UInt8 { ChangedPid = 0x01, ChangedConfig = 0x02 };
}

PidGains &PidPage::Gains(MenuContext &ctx)
{
	UInt8 sel = ctx.model.pidSel;
	if (sel == 0 || sel > Robot::PidSetCount) return ctx.model.run.pid.scan;
	return ctx.model.run.pid.set[sel - 1];
}

void PidPage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
	changed = 0;
}

void PidPage::Title(MenuContext &ctx, String &text)
{
	if (ctx.model.pidSel == 0) text = "PID SCAN";
	else text.Format("PID PD%u", (unsigned)ctx.model.pidSel);
}

UInt8 PidPage::Count(MenuContext &ctx)
{
	return ctx.model.pidSel == 0 ? 5 : 4;
}

void PidPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	switch (index) {
	case 0:  SetSpec(spec, "Kp", FieldNumber, 0, 255); break;
	case 1:  SetSpec(spec, "Ki", FieldNumber, 0, 255); break;
	case 2:  SetSpec(spec, "Kd", FieldNumber, 0, 255); break;
	case 3:  SetSpec(spec, "Mode", FieldChoice, 0, PidModeCount - 1, Ui::PidModeNames); break;
	default: SetSpec(spec, "Scan V", FieldNumber, 0, 100); break;
	}
}

Int16 PidPage::Get(MenuContext &ctx, UInt8 index)
{
	const PidGains &g = Gains(ctx);
	switch (index) {
	case 0:  return g.kp;
	case 1:  return g.ki;
	case 2:  return g.kd;
	case 3:  return g.mode;
	default: return ctx.model.run.config.scanSpeed;
	}
}

void PidPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	PidGains &g = Gains(ctx);
	UInt8 v = (UInt8)value;
	switch (index) {
	case 0:  g.kp = v; break;
	case 1:  g.ki = v; break;
	case 2:  g.kd = v; break;
	case 3:  g.mode = v; break;
	default:
		ctx.model.run.config.scanSpeed = v;
		changed |= ChangedConfig;
		return;
	}
	changed |= ChangedPid;
}

void PidPage::OnBack(MenuContext &ctx)
{
	if ((changed & ChangedPid) &&
		ctx.model.storageStatus != StorageManagementService::MountNoDevice &&
		!ctx.storage.SavePidTable(ctx.model.run.pid)) {
		ctx.Message("EEPROM error");
	}
	if (changed & ChangedConfig) ctx.SaveConfig(1);
	changed = 0;
	ctx.Pop();
}

void SensorPage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
}

void SensorPage::Title(MenuContext &ctx, String &text)
{
	(void)ctx;
	text = "SENSOR CONFIG";
}

void SensorPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	UInt8 atc = ctx.model.run.config.useAtc;
	switch (index) {
	case 0:
		SetSpec(spec, "ATC", FieldChoice, 0, 1, Ui::OffOn);
		break;
	case 1:
		if (atc) SetSpec(spec, "DM (delta)", FieldNumber, 0, Robot::SensorMaxValue);
		else SetSpec(spec, "Calibrate", FieldAction, 0, 0);
		break;
	default:
		if (atc) SetSpec(spec, "TH (div)", FieldNumber, 0, 300);
		else SetSpec(spec, "Lo/Hi", FieldAction, 0, 0);
		break;
	}
}

Int16 SensorPage::Get(MenuContext &ctx, UInt8 index)
{
	const SystemConfig &c = ctx.model.run.config;
	switch (index) {
	case 0:  return c.useAtc;
	case 1:  return (Int16)c.atcDeltaMin;
	default: return (Int16)c.atcThresDiv;
	}
}

void SensorPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	SystemConfig &c = ctx.model.run.config;
	switch (index) {
	case 0:
		c.useAtc = (UInt8)value;
		ctx.SaveConfig(1);
		return;
	case 1:
		if (c.useAtc) c.atcDeltaMin = (UInt16)value;
		break;
	default:
		if (c.useAtc) c.atcThresDiv = (UInt16)value;
		break;
	}
	ctx.control.ApplyConfig(c);
}

void SensorPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	const SystemConfig &c = ctx.model.run.config;
	if (index == 2 && !c.useAtc) {
		text.Format("%u/%u", (unsigned)c.calLo, (unsigned)c.calHi);
		return;
	}
	FieldListPage::Format(ctx, index, value, text);
}

void SensorPage::OnEnterKey(MenuContext &ctx, UInt8 index)
{
	if (index == 1 && !ctx.model.run.config.useAtc) {
		if (ctx.IsControlIdle()) ctx.Push(PageCalibration);
		else ctx.Message("Busy");
	}
}

void SensorPage::OnBack(MenuContext &ctx)
{
	ctx.SaveConfig(1);
	ctx.Pop();
}

void SensorPage::RenderExtra(MenuContext &ctx, SSD1315 &lcd)
{
	const ControlTelemetry &t = ctx.model.telemetry;
	String text;

	Ui::SensorBoxes(lcd, 42, 8, t.sensByte);
	text.Format("T%u L%u H%u", (unsigned)t.threshold,
			 (unsigned)t.resultLow, (unsigned)t.resultHigh);
	lcd.DrawText(0, 7, text.c_str());
}

void CalibrationPage::OnEnter(MenuContext &ctx)
{
	mode = 1;
	ctx.control.Calibrate(1);
}

void CalibrationPage::OnExit(MenuContext &ctx)
{
	ctx.control.Stop();
}

void CalibrationPage::Finish(MenuContext &ctx)
{
	const ControlTelemetry &t = ctx.model.telemetry;
	SystemConfig &c = ctx.model.run.config;

	if (t.mode == ModeCalibrate && t.calibrationMode == 1) {
		c.calLo = t.calLo;
		c.calHi = t.calHi;
	} else if (t.mode == ModeCalibrate && t.calibrationMode == 2) {
		for (UInt8 i = 0; i < Robot::SensorCount; i++) {
			c.sensorOffset[i] = (t.raw[i] > t.resultLow) ? (UInt16)(t.raw[i] - t.resultLow) : 0;
		}
	}

	ctx.control.Stop();
	ctx.SaveConfig(1);
	ctx.Message("Saved", 600);
	ctx.Pop();
}

void CalibrationPage::OnInput(MenuContext &ctx, InputEvent event)
{
	switch (event) {
	case EventPrev:
		if (mode == 1) {
			mode = 2;
			ctx.control.Calibrate(2);
		}
		break;
	case EventEnter:
	case EventBack:
		Finish(ctx);
		break;
	default:
		break;
	}
}

void CalibrationPage::Render(MenuContext &ctx, SSD1315 &lcd)
{
	const ControlTelemetry &t = ctx.model.telemetry;
	String text;

	Ui::Title(lcd, mode == 1 ? "CALIBRATE MIN/MAX" : "CALIBRATE WHITE");
	Ui::SensorBars(lcd, 8, 31, t);

	if (mode == 1) {
		text.Format("Lo %u   Hi %u", (unsigned)t.calLo, (unsigned)t.calHi);
		lcd.DrawText(0, 5, text.c_str());
		lcd.DrawText(0, 6, "Sweep over the line");
		lcd.DrawText(0, 7, "B2:white  B3/B4:save");
	} else {
		lcd.DrawText(0, 5, "All sensors on white");
		lcd.DrawText(0, 7, "B3/B4: save offsets");
	}
}

void MotorOffsetPage::Title(MenuContext &ctx, String &text)
{
	(void)ctx;
	text = "MOTOR OFFSET";
}

void MotorOffsetPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	SetSpec(spec, index == 0 ? "Left" : "Right", FieldNumber, 1, 199);
}

Int16 MotorOffsetPage::Get(MenuContext &ctx, UInt8 index)
{
	const SystemConfig &c = ctx.model.run.config;
	return index == 0 ? c.motorOffsetL : c.motorOffsetR;
}

void MotorOffsetPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	SystemConfig &c = ctx.model.run.config;
	if (index == 0) c.motorOffsetL = (UInt8)value;
	else c.motorOffsetR = (UInt8)value;
}

void MotorOffsetPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	(void)ctx;
	(void)index;
	text.Format("%d%%", (int)value);
}

void MotorOffsetPage::OnBack(MenuContext &ctx)
{
	ctx.SaveConfig(1);
	ctx.Pop();
}

void SelfTestPage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
	motorMode = MotorTestStop;
	testing = 0;
}

void SelfTestPage::StopAll(MenuContext &ctx)
{
	if (testing || motorMode != MotorTestStop) ctx.control.Stop();
	testing = 0;
	motorMode = MotorTestStop;
}

void SelfTestPage::OnExit(MenuContext &ctx)
{
	StopAll(ctx);
}

UInt8 SelfTestPage::OnPressEdge(MenuContext &ctx)
{
	if (!testing) return 0;
	StopAll(ctx);
	ctx.Invalidate();
	return 1;
}

void SelfTestPage::OnInput(MenuContext &ctx, InputEvent event)
{
	FieldListPage::OnInput(ctx, event);

	if (cursor != 1 && motorMode != MotorTestStop) {
		motorMode = MotorTestStop;
		ctx.control.MotorTest(MotorTestStop);
	}
}

void SelfTestPage::Title(MenuContext &ctx, String &text)
{
	(void)ctx;
	text = "SELFTEST";
}

void SelfTestPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	if (index == 0) SetSpec(spec, "Test PID", FieldAction, 0, 0);
	else SetSpec(spec, "Motor", FieldChoice, 0, MotorTestCount - 1, Ui::MotorTestNames);
}

Int16 SelfTestPage::Get(MenuContext &ctx, UInt8 index)
{
	(void)ctx;
	return index == 1 ? motorMode : 0;
}

void SelfTestPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	if (index != 1 || testing) return;
	motorMode = (UInt8)value;
	ctx.control.MotorTest(motorMode);
}

void SelfTestPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	if (index == 0) {
		String sel = PidSelName(ctx.model.pidSel);
		text.Format("%s [%.3s]",
				 ctx.model.telemetry.mode == ModeTestPd ? "RUN" : "STOP", sel.c_str());
		return;
	}
	FieldListPage::Format(ctx, index, value, text);
}

void SelfTestPage::OnEnterKey(MenuContext &ctx, UInt8 index)
{
	if (index != 0 || testing) return;

	if (motorMode != MotorTestStop) {
		motorMode = MotorTestStop;
		ctx.control.MotorTest(MotorTestStop);
	}
	if (ctx.StartTestPd()) testing = 1;
	else ctx.Message("Busy");
}

void SelfTestPage::RenderExtra(MenuContext &ctx, SSD1315 &lcd)
{
	const ControlTelemetry &t = ctx.model.telemetry;
	String text;

	text.Format("Line pos %d", (int)t.linePos);
	lcd.DrawText(0, 4, text.c_str());
	Ui::SensorBoxes(lcd, 42, 8, t.sensByte);
	if (testing) lcd.DrawText(0, 7, "Any key: stop");
}

void PrescalerPage::Title(MenuContext &ctx, String &text)
{
	(void)ctx;
	text = "PRESCALERS";
}

void PrescalerPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	SetSpec(spec, index == 0 ? "T unit" : "D unit", FieldNumber, 1, 100);
}

Int16 PrescalerPage::Get(MenuContext &ctx, UInt8 index)
{
	const SystemConfig &c = ctx.model.run.config;
	return index == 0 ? c.prescT : c.prescD;
}

void PrescalerPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	SystemConfig &c = ctx.model.run.config;
	if (index == 0) c.prescT = (UInt8)value;
	else c.prescD = (UInt8)value;
}

void PrescalerPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	(void)ctx;
	(void)index;
	text.Format("%dms", (int)value);
}

void PrescalerPage::OnBack(MenuContext &ctx)
{
	ctx.SaveConfig(1);
	ctx.Pop();
}

void SettingsPage::Title(MenuContext &ctx, String &text)
{
	(void)ctx;
	text = "SETTINGS";
}

void SettingsPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	switch (index) {
	case 0:  SetSpec(spec, "Run Dly", FieldNumber, 5, 50); break;
	case 1:  SetSpec(spec, "Timeout", FieldNumber, 0, 50); break;
	case 2:  SetSpec(spec, "End Brake", FieldNumber, 0, 255); break;
	default: SetSpec(spec, "Vbat Comp", FieldNumber, 0, 200); break;
	}
}

Int16 SettingsPage::Get(MenuContext &ctx, UInt8 index)
{
	const SystemConfig &c = ctx.model.run.config;
	switch (index) {
	case 0:  return c.runDelay;
	case 1:  return c.timeout;
	case 2:  return c.brakeTime;
	default: return c.vbatComp;
	}
}

void SettingsPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	SystemConfig &c = ctx.model.run.config;
	UInt8 v = (UInt8)value;
	switch (index) {
	case 0:  c.runDelay = v; break;
	case 1:  c.timeout = v; break;
	case 2:  c.brakeTime = v; break;
	default: c.vbatComp = v; break;
	}
}

void SettingsPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	(void)ctx;
	switch (index) {
	case 0:
		text.Format("%d0ms", (int)value);
		break;
	case 1:
	case 3:
		if (value == 0) text = "OFF";
		else text.Format(index == 1 ? "%d.%ds" : "%d.%d",
					  (int)(value / 10), (int)(value % 10));
		break;
	default:
		text.Format("%dms", (int)value);
		break;
	}
}

void SettingsPage::OnBack(MenuContext &ctx)
{
	ctx.SaveConfig(1);
	ctx.Pop();
}
