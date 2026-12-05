/*
 * ProgramPages.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <Menu/MenuPages.h>

namespace {
	const char *const MaskLogicShort[MaskLogicCount] = { "&on", "|on", "&off", "|off" };

	void SetSpec(FieldSpec &spec, const char *label, UInt8 kind, Int16 min, Int16 max,
				 const char *const *names = NULL)
	{
		spec.label = label;
		spec.kind = kind;
		spec.min = min;
		spec.max = max;
		spec.names = names;
	}

	UInt16 EffectiveMask(const UiModel &m, UInt8 preset)
	{
		UInt16 mask = m.run.masks.mask[preset < Robot::MaskPresetCount ? preset : 0];
		return m.header.inverted ? MirrorSensorMask(mask) : mask;
	}
}

namespace {
	enum MainItem : UInt8 {
		MainProgram = 0, MainStopAt, MainCheckpoint, MainPid, MainSensor,
		MainMotorOffset, MainSelfTest, MainPrescaler, MainVbat, MainSettings
	};

	const char *const MainLabels[10] = {
		"Program", "Stop at i", "CheckPoint", "Set PID", "Sensor",
		"Motor Offset", "SelfTest", "Prescalers", "Vbat", "Settings"
	};
}

void MainMenuPage::Title(MenuContext &ctx, String &text)
{
	(void)ctx;
	text = "MENU";
}

void MainMenuPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	switch (index) {
	case MainProgram: SetSpec(spec, MainLabels[index], FieldNumber, 0, Robot::ProgramCount - 1); break;
	case MainStopAt:  SetSpec(spec, MainLabels[index], FieldNumber, 0, Robot::StepCount); break;
	case MainPid:     SetSpec(spec, MainLabels[index], FieldNumber, 0, Robot::PidSetCount); break;
	default:          SetSpec(spec, MainLabels[index < 10 ? index : 0], FieldAction, 0, 0); break;
	}
}

Int16 MainMenuPage::Get(MenuContext &ctx, UInt8 index)
{
	switch (index) {
	case MainProgram: return ctx.model.run.config.progSel;
	case MainStopAt:  return ctx.model.header.stopIndex;
	case MainPid:     return ctx.model.pidSel;
	default:          return 0;
	}
}

void MainMenuPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	switch (index) {
	case MainProgram:
		ctx.SelectProgram((UInt8)value);
		break;
	case MainStopAt:
		ctx.model.header.stopIndex = (UInt8)value;
		ctx.SaveHeader();
		break;
	case MainPid:
		ctx.model.pidSel = (UInt8)value;
		break;
	default:
		break;
	}
}

void MainMenuPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	switch (index) {
	case MainProgram:
		text = "[";
		text += Ui::ProgramName((UInt8)value, ctx.model.header.inverted);
		text += ']';
		break;
	case MainStopAt:
		text.Format("%d", (int)value);
		break;
	case MainPid:
		if (value == 0) text = "[S]";
		else text.Format("[%d]", (int)value);
		break;
	case MainVbat:
		text = Ui::Volts(ctx.model.vbatMv);
		break;
	default:
		text.Clear();
		break;
	}
}

void MainMenuPage::OnEnterKey(MenuContext &ctx, UInt8 index)
{
	static const UInt8 Target[10] = {
		PageStepEditor, PageCount, PageCheckpoint, PagePid, PageSensor,
		PageMotorOffset, PageSelfTest, PagePrescaler, PageAbout, PageSettings
	};
	if (index < 10 && Target[index] != PageCount) ctx.Push(Target[index]);
}

void MainMenuPage::OnEnterLong(MenuContext &ctx, UInt8 index)
{
	if (index == MainProgram) ctx.Push(PageProgramSide);
}

void ProgramSidePage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
	target = ctx.model.run.config.progSel;
}

void ProgramSidePage::Title(MenuContext &ctx, String &text)
{
	String name = Ui::ProgramName(ctx.model.run.config.progSel, ctx.model.header.inverted);
	text.Format("PROG MENU %.4s", name.c_str());
}

void ProgramSidePage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	switch (index) {
	case 0:  SetSpec(spec, "Copy to", FieldNumber, 0, Robot::ProgramCount - 1); break;
	case 1:  SetSpec(spec, ctx.model.header.inverted ? "Normal (Nrm)" : "Invert (Inv)", FieldAction, 0, 0); break;
	default: SetSpec(spec, "Delete", FieldAction, 0, 0); break;
	}
}

Int16 ProgramSidePage::Get(MenuContext &ctx, UInt8 index)
{
	(void)ctx;
	return index == 0 ? target : 0;
}

void ProgramSidePage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	(void)ctx;
	if (index == 0) target = (UInt8)value;
}

void ProgramSidePage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	(void)ctx;
	if (index == 0) text.Format("P%d", (int)value + 1);
	else text.Clear();
}

void ProgramSidePage::OnEnterKey(MenuContext &ctx, UInt8 index)
{
	UInt8 program = ctx.model.run.config.progSel;
	UInt8 ok;

	switch (index) {
	case 0:
		ok = ctx.storage.CopyProgram(program, target);
		ctx.Message(ok ? "Copied" : "EEPROM error");
		break;
	case 1:
		ok = ctx.storage.InvertProgram(program);
		ctx.LoadHeader();
		ctx.Message(ok ? (ctx.model.header.inverted ? "Inverted" : "Normal") : "EEPROM error");
		break;
	default:
		ok = ctx.storage.ClearProgram(program);
		ctx.LoadHeader();
		ctx.Message(ok ? "Deleted" : "EEPROM error");
		break;
	}
	ctx.Pop();
}

namespace {
	enum StepField : UInt8 {
		FieldIndex = 0, FieldStartTime, FieldStartSpeed, FieldCommand, FieldSensor,
		FieldColor, FieldDelay, FieldDelaySensor, FieldLeft, FieldRight,
		FieldFollowTime, FieldPid, FieldMode, FieldSpeed, FieldGoProgram, FieldGoIndex
	};

	const UInt8 LayoutStart[] = { FieldIndex, FieldStartTime, FieldStartSpeed };
	const UInt8 LayoutGoTo[]  = { FieldIndex, FieldCommand, FieldSensor, FieldColor,
								  FieldGoProgram, FieldGoIndex };
	const UInt8 LayoutEnd[]   = { FieldIndex, FieldCommand, FieldSensor, FieldColor };
	const UInt8 LayoutStep[]  = { FieldIndex, FieldCommand, FieldSensor, FieldColor,
								  FieldDelay, FieldDelaySensor, FieldLeft, FieldRight,
								  FieldFollowTime, FieldPid, FieldMode, FieldSpeed };
}

UInt8 StepEditorPage::Layout(MenuContext &ctx, const UInt8 **fields)
{
	if (ctx.model.stepIndex == 0) { *fields = LayoutStart; return sizeof(LayoutStart); }
	switch (step.Command()) {
	case StepGoTo: *fields = LayoutGoTo; return sizeof(LayoutGoTo);
	case StepEnd:  *fields = LayoutEnd;  return sizeof(LayoutEnd);
	default:       *fields = LayoutStep; return sizeof(LayoutStep);
	}
}

UInt8 StepEditorPage::FieldAt(MenuContext &ctx, UInt8 index)
{
	const UInt8 *fields;
	UInt8 count = Layout(ctx, &fields);
	return index < count ? fields[index] : (UInt8)FieldIndex;
}

UInt8 StepEditorPage::Count(MenuContext &ctx)
{
	const UInt8 *fields;
	return Layout(ctx, &fields);
}

UInt8 StepEditorPage::HasMask(MenuContext &ctx)
{
	return ctx.model.stepIndex > 0;
}

void StepEditorPage::Load(MenuContext &ctx)
{
	UiModel &m = ctx.model;
	if (m.stepIndex > Robot::StepCount) m.stepIndex = 0;
	dirty = 0;

	if (m.stepIndex == 0) return;

	if (m.storageStatus == StorageManagementService::MountNoDevice ||
		!ctx.storage.LoadStep(m.run.config.progSel, m.stepIndex, step)) {
		step = PlanStep::Default();
	}
	if (step.Command() >= StepCommandCount) step.SetCommand(StepRun);
}

void StepEditorPage::Save(MenuContext &ctx)
{
	if (!dirty) return;
	dirty = 0;

	UiModel &m = ctx.model;
	if (m.stepIndex == 0) {
		ctx.SaveHeader();
	} else if (m.storageStatus != StorageManagementService::MountNoDevice) {
		if (!ctx.storage.SaveStep(m.run.config.progSel, m.stepIndex, step)) ctx.Message("EEPROM error");
	}
}

void StepEditorPage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
	Load(ctx);
}

void StepEditorPage::OnResume(MenuContext &ctx)
{
	Load(ctx);
	ClampCursor(ctx);
}

void StepEditorPage::OnExit(MenuContext &ctx)
{
	Save(ctx);
}

void StepEditorPage::OnBack(MenuContext &ctx)
{
	Save(ctx);
	ctx.Pop();
}

UInt8 StepEditorPage::FirstRow()
{
	return loadedWithMask ? 2 : 1;
}

void StepEditorPage::Title(MenuContext &ctx, String &text)
{
	const UiModel &m = ctx.model;
	String name = Ui::ProgramName(m.run.config.progSel, m.header.inverted);

	loadedWithMask = HasMask(ctx);
	if (m.stepIndex == 0) {
		text.Format("%.4s START INDEX", name.c_str());
	} else {
		text.Format("%.4s i%u %.5s%s", name.c_str(), (unsigned)m.stepIndex,
				 Ui::CommandNames[step.Command() < StepCommandCount ? step.Command() : 0],
				 dirty ? "*" : "");
	}
}

void StepEditorPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	switch (FieldAt(ctx, index)) {
	case FieldIndex:       SetSpec(spec, "Index", FieldNumber, 0, Robot::StepCount); break;
	case FieldStartTime:   SetSpec(spec, "Start T", FieldNumber, 0, 255); break;
	case FieldStartSpeed:  SetSpec(spec, "Start V", FieldNumber, 0, 100); break;
	case FieldCommand:     SetSpec(spec, "Command", FieldChoice, 0, StepCommandCount - 1, Ui::CommandNames); break;
	case FieldSensor:      SetSpec(spec, "Sensor", FieldNumber, 0, Robot::MaskPresetCount - 1); break;
	case FieldColor:       SetSpec(spec, "Color", FieldChoice, 0, LineColorCount - 1, Ui::ColorNames); break;
	case FieldDelay:       SetSpec(spec, "D motion", FieldNumber, 0, 255); break;
	case FieldDelaySensor: SetSpec(spec, "D sensor", FieldChoice, 0, Robot::SensorCount, Ui::SensorNames); break;
	case FieldLeft:        SetSpec(spec, "Speed L", FieldNumber, -100, 100); break;
	case FieldRight:       SetSpec(spec, "Speed R", FieldNumber, -100, 100); break;
	case FieldFollowTime:  SetSpec(spec, "T follow", FieldNumber, 0, 255); break;
	case FieldPid:         SetSpec(spec, "PID", FieldNumber, 0, Robot::PidSetCount - 1); break;
	case FieldMode:        SetSpec(spec, "Line", FieldChoice, 0, LineModeCount - 1, Ui::LineModeNames); break;
	case FieldSpeed:       SetSpec(spec, "V follow", FieldNumber, 0, 100); break;
	case FieldGoProgram:   SetSpec(spec, "GoTo prog", FieldNumber, 0, Robot::ProgramCount - 1); break;
	default:               SetSpec(spec, "GoTo idx", FieldNumber, 0, Robot::StepCount); break;
	}
}

Int16 StepEditorPage::Get(MenuContext &ctx, UInt8 index)
{
	const ProgramHeader &h = ctx.model.header;

	switch (FieldAt(ctx, index)) {
	case FieldIndex:       return ctx.model.stepIndex;
	case FieldStartTime:   return h.startTime;
	case FieldStartSpeed:  return h.startSpeed;
	case FieldCommand:     return step.Command();
	case FieldSensor:      return step.SensorPreset();
	case FieldColor:       return step.Color();
	case FieldDelay:       return step.DelayTime();
	case FieldDelaySensor: return step.DelaySensor();
	case FieldLeft:        return step.SpeedLeft();
	case FieldRight:       return step.SpeedRight();
	case FieldFollowTime:  return step.FollowTime();
	case FieldPid:         return step.PidSet();
	case FieldMode:        return step.Mode();
	case FieldSpeed:       return step.FollowSpeed();
	case FieldGoProgram:   return step.GoToProgram();
	default:               return step.GoToIndex();
	}
}

void StepEditorPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	ProgramHeader &h = ctx.model.header;
	UInt8 v = (UInt8)value;

	switch (FieldAt(ctx, index)) {
	case FieldIndex:
		Save(ctx);
		ctx.model.stepIndex = v;
		Load(ctx);
		return;
	case FieldStartTime:   h.startTime = v; break;
	case FieldStartSpeed:  h.startSpeed = v; break;
	case FieldCommand:
		step.SetCommand(v);
		ApplyStepPreset(step, ctx.model.run.config.prescD);
		break;
	case FieldSensor:      step.SetSensorPreset(v); break;
	case FieldColor:       step.SetColor(v); break;
	case FieldDelay:       step.SetDelayTime(v); break;
	case FieldDelaySensor: step.SetDelaySensor(v); break;
	case FieldLeft:        step.SetSpeedLeft((Int8)value); break;
	case FieldRight:       step.SetSpeedRight((Int8)value); break;
	case FieldFollowTime:  step.SetFollowTime(v); break;
	case FieldPid:         step.SetPidSet(v); break;
	case FieldMode:        step.SetMode(v); break;
	case FieldSpeed:       step.SetFollowSpeed(v); break;
	case FieldGoProgram:   step.SetGoToProgram(v); break;
	default:               step.SetGoToIndex(v); break;
	}
	dirty = 1;
}

void StepEditorPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	switch (FieldAt(ctx, index)) {
	case FieldIndex:
	case FieldGoIndex:
		text.Format("i%d", (int)value);
		break;
	case FieldSensor: {
		UInt16 mask = ctx.model.run.masks.mask[value < Robot::MaskPresetCount ? value : 0];
		text.Format("S%d %s", (int)value, MaskLogicShort[mask >> 14]);
		break;
	}
	case FieldPid:
		text.Format("PD%d", (int)value + 1);
		break;
	case FieldGoProgram:
		text.Format("P%d", (int)value + 1);
		break;
	default:
		FieldListPage::Format(ctx, index, value, text);
		break;
	}
}

void StepEditorPage::OnEnterKey(MenuContext &ctx, UInt8 index)
{
	if (FieldAt(ctx, index) == FieldSensor) {
		Save(ctx);
		ctx.model.maskPreset = step.SensorPreset();
		ctx.Push(PageMaskEditor);
		return;
	}
	if (dirty) {
		Save(ctx);
		ctx.Message("Saved", 400);
	}
}

void StepEditorPage::OnEnterLong(MenuContext &ctx, UInt8 index)
{
	(void)index;
	if (ctx.model.stepIndex == 0) return;
	Save(ctx);
	ctx.Push(PageIndexSide);
}

void StepEditorPage::RenderExtra(MenuContext &ctx, SSD1315 &lcd)
{
	if (!HasMask(ctx)) return;
	Ui::SensorBoxes(lcd, 9, 6, EffectiveMask(ctx.model, step.SensorPreset()));
}

void IndexSidePage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
	target = ctx.model.stepIndex ? ctx.model.stepIndex : 1;
}

void IndexSidePage::Title(MenuContext &ctx, String &text)
{
	text.Format("INDEX MENU i%u", (unsigned)ctx.model.stepIndex);
}

void IndexSidePage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	switch (index) {
	case 0:  SetSpec(spec, "Copy to", FieldNumber, 1, Robot::StepCount); break;
	case 1:  SetSpec(spec, "Insert before", FieldAction, 0, 0); break;
	default: SetSpec(spec, "Delete", FieldAction, 0, 0); break;
	}
}

Int16 IndexSidePage::Get(MenuContext &ctx, UInt8 index)
{
	(void)ctx;
	return index == 0 ? target : 0;
}

void IndexSidePage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	(void)ctx;
	if (index == 0) target = (UInt8)value;
}

void IndexSidePage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	(void)ctx;
	if (index == 0) text.Format("i%d", (int)value);
	else text.Clear();
}

void IndexSidePage::OnEnterKey(MenuContext &ctx, UInt8 index)
{
	UInt8 program = ctx.model.run.config.progSel;
	UInt8 idx = ctx.model.stepIndex;
	UInt8 ok;

	switch (index) {
	case 0:
		ok = ctx.storage.CopyStep(program, idx, target);
		ctx.Message(ok ? "Copied" : "EEPROM error");
		break;
	case 1:
		ok = ctx.storage.InsertStep(program, idx);
		ctx.Message(ok ? "Inserted" : "EEPROM error");
		break;
	default:
		ok = ctx.storage.DeleteStep(program, idx);
		ctx.Message(ok ? "Deleted" : "EEPROM error");
		break;
	}
	ctx.Pop();
}

UInt16 MaskEditorPage::ViewMask(MenuContext &ctx)
{
	return EffectiveMask(ctx.model, ctx.model.maskPreset);
}

void MaskEditorPage::StoreViewMask(MenuContext &ctx, UInt16 view)
{
	UiModel &m = ctx.model;
	if (m.maskPreset >= Robot::MaskPresetCount) return;
	m.run.masks.mask[m.maskPreset] = m.header.inverted ? MirrorSensorMask(view) : view;
}

void MaskEditorPage::OnEnter(MenuContext &ctx)
{
	(void)ctx;
	cursor = 0;
}

void MaskEditorPage::OnInput(MenuContext &ctx, InputEvent event)
{
	const UInt8 last = Robot::SensorCount;
	UInt16 view = ViewMask(ctx);

	switch (event) {
	case EventNext:
		cursor = (cursor < last) ? (UInt8)(cursor + 1) : 0;
		break;
	case EventPrev:
		cursor = (cursor > 0) ? (UInt8)(cursor - 1) : last;
		break;
	case EventInc:
	case EventDec:
		if (cursor < last) {
			UInt16 bit = (UInt16)(1U << (Robot::SensorCount - 1 - cursor));
			view = (event == EventInc) ? (UInt16)(view | bit) : (UInt16)(view & ~bit);
		} else {
			UInt8 logic = (UInt8)(view >> 14);
			if (event == EventInc && logic < MaskLogicCount - 1) logic++;
			if (event == EventDec && logic > 0) logic--;
			view = (UInt16)((view & Robot::SensorBitsMask) | ((UInt16)logic << 14));
		}
		StoreViewMask(ctx, view);
		break;
	case EventBack:
	case EventEnter:
		if (ctx.model.storageStatus != StorageManagementService::MountNoDevice &&
			!ctx.storage.SaveMaskTable(ctx.model.run.masks)) {
			ctx.Message("EEPROM error");
		}
		ctx.Pop();
		break;
	default:
		break;
	}
}

void MaskEditorPage::Render(MenuContext &ctx, SSD1315 &lcd)
{
	String text;
	UInt16 view = ViewMask(ctx);

	text.Format("EDIT SENSOR S%u", (unsigned)ctx.model.maskPreset);
	Ui::Title(lcd, text.c_str());

	Ui::SensorBoxes(lcd, 11, 12, view);
	if (cursor < Robot::SensorCount) {
		lcd.DrawChar((UInt8)(1 + cursor * 9 + 1), 3, '^');
	}

	Ui::Row(lcd, 4, "Logic", Ui::MaskLogicNames[view >> 14], cursor == Robot::SensorCount);

	lcd.DrawText(0, 5, "Live:");
	Ui::SensorBoxes(lcd, 49, 6, ctx.model.telemetry.sensByte);
	lcd.DrawText(0, 7, "Inc:set  Dec:clear");
}

void CheckpointPage::OnEnter(MenuContext &ctx)
{
	FieldListPage::OnEnter(ctx);
	checkpoint = ctx.model.header.checkpointSel;
}

void CheckpointPage::Title(MenuContext &ctx, String &text)
{
	String name = Ui::ProgramName(ctx.model.run.config.progSel, ctx.model.header.inverted);
	text.Format("CHECKPOINT %.4s", name.c_str());
}

void CheckpointPage::Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec)
{
	(void)ctx;
	if (index == 0) SetSpec(spec, "CheckPoint", FieldNumber, 0, Robot::CheckpointCount - 1);
	else SetSpec(spec, "Start index", FieldNumber, 0, Robot::StepCount);
}

Int16 CheckpointPage::Get(MenuContext &ctx, UInt8 index)
{
	return index == 0 ? checkpoint : ctx.model.header.checkpoint[checkpoint];
}

void CheckpointPage::Set(MenuContext &ctx, UInt8 index, Int16 value)
{
	if (index == 0) checkpoint = (UInt8)value;
	else ctx.model.header.checkpoint[checkpoint] = (UInt8)value;
}

void CheckpointPage::Format(MenuContext &ctx, UInt8 index, Int16 value, String &text)
{
	(void)ctx;
	text.Format(index == 0 ? "CP%d" : "i%d", (int)value);
}

void CheckpointPage::OnBack(MenuContext &ctx)
{
	ctx.SaveHeader();
	ctx.Pop();
}
