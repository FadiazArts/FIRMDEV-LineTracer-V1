/*
 * PathPlanningService.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <PathPlanningService.h>
#include <string.h>

ProgramPool::ProgramPool() :
		count(0)
{
	for (UInt8 i = 0; i < SlotCount; i++) ids[i] = NoProgram;
}

void ProgramPool::Clear()
{
	count = 0;
	for (UInt8 i = 0; i < SlotCount; i++) ids[i] = NoProgram;
}

ProgramImage *ProgramPool::Allocate(UInt8 programId)
{
	for (UInt8 i = 0; i < count; i++) {
		if (ids[i] == programId) return &image[i];
	}
	if (count >= SlotCount) return NULL;

	ids[count] = programId;
	return &image[count++];
}

const ProgramImage *ProgramPool::Find(UInt8 programId) const
{
	for (UInt8 i = 0; i < count; i++) {
		if (ids[i] == programId) return &image[i];
	}
	return NULL;
}

UInt8 ProgramPool::CollectGoToTargets(const ProgramImage &img, UInt8 *targets, UInt8 maxTargets)
{
	UInt8 found = 0;
	UInt8 last = img.header.stopIndex;
	if (last > Robot::StepCount) last = Robot::StepCount;

	for (UInt8 idx = 1; idx <= last; idx++) {
		const PlanStep &s = img.Step(idx);
		if (s.Command() != StepGoTo) continue;

		UInt8 target = s.GoToProgram();
		UInt8 known = 0;
		for (UInt8 k = 0; k < found; k++) {
			if (targets[k] == target) known = 1;
		}
		if (known) continue;
		if (found >= maxTargets) return found;
		targets[found++] = target;
	}
	return found;
}

void ApplyStepPreset(PlanStep &s, UInt8 prescD)
{
	UInt8 d = prescD ? prescD : 1;

	switch (s.Command()) {
	case StepRun:
		s.SetDelaySensor(0);
		s.SetDelayTime(0);
		s.SetSpeedRight(0);
		s.SetSpeedLeft(0);
		break;
	case StepLeft:
		s.SetDelaySensor(5);
		s.SetDelayTime((UInt8)(50 / d));
		s.SetSpeedRight(60);
		s.SetSpeedLeft(-55);
		break;
	case StepRight:
		s.SetDelaySensor(10);
		s.SetDelayTime((UInt8)(50 / d));
		s.SetSpeedRight(-55);
		s.SetSpeedLeft(60);
		s.SetFollowSpeed(55);
		break;
	case StepForward:
		s.SetDelaySensor(0);
		s.SetDelayTime((UInt8)Clamp(160 / d, 0, 255));
		s.SetSpeedRight(60);
		s.SetSpeedLeft(60);
		break;
	case StepReverse:
		s.SetDelayTime((UInt8)Clamp(160 / d, 0, 255));
		s.SetSpeedRight(-60);
		s.SetSpeedLeft(-60);
		break;
	case StepStop:
		s.SetDelayTime((UInt8)Clamp(400 / d, 0, 255));
		s.SetSpeedRight(0);
		s.SetSpeedLeft(0);
		s.SetFollowTime(0);
		s.SetFollowSpeed(0);
		s.raw[7] = 4;
		break;
	case StepGoTo:
		s.SetGoToProgram(0);
		s.SetGoToIndex(0);
		break;
	default:
		break;
	}
}

RunSequencer::RunSequencer(PIDComputationService &pid) :
		pid(pid),
		pool(NULL),
		prescT(1),
		prescD(1),
		runDelayMs(0),
		timeoutMs(0),
		brakeTimeMs(0),
		scanSpeed(0),
		program(0),
		index(0),
		sensorMask(0),
		active(0),
		finished(0),
		testPd(0),
		delaying(0),
		seq(PhaseStart),
		brake(0),
		delayArmed(0),
		timedOut(0),
		poolMiss(0),
		led(0),
		velLeft(0),
		velRight(0),
		runStartMs(0),
		refT(0),
		refD(0),
		refTimeout(0),
		refBrake(0),
		runTime(0)
{
	memset(&scanGains, 0, sizeof(scanGains));
	memset(&followGains, 0, sizeof(followGains));
	memset(&pidTable, 0, sizeof(pidTable));
	memset(&masks, 0, sizeof(masks));
	memset(&header, 0, sizeof(header));
	step = PlanStep::Default();
}

void RunSequencer::Start(const RunSetup &setup, const ProgramPool &programPool,
						 LineSource &line, UInt32 nowMs)
{
	pool        = &programPool;
	prescT      = setup.config.prescT ? setup.config.prescT : 1;
	prescD      = setup.config.prescD ? setup.config.prescD : 1;
	runDelayMs  = (UInt32)setup.config.runDelay * 10U;
	timeoutMs   = (UInt32)setup.config.timeout * 100U;
	brakeTimeMs = setup.config.brakeTime;
	scanSpeed   = setup.config.scanSpeed;
	pidTable    = setup.pid;
	masks       = setup.masks;
	testPd      = setup.testPd ? 1 : 0;
	scanGains   = testPd ? setup.testGains : setup.pid.scan;

	program = setup.program;
	index   = setup.startIndex;

	active     = 1;
	finished   = 0;
	delaying   = 1;
	brake      = 0;
	delayArmed = 0;
	timedOut   = 0;
	poolMiss   = 0;
	led        = 1;
	velLeft    = 0;
	velRight   = 0;
	runTime    = 0;
	runStartMs = nowMs;
	refT = refD = refTimeout = refBrake = nowMs;

	memset(&header, 0, sizeof(header));
	step = PlanStep::Default();
	followGains = pidTable.set[step.PidSet()];
	sensorMask = 0;

	seq = (index == 0) ? PhaseStart : PhaseScan;
	if (!testPd) LoadStep();

	line.ResetPosition();
	pid.Reset();
}

void RunSequencer::Abort()
{
	active = 0;
	finished = 0;
	velLeft = 0;
	velRight = 0;
	led = 0;
}

UInt8 RunSequencer::GetPhase() const
{
	if (finished) return PhaseFinished;
	if (!active) return PhaseIdle;
	if (delaying) return PhasePreDelay;
	return seq;
}

void RunSequencer::LoadStep()
{
	const ProgramImage *image = pool ? pool->Find(program) : NULL;
	if (image == NULL) {
		poolMiss = 1;
		seq = PhaseTerminate;
		return;
	}

	header = image->header;
	step = (index >= 1 && index <= Robot::StepCount) ? image->Step(index) : PlanStep::Default();

	UInt8 set = step.PidSet();
	followGains = pidTable.set[set < Robot::PidSetCount ? set : 0];

	UInt8 preset = step.SensorPreset();
	sensorMask = masks.mask[preset < Robot::MaskPresetCount ? preset : 0];
	if (header.inverted) sensorMask = MirrorSensorMask(sensorMask);

	if (index > header.stopIndex) seq = PhaseTerminate;
}

UInt8 RunSequencer::MaskTriggered(UInt16 sensByte) const
{
	UInt16 bits = sensorMask & Robot::SensorBitsMask;
	UInt16 off = (UInt16)(~sensByte & Robot::SensorBitsMask);

	switch (sensorMask >> 14) {
	case MaskAllOn:  return (sensByte & bits) == bits;
	case MaskAnyOn:  return (sensByte & bits) != 0;
	case MaskAllOff: return (off & bits) == bits;
	default:         return (off & bits) != 0;
	}
}

UInt8 RunSequencer::TimeoutElapsed(UInt32 nowMs) const
{
	return timeoutMs != 0 && (UInt32)(nowMs - refTimeout) >= timeoutMs;
}

void RunSequencer::Finish()
{
	active = 0;
	finished = 1;
	brake = 0;
	velLeft = 0;
	velRight = 0;
	led = 0;
}

MotorCommand RunSequencer::Update(UInt32 now, LineSource &line)
{
	MotorCommand out = { 0, 0 };
	if (!active) return out;

	if (testPd) seq = PhaseScan;

	if (delaying) {
		if ((UInt32)(now - runStartMs) < runDelayMs) {
			led = 1;
			refT = refD = refTimeout = refBrake = now;
			brake = 0;
			timedOut = 0;
			pid.Reset();
			out.left = velLeft;
			out.right = velRight;
			return out;
		}
		delaying = 0;
	}

	runTime = (UInt16)((now - runStartMs) / 100U);

	if (seq == PhaseStart) {
		led = 0;
		if ((UInt32)(now - refT) / prescT >= header.startTime) {
			if (header.stopIndex == 0) {
				seq = PhaseTerminate;
			} else {
				index++;
				seq = PhaseScan;
				LoadStep();
			}
		} else {
			velLeft = (Int16)(header.startSpeed * 2);
			velRight = (Int16)(header.startSpeed * 2);
		}
		refD = now;
		refTimeout = now;
		brake = 1;
		refBrake = now;
	}
	else if (seq == PhaseScan) {
		led = 1;
		Int8 pos = line.Detect(LineNormal);
		if (!testPd && MaskTriggered(line.GetSensByte())) seq = PhaseMotion;

		pid.Configure(scanGains, ScanDerivativeIntervalMs);
		Int16 correction = pid.Compute(pos, now);
		if (seq != PhaseScan) refTimeout = now;

		PIDComputationService::Mix((Int16)(scanSpeed * 2), correction, pos, scanGains.mode,
								   velLeft, velRight);

		if (!testPd && TimeoutElapsed(now)) {
			seq = PhaseTerminate;
			timedOut = 1;
		}
		delayArmed = 0;
		refD = now;
		refBrake = now;
	}

	if (seq == PhaseMotion) {
		led = 0;
		switch (step.Command()) {
		case StepGoTo:
			program = step.GoToProgram();
			index = step.GoToIndex();
			seq = (index == 0) ? PhaseStart : PhaseScan;
			LoadStep();
			refTimeout = now;
			break;
		case StepEnd:
			seq = PhaseTerminate;
			break;
		default:
			line.Detect(step.Mode());
			if ((UInt32)(now - refD) / prescD >= step.DelayTime()) {
				UInt8 sensor = step.DelaySensor();
				if (sensor > 0 && sensor <= Robot::SensorCount) {
					if (SensorBit(line.GetSensByte(), (UInt8)(sensor - 1)) == 0) delayArmed = 1;
					else if (delayArmed) seq = PhaseFollow;
					if (TimeoutElapsed(now)) {
						seq = PhaseTerminate;
						timedOut = 1;
					}
				} else {
					seq = PhaseFollow;
				}
			}
			velLeft = (Int16)(step.SpeedLeft() * 2);
			velRight = (Int16)(step.SpeedRight() * 2);
			brake = 2;
			break;
		}
		refT = now;
		pid.Reset();
		refBrake = now;
	}

	if (seq == PhaseFollow) {
		led = 0;
		Int8 pos = line.Detect(step.Mode());
		pid.Configure(followGains, FollowDerivativeIntervalMs);
		Int16 correction = pid.Compute(pos, now);

		if ((UInt32)(now - refT) / prescT >= step.FollowTime()) {
			seq = PhaseNext;
			if (step.FollowTime() > 0) brake = 1;
		} else {
			PIDComputationService::Mix((Int16)(step.FollowSpeed() * 2), correction, pos,
									   followGains.mode, velLeft, velRight);
		}
		refD = now;
		refTimeout = now;
		refBrake = now;
	}

	if (seq == PhaseNext) {
		led = 0;
		if (index >= header.stopIndex) {
			seq = PhaseTerminate;
		} else {
			index++;
			seq = PhaseScan;
		}
		LoadStep();
		refD = refT = refTimeout = refBrake = now;
	}

	if (seq == PhaseTerminate) {
		led = 0;
		if (brake > 0 && (UInt32)(now - refBrake) < brakeTimeMs) {
			if (brake == 2) {
				velLeft = step.SpeedLeft() < 0 ? BrakeReverseSpeed : (Int16)-BrakeReverseSpeed;
				velRight = step.SpeedRight() < 0 ? BrakeReverseSpeed : (Int16)-BrakeReverseSpeed;
			} else {
				velLeft = BrakeSoftSpeed;
				velRight = BrakeSoftSpeed;
			}
		} else {
			Finish();
		}
	}

	out.left = velLeft;
	out.right = velRight;
	return out;
}
