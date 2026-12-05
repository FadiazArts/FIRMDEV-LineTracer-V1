/*
 * PathPlanningService.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_PATHPLANNINGSERVICE_H_
#define INC_SERVICES_PATHPLANNINGSERVICE_H_

#include <RobotModel.h>
#include <PIDComputationService.h>

struct MotorCommand {
	Int16 left;
	Int16 right;
};

struct RunSetup {
	SystemConfig config;
	PidTable pid;
	SensorMaskTable masks;
	UInt8 program;
	UInt8 startIndex;
	UInt8 testPd;
	PidGains testGains;
	UInt16 vbatMv;
};

class ProgramPool {
public:
	static constexpr UInt8 SlotCount = 3;
	static constexpr UInt8 NoProgram = 0xFF;

	ProgramPool();

	void Clear();

	ProgramImage *Allocate(UInt8 programId);
	const ProgramImage *Find(UInt8 programId) const;

	UInt8 GetCount() const { return count; }
	UInt8 GetProgramId(UInt8 slot) const { return slot < count ? ids[slot] : NoProgram; }

	static UInt8 CollectGoToTargets(const ProgramImage &image, UInt8 *targets, UInt8 maxTargets);

private:
	ProgramImage image[SlotCount];
	UInt8 ids[SlotCount];
	UInt8 count;
};

void ApplyStepPreset(PlanStep &step, UInt8 prescD);

class RunSequencer {
public:
	static constexpr UInt32 ScanDerivativeIntervalMs   = 0;
	static constexpr UInt32 FollowDerivativeIntervalMs = 8;
	static constexpr Int16  BrakeReverseSpeed          = 200;
	static constexpr Int16  BrakeSoftSpeed             = -100;

	RunSequencer(PIDComputationService &pid);

	void Start(const RunSetup &setup, const ProgramPool &pool, LineSource &line, UInt32 nowMs);
	void Abort();

	MotorCommand Update(UInt32 nowMs, LineSource &line);

	UInt8 IsActive() const   { return active; }
	UInt8 IsFinished() const { return finished; }
	UInt8 GetPhase() const;
	UInt8 GetProgram() const { return program; }
	UInt8 GetIndex() const   { return index; }
	UInt8 IsInverted() const { return header.inverted; }
	UInt8 IsTimeout() const  { return timedOut; }
	UInt8 IsPoolMiss() const { return poolMiss; }
	UInt8 GetLed() const     { return led; }
	UInt16 GetRunTime() const{ return runTime; }
	UInt8 GetColor() const   { return step.Color(); }

private:
	PIDComputationService &pid;
	const ProgramPool *pool;

	UInt16 prescT;
	UInt16 prescD;
	UInt32 runDelayMs;
	UInt32 timeoutMs;
	UInt16 brakeTimeMs;
	UInt8  scanSpeed;
	PidGains scanGains;
	PidTable pidTable;
	SensorMaskTable masks;

	UInt8 program;
	UInt8 index;
	ProgramHeader header;
	PlanStep step;
	PidGains followGains;
	UInt16 sensorMask;

	UInt8 active;
	UInt8 finished;
	UInt8 testPd;
	UInt8 delaying;
	UInt8 seq;
	UInt8 brake;
	UInt8 delayArmed;
	UInt8 timedOut;
	UInt8 poolMiss;
	UInt8 led;
	Int16 velLeft;
	Int16 velRight;

	UInt32 runStartMs;
	UInt32 refT;
	UInt32 refD;
	UInt32 refTimeout;
	UInt32 refBrake;
	UInt16 runTime;

	void LoadStep();
	UInt8 MaskTriggered(UInt16 sensByte) const;
	UInt8 TimeoutElapsed(UInt32 nowMs) const;
	void Finish();
};

#endif
