/*
 * RobotModel.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_ROBOTMODEL_H_
#define INC_SERVICES_ROBOTMODEL_H_

#include <Helper/Typedef.h>

namespace Robot {
static constexpr UInt8  SensorCount      = 14;
static constexpr UInt16 SensorBitsMask   = 0x3FFF;
static constexpr UInt16 SensorMaxValue   = 1023;
static constexpr UInt8  ProgramCount     = 10;
static constexpr UInt8  StepCount        = 100;
static constexpr UInt8  CheckpointCount  = 21;
static constexpr UInt8  PidSetCount      = 10;
static constexpr UInt8  MaskPresetCount  = 31;
static constexpr UInt16 VbatMinimumMv    = 11800;
static constexpr UInt16 VbatNominalMv    = 12600;
static constexpr UInt16 VbatPresentMv    = 6000;
static constexpr Int8   LineLostLeft     = -31;
static constexpr Int8   LineLostRight    = 31;
}

enum StepCommand : UInt8 {
	StepRun = 0,
	StepLeft,
	StepRight,
	StepForward,
	StepReverse,
	StepStop,
	StepGoTo,
	StepEnd,
	StepCommandCount
};

enum LineColor : UInt8 {
	ColorAuto = 0,
	ColorBlack,
	ColorWhite,
	LineColorCount
};

enum LineMode : UInt8 {
	LineNormal = 0,
	LineCenter,
	LineSplit,
	LineLeft,
	LineRight,
	LineModeCount
};

enum PidMode : UInt8 {
	PidReduction = 0,
	PidDifferential,
	PidModeCount
};

enum MaskLogic : UInt8 {
	MaskAllOn = 0,
	MaskAnyOn,
	MaskAllOff,
	MaskAnyOff,
	MaskLogicCount
};

struct PidGains {
	UInt8 kp;
	UInt8 ki;
	UInt8 kd;
	UInt8 mode;
};

struct PidTable {
	PidGains scan;
	PidGains set[Robot::PidSetCount];
};

struct SensorMaskTable {
	UInt16 mask[Robot::MaskPresetCount];
};

struct SystemConfig {
	UInt8  progSel;
	UInt8  scanSpeed;
	UInt8  prescT;
	UInt8  prescD;
	UInt8  motorOffsetL;
	UInt8  motorOffsetR;
	UInt8  vbatComp;
	UInt8  runDelay;
	UInt8  timeout;
	UInt8  brakeTime;
	UInt8  useAtc;
	UInt8  programsFormatted;
	UInt16 atcDeltaMin;
	UInt16 atcThresDiv;
	UInt16 calLo;
	UInt16 calHi;
	UInt16 sensorOffset[Robot::SensorCount];
};

struct PlanStep {
	UInt8 raw[8];

	UInt8 Command() const          { return raw[0] & 0x0F; }
	void  SetCommand(UInt8 v)      { raw[0] = (UInt8)((raw[0] & 0xF0) | (v & 0x0F)); }
	UInt8 DelaySensor() const      { return (UInt8)(raw[0] >> 4); }
	void  SetDelaySensor(UInt8 v)  { raw[0] = (UInt8)((raw[0] & 0x0F) | ((v & 0x0F) << 4)); }
	UInt8 SensorPreset() const     { return raw[1] & 0x1F; }
	void  SetSensorPreset(UInt8 v) { raw[1] = (UInt8)((raw[1] & 0xE0) | (v & 0x1F)); }
	UInt8 Color() const            { return (UInt8)((raw[1] >> 5) & 0x03); }
	void  SetColor(UInt8 v)        { raw[1] = (UInt8)((raw[1] & 0x9F) | ((v & 0x03) << 5)); }
	UInt8 DelayTime() const        { return raw[2]; }
	void  SetDelayTime(UInt8 v)    { raw[2] = v; }
	Int8  SpeedRight() const       { return (Int8)raw[3]; }
	void  SetSpeedRight(Int8 v)    { raw[3] = (UInt8)v; }
	Int8  SpeedLeft() const        { return (Int8)raw[4]; }
	void  SetSpeedLeft(Int8 v)     { raw[4] = (UInt8)v; }
	UInt8 FollowTime() const       { return raw[5]; }
	void  SetFollowTime(UInt8 v)   { raw[5] = v; }
	UInt8 FollowSpeed() const      { return raw[6]; }
	void  SetFollowSpeed(UInt8 v)  { raw[6] = v; }
	UInt8 PidSet() const           { return raw[7] & 0x0F; }
	void  SetPidSet(UInt8 v)       { raw[7] = (UInt8)((raw[7] & 0xF0) | (v & 0x0F)); }
	UInt8 Mode() const             { return (UInt8)(raw[7] >> 4); }
	void  SetMode(UInt8 v)         { raw[7] = (UInt8)((raw[7] & 0x0F) | ((v & 0x0F) << 4)); }

	UInt8 GoToProgram() const      { return raw[2]; }
	void  SetGoToProgram(UInt8 v)  { raw[2] = v; }
	UInt8 GoToIndex() const        { return raw[3]; }
	void  SetGoToIndex(UInt8 v)    { raw[3] = v; }

	static PlanStep Default()
	{
		PlanStep step = { { 0, 0, 0, 0, 0, 0, 55, 2 } };
		return step;
	}
};

struct ProgramHeader {
	UInt8 startTime;
	UInt8 startSpeed;
	UInt8 inverted;
	UInt8 stopIndex;
	UInt8 checkpointSel;
	UInt8 checkpoint[Robot::CheckpointCount];
	UInt8 reserved[6];
};

struct ProgramImage {
	ProgramHeader header;
	PlanStep step[Robot::StepCount];

	const PlanStep &Step(UInt8 index) const { return step[index - 1]; }
	PlanStep &Step(UInt8 index)             { return step[index - 1]; }
};

static_assert(sizeof(PlanStep) == 8, "PlanStep must stay 8 bytes");
static_assert(sizeof(ProgramHeader) == 32, "ProgramHeader must stay 32 bytes");
static_assert(sizeof(ProgramImage) == 832, "ProgramImage layout changed");
static_assert(sizeof(SystemConfig) == 48, "SystemConfig layout changed");
static_assert(sizeof(PidTable) == 44, "PidTable layout changed");
static_assert(sizeof(SensorMaskTable) == 62, "SensorMaskTable layout changed");

inline UInt8 SensorBit(UInt16 sensByte, UInt8 position)
{
	return (UInt8)((sensByte >> (Robot::SensorCount - 1 - position)) & 0x01);
}

inline UInt16 MirrorSensorMask(UInt16 mask)
{
	UInt16 mirrored = (UInt16)(mask & ~Robot::SensorBitsMask);
	for (UInt8 i = 0; i < Robot::SensorCount; i++) {
		if (mask & (1U << (Robot::SensorCount - 1 - i))) {
			mirrored = (UInt16)(mirrored | (1U << i));
		}
	}
	return mirrored;
}

inline void MirrorStep(PlanStep &step)
{
	UInt8 cmd = step.Command();
	if (cmd > StepReverse) return;

	if (cmd == StepLeft)       step.SetCommand(StepRight);
	else if (cmd == StepRight) step.SetCommand(StepLeft);

	UInt8 sensor = step.DelaySensor();
	if (sensor >= 1 && sensor <= Robot::SensorCount) {
		step.SetDelaySensor((UInt8)(Robot::SensorCount + 1 - sensor));
	}

	UInt8 mode = step.Mode();
	if (mode == LineLeft)       step.SetMode(LineRight);
	else if (mode == LineRight) step.SetMode(LineLeft);

	UInt8 right = step.raw[3];
	step.raw[3] = step.raw[4];
	step.raw[4] = right;
}

class LineSource {
public:
	virtual Int8 Detect(UInt8 lineMode) = 0;
	virtual UInt16 GetSensByte() const = 0;
	virtual void ResetPosition() = 0;

protected:
	~LineSource() = default;
};

enum ControlMode : UInt8 {
	ModeIdle = 0,
	ModeRun,
	ModeTestPd,
	ModeMotorTest,
	ModeCalibrate
};

enum RunPhase : UInt8 {
	PhaseIdle = 0,
	PhasePreDelay,
	PhaseStart,
	PhaseScan,
	PhaseMotion,
	PhaseFollow,
	PhaseNext,
	PhaseTerminate,
	PhaseFinished
};

enum ControlCommandType : UInt8 {
	CommandNone = 0,
	CommandStartRun,
	CommandStartTestPd,
	CommandStop,
	CommandMotorTest,
	CommandCalibrate,
	CommandApplyConfig
};

enum MotorTestMode : UInt8 {
	MotorTestStop = 0,
	MotorTestReverse,
	MotorTestForward,
	MotorTestRight,
	MotorTestLeft,
	MotorTestCount
};

struct ControlTelemetry {
	UInt32 sequence;
	UInt8  mode;
	UInt8  phase;
	UInt8  program;
	UInt8  index;
	UInt8  inverted;
	UInt8  timeout;
	UInt8  sensorFault;
	UInt8  runResult;
	UInt16 runTime;
	Int8   linePos;
	UInt8  calibrationMode;
	UInt16 sensByte;
	UInt16 threshold;
	UInt16 resultLow;
	UInt16 resultHigh;
	UInt16 calLo;
	UInt16 calHi;
	UInt16 raw[Robot::SensorCount];
};

#endif
