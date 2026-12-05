/*
 * MenuPages.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_MENU_MENUPAGES_H_
#define INC_SERVICES_MENU_MENUPAGES_H_

#include <Menu/MenuCore.h>

#define FIRMDEV_FIRMWARE_VERSION "2.0 STM32"

class HomePage : public MenuPage {
public:
	static constexpr UInt32 StartGraceMs = 200;

	HomePage() : runView(0), lowBattery(0), seenRun(0), startMs(0) {}
	void OnEnter(MenuContext &ctx) override;
	void OnInput(MenuContext &ctx, InputEvent event) override;
	UInt8 OnPressEdge(MenuContext &ctx) override;
	void Render(MenuContext &ctx, SSD1315 &lcd) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 50; }

private:
	UInt8 runView;
	UInt8 lowBattery;
	UInt8 seenRun;
	UInt32 startMs;

	void RenderIdle(MenuContext &ctx, SSD1315 &lcd);
	void RenderRun(MenuContext &ctx, SSD1315 &lcd);
};

class ResetPage : public MenuPage {
public:
	ResetPage() : scope(1), state(0) {}
	void OnEnter(MenuContext &ctx) override;
	void OnTick(MenuContext &ctx) override;
	void OnInput(MenuContext &ctx, InputEvent event) override;
	void Render(MenuContext &ctx, SSD1315 &lcd) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return state == StateErasing ? 50 : 0; }

private:
	enum : UInt8 { StateSelect = 0, StateConfirm, StateErasing, StateErasingShown };
	UInt8 scope;
	UInt8 state;
};

class AboutPage : public MenuPage {
public:
	void OnInput(MenuContext &ctx, InputEvent event) override;
	void Render(MenuContext &ctx, SSD1315 &lcd) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 500; }
};

class MainMenuPage : public FieldListPage {
public:
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 500; }

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 10; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnEnterKey(MenuContext &ctx, UInt8 index) override;
	void OnEnterLong(MenuContext &ctx, UInt8 index) override;
	UInt8 WrapCursor() override { return 0; }
};

class ProgramSidePage : public FieldListPage {
public:
	ProgramSidePage() : target(0) {}
	void OnEnter(MenuContext &ctx) override;

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 3; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnEnterKey(MenuContext &ctx, UInt8 index) override;

private:
	UInt8 target;
};

class StepEditorPage : public FieldListPage {
public:
	StepEditorPage() : dirty(0), loadedWithMask(0) { step = PlanStep::Default(); }
	void OnEnter(MenuContext &ctx) override;
	void OnResume(MenuContext &ctx) override;
	void OnExit(MenuContext &ctx) override;

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override;
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnEnterKey(MenuContext &ctx, UInt8 index) override;
	void OnEnterLong(MenuContext &ctx, UInt8 index) override;
	void OnBack(MenuContext &ctx) override;
	UInt8 FirstRow() override;
	void RenderExtra(MenuContext &ctx, SSD1315 &lcd) override;

private:
	PlanStep step;
	UInt8 dirty;
	UInt8 loadedWithMask;

	UInt8 Layout(MenuContext &ctx, const UInt8 **fields);
	UInt8 FieldAt(MenuContext &ctx, UInt8 index);
	UInt8 HasMask(MenuContext &ctx);
	void Load(MenuContext &ctx);
	void Save(MenuContext &ctx);
};

class IndexSidePage : public FieldListPage {
public:
	IndexSidePage() : target(1) {}
	void OnEnter(MenuContext &ctx) override;

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 3; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnEnterKey(MenuContext &ctx, UInt8 index) override;

private:
	UInt8 target;
};

class MaskEditorPage : public MenuPage {
public:
	MaskEditorPage() : cursor(0) {}
	void OnEnter(MenuContext &ctx) override;
	void OnInput(MenuContext &ctx, InputEvent event) override;
	void Render(MenuContext &ctx, SSD1315 &lcd) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 100; }

private:
	UInt8 cursor;

	UInt16 ViewMask(MenuContext &ctx);
	void StoreViewMask(MenuContext &ctx, UInt16 view);
};

class CheckpointPage : public FieldListPage {
public:
	CheckpointPage() : checkpoint(0) {}
	void OnEnter(MenuContext &ctx) override;

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 2; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnBack(MenuContext &ctx) override;

private:
	UInt8 checkpoint;
};

class PidPage : public FieldListPage {
public:
	PidPage() : changed(0) {}
	void OnEnter(MenuContext &ctx) override;

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override;
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void OnBack(MenuContext &ctx) override;

private:
	UInt8 changed;
	PidGains &Gains(MenuContext &ctx);
};

class SensorPage : public FieldListPage {
public:
	void OnEnter(MenuContext &ctx) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 100; }

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 3; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnEnterKey(MenuContext &ctx, UInt8 index) override;
	void OnBack(MenuContext &ctx) override;
	void RenderExtra(MenuContext &ctx, SSD1315 &lcd) override;
};

class CalibrationPage : public MenuPage {
public:
	CalibrationPage() : mode(1) {}
	void OnEnter(MenuContext &ctx) override;
	void OnExit(MenuContext &ctx) override;
	void OnInput(MenuContext &ctx, InputEvent event) override;
	void Render(MenuContext &ctx, SSD1315 &lcd) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 50; }

private:
	UInt8 mode;
	void Finish(MenuContext &ctx);
};

class MotorOffsetPage : public FieldListPage {
protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 2; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnBack(MenuContext &ctx) override;
};

class SelfTestPage : public FieldListPage {
public:
	SelfTestPage() : motorMode(MotorTestStop), testing(0) {}
	void OnEnter(MenuContext &ctx) override;
	void OnExit(MenuContext &ctx) override;
	void OnInput(MenuContext &ctx, InputEvent event) override;
	UInt8 OnPressEdge(MenuContext &ctx) override;
	UInt16 RefreshMs(MenuContext &ctx) override { (void)ctx; return 100; }

protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 2; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnEnterKey(MenuContext &ctx, UInt8 index) override;
	void RenderExtra(MenuContext &ctx, SSD1315 &lcd) override;

private:
	UInt8 motorMode;
	UInt8 testing;
	void StopAll(MenuContext &ctx);
};

class PrescalerPage : public FieldListPage {
protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 2; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnBack(MenuContext &ctx) override;
};

class SettingsPage : public FieldListPage {
protected:
	void Title(MenuContext &ctx, String &text) override;
	UInt8 Count(MenuContext &ctx) override { (void)ctx; return 4; }
	void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) override;
	Int16 Get(MenuContext &ctx, UInt8 index) override;
	void Set(MenuContext &ctx, UInt8 index, Int16 value) override;
	void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text) override;
	void OnBack(MenuContext &ctx) override;
};

#endif
