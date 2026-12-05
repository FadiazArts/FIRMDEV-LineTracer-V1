/*
 * MenuCore.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_MENU_MENUCORE_H_
#define INC_SERVICES_MENU_MENUCORE_H_

#include <DisplayDriver.h>
#include <Helper/String/StringLite.h>
#include <InputService.h>
#include <StorageManagementService.h>
#include <ControlPort.h>

enum PageId : UInt8 {
	PageHome = 0,
	PageMain,
	PageProgramSide,
	PageStepEditor,
	PageIndexSide,
	PageMaskEditor,
	PageCheckpoint,
	PagePid,
	PageSensor,
	PageCalibration,
	PageMotorOffset,
	PageSelfTest,
	PagePrescaler,
	PageAbout,
	PageSettings,
	PageReset,
	PageCount
};

struct UiModel {
	RunSetup run;
	ProgramHeader header;
	UInt8 pidSel;
	UInt8 stepIndex;
	UInt8 maskPreset;
	UInt8 storageStatus;
	UInt8 resetScope;
	UInt16 vbatMv;
	ControlTelemetry telemetry;
};

enum StartResult : UInt8 {
	StartOk = 0,
	StartLowBattery,
	StartNoStorage,
	StartPoolFull,
	StartLoadError,
	StartBusy
};

class MenuContext {
public:
	static constexpr UInt16 MessageDefaultMs = 800;

	MenuContext(StorageManagementService &storage, ControlPort &control, InputService &input);

	UiModel model;
	StorageManagementService &storage;
	ControlPort &control;
	InputService &input;

	void Push(UInt8 page)    { navAction = NavPush; navPage = page; }
	void Pop()               { navAction = NavPop; }
	void Replace(UInt8 page) { navAction = NavReplace; navPage = page; }

	void Message(const char *text, UInt16 durationMs = MessageDefaultMs);
	void Invalidate() { dirty = 1; }
	UInt32 Now() const { return now; }

	void SaveConfig(UInt8 apply);
	void SelectProgram(UInt8 program);
	void LoadHeader();
	void SaveHeader();
	void ReloadAll();

	UInt8 StartRun();
	UInt8 StartTestPd();
	UInt8 IsControlIdle() const { return model.telemetry.mode == ModeIdle; }

	enum NavAction : UInt8 { NavNone = 0, NavPush, NavPop, NavReplace };
	UInt8 navAction;
	UInt8 navPage;
	UInt8 dirty;
	UInt32 now;
	String message;
	UInt32 messageUntil;
};

class MenuPage {
public:
	virtual void OnEnter(MenuContext &ctx)  { (void)ctx; }
	virtual void OnResume(MenuContext &ctx) { (void)ctx; }
	virtual void OnExit(MenuContext &ctx)   { (void)ctx; }
	virtual void OnInput(MenuContext &ctx, InputEvent event) = 0;
	virtual void Render(MenuContext &ctx, SSD1315 &lcd) = 0;

	virtual void OnTick(MenuContext &ctx) { (void)ctx; }

	virtual UInt8 OnPressEdge(MenuContext &ctx) { (void)ctx; return 0; }

	virtual UInt16 RefreshMs(MenuContext &ctx) { (void)ctx; return 0; }

protected:
	~MenuPage() = default;
};

enum FieldKind : UInt8 {
	FieldNumber = 0,
	FieldChoice,
	FieldAction
};

struct FieldSpec {
	const char *label;
	UInt8 kind;
	Int16 min;
	Int16 max;
	const char *const *names;
};

class FieldListPage : public MenuPage {
public:
	void OnEnter(MenuContext &ctx) override;
	void OnInput(MenuContext &ctx, InputEvent event) override;
	void Render(MenuContext &ctx, SSD1315 &lcd) override;

protected:
	UInt8 cursor;
	UInt8 top;

	FieldListPage() : cursor(0), top(0) {}
	~FieldListPage() = default;

	virtual void Title(MenuContext &ctx, String &text) = 0;
	virtual UInt8 Count(MenuContext &ctx) = 0;
	virtual void Spec(MenuContext &ctx, UInt8 index, FieldSpec &spec) = 0;
	virtual Int16 Get(MenuContext &ctx, UInt8 index) { (void)ctx; (void)index; return 0; }
	virtual void Set(MenuContext &ctx, UInt8 index, Int16 value) { (void)ctx; (void)index; (void)value; }
	virtual void Format(MenuContext &ctx, UInt8 index, Int16 value, String &text);
	virtual void OnEnterKey(MenuContext &ctx, UInt8 index) { (void)ctx; (void)index; }
	virtual void OnEnterLong(MenuContext &ctx, UInt8 index) { (void)ctx; (void)index; }
	virtual void OnBack(MenuContext &ctx) { ctx.Pop(); }

	virtual UInt8 FirstRow() { return 1; }
	virtual UInt8 WrapCursor() { return 1; }
	virtual void RenderExtra(MenuContext &ctx, SSD1315 &lcd) { (void)ctx; (void)lcd; }

	void ClampCursor(MenuContext &ctx);
};

namespace Ui {
	extern const char *const CommandNames[StepCommandCount];
	extern const char *const ColorNames[LineColorCount];
	extern const char *const LineModeNames[LineModeCount];
	extern const char *const PidModeNames[PidModeCount];
	extern const char *const MaskLogicNames[MaskLogicCount];
	extern const char *const OffOn[2];
	extern const char *const SensorNames[Robot::SensorCount + 1];
	extern const char *const MotorTestNames[MotorTestCount];

	void Title(SSD1315 &lcd, const char *text, const char *right = NULL);
	void Row(SSD1315 &lcd, UInt8 row, const char *label, const char *value, UInt8 selected);
	void Center(SSD1315 &lcd, UInt8 row, const char *text);

	void SensorBoxes(SSD1315 &lcd, UInt8 y, UInt8 h, UInt16 bits);

	void SensorBars(SSD1315 &lcd, UInt8 y, UInt8 h, const ControlTelemetry &telemetry);

	void BigText(SSD1315 &lcd, UInt8 x, UInt8 y, const char *text);

	String Volts(UInt16 millivolts);
	String ProgramName(UInt8 program, UInt8 inverted);
	String RunTime(UInt16 tenths);
}

#endif
