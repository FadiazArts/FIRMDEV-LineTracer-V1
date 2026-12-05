/*
 * MenuCore.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <Menu/MenuCore.h>
#include <Helper/Font6x8.h>
#include <string.h>

namespace Ui {
	const char *const CommandNames[StepCommandCount] = {
		"Run", "Left", "Right", "Fwrd", "Revrs", "Stop", "GoTo", "End"
	};
	const char *const ColorNames[LineColorCount] = { "Auto", "Black", "White" };
	const char *const LineModeNames[LineModeCount] = { "Nline", "Cline", "Sline", "Lline", "Rline" };
	const char *const PidModeNames[PidModeCount] = { "RDC", "DIF" };
	const char *const MaskLogicNames[MaskLogicCount] = { "ALL on", "ANY on", "ALL off", "ANY off" };
	const char *const OffOn[2] = { "OFF", "ON" };
	const char *const SensorNames[Robot::SensorCount + 1] = {
		"--", "L7", "L6", "L5", "L4", "L3", "L2", "L1",
		"R1", "R2", "R3", "R4", "R5", "R6", "R7"
	};
	const char *const MotorTestNames[MotorTestCount] = { "Stop", "Revrs", "Fwrd", "Right", "Left" };
}

void Ui::Title(SSD1315 &lcd, const char *text, const char *right)
{
	lcd.FillRect(0, 0, SSD1315::Width, 8, 0);
	lcd.DrawText(0, 0, text);
	if (right != NULL) {
		UInt8 length = (UInt8)strlen(right);
		if (length > SSD1315::Columns) length = SSD1315::Columns;
		lcd.DrawText((UInt8)(SSD1315::Columns - length), 0, right);
	}
	lcd.InvertRow(0);
}

void Ui::Row(SSD1315 &lcd, UInt8 row, const char *label, const char *value, UInt8 selected)
{
	lcd.DrawText(0, row, selected ? ">" : " ");
	lcd.DrawText(1, row, label);
	if (value != NULL && value[0] != 0) {
		UInt8 length = (UInt8)strlen(value);
		if (length > SSD1315::Columns - 2) length = SSD1315::Columns - 2;
		lcd.DrawText((UInt8)(SSD1315::Columns - 1 - length), row, value);
	}
	if (selected) lcd.InvertRow(row);
}

void Ui::Center(SSD1315 &lcd, UInt8 row, const char *text)
{
	UInt8 length = (UInt8)strlen(text);
	if (length > SSD1315::Columns) length = SSD1315::Columns;
	lcd.DrawString((UInt8)((SSD1315::Width - length * Font6x8::Width) / 2), row, text);
}

void Ui::SensorBoxes(SSD1315 &lcd, UInt8 y, UInt8 h, UInt16 bits)
{
	for (UInt8 i = 0; i < Robot::SensorCount; i++) {
		UInt8 x = (UInt8)(1 + i * 9);
		if (SensorBit(bits, i)) {
			lcd.FillRect(x, y, 8, h, 1);
		} else {
			lcd.FillRect(x, y, 8, 1, 1);
			lcd.FillRect(x, (UInt8)(y + h - 1), 8, 1, 1);
			lcd.FillRect(x, y, 1, h, 1);
			lcd.FillRect((UInt8)(x + 7), y, 1, h, 1);
		}
	}
}

void Ui::SensorBars(SSD1315 &lcd, UInt8 y, UInt8 h, const ControlTelemetry &telemetry)
{
	UInt32 divider = (UInt32)(telemetry.threshold ? telemetry.threshold : 1) * 17U;

	for (UInt8 i = 0; i < Robot::SensorCount; i++) {
		UInt8 x = (UInt8)(1 + i * 9);
		UInt16 raw = telemetry.raw[i];

		if (raw > 1015) {
			lcd.DrawChar((UInt8)(x + 1), (UInt8)(y / 8), 'x');
			continue;
		}

		UInt32 level = (UInt32)raw * 90U / divider;
		if (level > 8) level = 8;
		UInt8 height = (UInt8)(level * h / 8U);
		if (height > 0) lcd.FillRect(x, (UInt8)(y + h - height), 8, height, 1);
		else lcd.FillRect(x, (UInt8)(y + h - 1), 8, 1, 1);
	}
}

void Ui::BigText(SSD1315 &lcd, UInt8 x, UInt8 y, const char *text)
{
	for (; *text; text++, x = (UInt8)(x + 2 * Font6x8::Width)) {
		char c = *text;
		if (c < Font6x8::First || c > Font6x8::Last) c = '?';
		const UInt8 *glyph = Font6x8::Glyphs[c - Font6x8::First];

		for (UInt8 col = 0; col < Font6x8::GlyphBytes; col++) {
			for (UInt8 bit = 0; bit < 8; bit++) {
				if (glyph[col] & (1U << bit)) {
					lcd.FillRect((UInt8)(x + col * 2), (UInt8)(y + bit * 2), 2, 2, 1);
				}
			}
		}
	}
}

String Ui::Volts(UInt16 millivolts)
{
	String text;
	text.Format("%u.%02uV",
			 (unsigned)(millivolts / 1000U), (unsigned)((millivolts % 1000U) / 10U));
	return text;
}

String Ui::ProgramName(UInt8 program, UInt8 inverted)
{
	String text("P");
	text.Append(program + 1);
	if (inverted) text.Append('\'');
	return text;
}

String Ui::RunTime(UInt16 tenths)
{
	String text;
	text.Format("%u:%02u.%u",
			 (unsigned)(tenths / 600U), (unsigned)((tenths % 600U) / 10U), (unsigned)(tenths % 10U));
	return text;
}

MenuContext::MenuContext(StorageManagementService &storage, ControlPort &control, InputService &input) :
		storage(storage),
		control(control),
		input(input),
		navAction(NavNone),
		navPage(PageHome),
		dirty(1),
		now(0),
		messageUntil(0)
{
	memset(&model, 0, sizeof(model));
	model.resetScope = StorageManagementService::ResetConfig;
}

void MenuContext::Message(const char *text, UInt16 durationMs)
{
	message = text;
	messageUntil = now + durationMs;
	if (messageUntil == 0) messageUntil = 1;
	dirty = 1;
}

void MenuContext::SaveConfig(UInt8 apply)
{
	if (model.storageStatus != StorageManagementService::MountNoDevice) {
		if (!storage.SaveConfig(model.run.config)) Message("EEPROM error");
	}
	if (apply) control.ApplyConfig(model.run.config);
}

static void SanitizeHeader(ProgramHeader &header)
{
	if (header.stopIndex > Robot::StepCount) header.stopIndex = Robot::StepCount;
	if (header.startSpeed > 100) header.startSpeed = 100;
	if (header.checkpointSel >= Robot::CheckpointCount) header.checkpointSel = 0;
	for (UInt8 i = 0; i < Robot::CheckpointCount; i++) {
		if (header.checkpoint[i] > Robot::StepCount) header.checkpoint[i] = 0;
	}
}

void MenuContext::LoadHeader()
{
	UInt8 program = model.run.config.progSel;
	if (program >= Robot::ProgramCount) program = model.run.config.progSel = 0;

	if (model.storageStatus == StorageManagementService::MountNoDevice ||
		!storage.LoadProgramHeader(program, model.header)) {
		StorageManagementService::DefaultProgramHeader(model.header);
	}
	SanitizeHeader(model.header);
}

void MenuContext::SaveHeader()
{
	if (model.storageStatus == StorageManagementService::MountNoDevice) return;
	if (!storage.SaveProgramHeader(model.run.config.progSel, model.header)) Message("EEPROM error");
}

void MenuContext::SelectProgram(UInt8 program)
{
	if (program >= Robot::ProgramCount) return;
	model.run.config.progSel = program;
	LoadHeader();
	SaveConfig(0);
}

void MenuContext::ReloadAll()
{
	model.storageStatus = storage.Mount(model.run.config, model.run.pid, model.run.masks);
	LoadHeader();
}

UInt8 MenuContext::StartRun()
{
	if (model.storageStatus == StorageManagementService::MountNoDevice) return StartNoStorage;

	UInt16 vbat = model.vbatMv;
	if (vbat >= Robot::VbatPresentMv && vbat <= Robot::VbatMinimumMv) return StartLowBattery;
	if (!IsControlIdle()) return StartBusy;

	ProgramPool &pool = control.Pool();
	pool.Clear();

	UInt8 program = model.run.config.progSel;
	ProgramImage *image = pool.Allocate(program);
	if (image == NULL || !storage.LoadProgram(program, *image)) return StartLoadError;
	SanitizeHeader(image->header);

	for (UInt8 slot = 0; slot < pool.GetCount(); slot++) {
		const ProgramImage *source = pool.Find(pool.GetProgramId(slot));
		if (source == NULL) continue;

		UInt8 targets[Robot::ProgramCount];
		UInt8 count = ProgramPool::CollectGoToTargets(*source, targets, Robot::ProgramCount);
		for (UInt8 k = 0; k < count; k++) {
			UInt8 target = targets[k];
			if (target >= Robot::ProgramCount || pool.Find(target) != NULL) continue;

			ProgramImage *next = pool.Allocate(target);
			if (next == NULL) return StartPoolFull;
			if (!storage.LoadProgram(target, *next)) return StartLoadError;
			SanitizeHeader(next->header);
		}
	}

	model.run.program    = program;
	model.run.startIndex = model.header.checkpoint[model.header.checkpointSel];
	model.run.testPd     = 0;
	model.run.vbatMv     = vbat;

	return control.StartRun(model.run) ? (UInt8)StartOk : (UInt8)StartBusy;
}

UInt8 MenuContext::StartTestPd()
{
	if (!IsControlIdle()) return 0;

	UInt8 sel = model.pidSel;
	model.run.testGains  = (sel == 0 || sel > Robot::PidSetCount) ? model.run.pid.scan
																  : model.run.pid.set[sel - 1];
	model.run.program    = model.run.config.progSel;
	model.run.startIndex = 0;
	model.run.testPd     = 1;
	model.run.vbatMv     = model.vbatMv;

	return control.StartTestPd(model.run);
}

void FieldListPage::OnEnter(MenuContext &ctx)
{
	(void)ctx;
	cursor = 0;
	top = 0;
}

void FieldListPage::ClampCursor(MenuContext &ctx)
{
	UInt8 count = Count(ctx);
	if (count == 0) cursor = 0;
	else if (cursor >= count) cursor = (UInt8)(count - 1);
}

void FieldListPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	FieldSpec spec;
	Spec(ctx, index, spec);

	switch (spec.kind) {
	case FieldChoice:
		if (spec.names != NULL && value >= 0 && value <= spec.max) {
			text = spec.names[value];
		} else {
			text.Clear();
		}
		break;
	case FieldNumber:
		text.Clear();
		text.Append(value);
		break;
	default:
		text.Clear();
		break;
	}
}

void FieldListPage::OnInput(MenuContext &ctx, InputEvent event)
{
	UInt8 count = Count(ctx);
	ClampCursor(ctx);

	switch (event) {
	case EventNext:
		if (count == 0) break;
		if (cursor + 1 < count) cursor++;
		else if (WrapCursor()) cursor = 0;
		break;

	case EventPrev:
		if (count == 0) break;
		if (cursor > 0) cursor--;
		else if (WrapCursor()) cursor = (UInt8)(count - 1);
		break;

	case EventInc:
	case EventDec: {
		if (count == 0) break;
		FieldSpec spec;
		Spec(ctx, cursor, spec);
		if (spec.kind == FieldAction) break;

		Int16 value = Get(ctx, cursor);
		Int32 next = (Int32)value + (event == EventInc ? 1 : -1);
		next = Clamp(next, spec.min, spec.max);
		if (next != value) Set(ctx, cursor, (Int16)next);
		break;
	}

	case EventEnter:
		if (count) OnEnterKey(ctx, cursor);
		break;

	case EventEnterLong:
		if (count) OnEnterLong(ctx, cursor);
		break;

	case EventBack:
		OnBack(ctx);
		break;

	default:
		break;
	}

	ClampCursor(ctx);
}

void FieldListPage::Render(MenuContext &ctx, SSD1315 &lcd)
{
	String text;
	String value;

	Title(ctx, text);
	Ui::Title(lcd, text.c_str());

	ClampCursor(ctx);
	UInt8 count = Count(ctx);
	UInt8 first = FirstRow();
	UInt8 rows = (UInt8)(SSD1315::Rows - first);

	if (cursor < top) top = cursor;
	if (cursor >= top + rows) top = (UInt8)(cursor - rows + 1);
	if (top + rows > count) top = (count > rows) ? (UInt8)(count - rows) : 0;

	for (UInt8 r = 0; r < rows; r++) {
		UInt8 index = (UInt8)(top + r);
		if (index >= count) break;

		FieldSpec spec;
		Spec(ctx, index, spec);
		Format(ctx, index, Get(ctx, index), value);
		Ui::Row(lcd, (UInt8)(first + r), spec.label, value.c_str(), index == cursor);
	}

	if (top > 0) lcd.DrawChar(SSD1315::Width - 6, first, '^');
	if (top + rows < count) lcd.DrawChar(SSD1315::Width - 6, SSD1315::Rows - 1, 'v');

	RenderExtra(ctx, lcd);
}
