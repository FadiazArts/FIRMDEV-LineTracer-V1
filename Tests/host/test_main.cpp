/*
 * test_main.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <cstdio>
#include <cstring>

#include <LineDecoder.h>
#include <PIDComputationService.h>
#include <PathPlanningService.h>
#include <Helper/String/StringLite.h>

static int failures = 0;
static int checks = 0;

#define CHECK_EQ(actual, expected)                                                   \
	do {                                                                             \
		long a_ = (long)(actual), e_ = (long)(expected);                             \
		checks++;                                                                    \
		if (a_ != e_) {                                                              \
			failures++;                                                              \
			std::printf("  FAIL %s:%d  %s = %ld, expected %ld\n",                   \
						__FILE__, __LINE__, #actual, a_, e_);                        \
		}                                                                            \
	} while (0)

static SystemConfig DefaultConfig()
{
	SystemConfig c;
	std::memset(&c, 0, sizeof(c));
	c.scanSpeed = 40;
	c.prescT = 10;
	c.prescD = 10;
	c.motorOffsetL = 100;
	c.motorOffsetR = 100;
	c.runDelay = 5;
	c.timeout = 10;
	c.brakeTime = 30;
	c.useAtc = 1;
	c.atcDeltaMin = 400;
	c.atcThresDiv = 180;
	c.calLo = 1023;
	c.calHi = 0;
	return c;
}

static void Frame(UInt16 bits, UInt16 *values)
{
	for (UInt8 i = 0; i < Robot::SensorCount; i++) {
		values[i] = SensorBit(bits, i) ? 900 : 100;
	}
}

static UInt16 Digitize(LineDecoder &d, UInt16 bits, UInt8 color = ColorBlack)
{
	UInt16 v[Robot::SensorCount];
	Frame(bits, v);
	d.Load(v);
	d.Digitize(color);
	return d.GetSensByte();
}

class FakeLine : public LineSource {
public:
	Int8 pos = 0;
	UInt16 bits = 0;
	Int8 Detect(UInt8) override { return pos; }
	UInt16 GetSensByte() const override { return bits; }
	void ResetPosition() override { pos = 0; }
};

static void TestDecoder()
{
	std::printf("LineDecoder\n");
	LineDecoder d;
	SystemConfig c = DefaultConfig();
	d.Configure(c);

	CHECK_EQ(Digitize(d, 0x00C0), 0x00C0);
	CHECK_EQ(d.GetThreshold(), 544);
	CHECK_EQ(d.Detect(LineNormal), 0);

	Digitize(d, 0x0080);
	CHECK_EQ(d.Detect(LineNormal), -1);
	Digitize(d, 0x0040);
	CHECK_EQ(d.Detect(LineNormal), 1);
	Digitize(d, 0x0001);
	CHECK_EQ(d.Detect(LineNormal), 30);

	{
		UInt16 v[Robot::SensorCount];
		for (UInt8 i = 0; i < Robot::SensorCount; i++) v[i] = 100;
		d.Load(v);
		d.Digitize(ColorBlack);
		CHECK_EQ(d.GetThreshold(), 1023);
		CHECK_EQ(d.GetSensByte(), 0);
		CHECK_EQ(d.Detect(LineNormal), Robot::LineLostRight);
		CHECK_EQ(d.Detect(LineCenter), 7);
	}

	Digitize(d, 0x0400 | 0x0008);
	CHECK_EQ(d.Detect(LineLeft), -10);
	CHECK_EQ(d.Detect(LineRight), 10);
	CHECK_EQ(d.Detect(LineSplit), -7);

	Digitize(d, 0x2000);
	CHECK_EQ(d.Detect(LineLeft), -30);
	{
		UInt16 v[Robot::SensorCount];
		for (UInt8 i = 0; i < Robot::SensorCount; i++) v[i] = 100;
		d.Load(v);
		d.Digitize(ColorBlack);
		CHECK_EQ(d.Detect(LineLeft), Robot::LineLostLeft);
	}

	CHECK_EQ(Digitize(d, 0x00C0, ColorWhite), (~0x00C0) & 0x3FFF);
	CHECK_EQ(Digitize(d, 0x3FFF & ~0x00C0, ColorAuto), 0x00C0);
	CHECK_EQ(Digitize(d, 0x03C0, ColorAuto), 0x03C0);

	{
		UInt16 v[Robot::SensorCount];
		Frame(0x0180, v);
		d.Load(v);
		d.Digitize(ColorBlack);
		v[6] = 540;
		d.Load(v);
		d.Digitize(ColorBlack);
		CHECK_EQ(SensorBit(d.GetSensByte(), 6), 1);
		v[6] = 500;
		d.Load(v);
		d.Digitize(ColorBlack);
		CHECK_EQ(SensorBit(d.GetSensByte(), 6), 0);
	}

	{
		SystemConfig o = c;
		o.sensorOffset[0] = 50;
		d.Configure(o);
		UInt16 v[Robot::SensorCount];
		Frame(0, v);
		d.Load(v);
		CHECK_EQ(d.GetValue(0), 50);
		CHECK_EQ(d.GetResultLow(), 50);
	}

	CHECK_EQ(MirrorSensorMask(0x6000), 0x4001);
	PlanStep s = PlanStep::Default();
	s.SetCommand(StepLeft);
	s.SetDelaySensor(5);
	s.SetMode(LineLeft);
	s.SetSpeedLeft(-55);
	s.SetSpeedRight(60);
	MirrorStep(s);
	CHECK_EQ(s.Command(), StepRight);
	CHECK_EQ(s.DelaySensor(), 10);
	CHECK_EQ(s.Mode(), LineRight);
	CHECK_EQ(s.SpeedLeft(), 60);
	CHECK_EQ(s.SpeedRight(), -55);
}

static void TestPid()
{
	std::printf("PIDComputationService\n");
	Int16 l, r;

	PIDComputationService::Mix(100, -50, -3, PidReduction, l, r);
	CHECK_EQ(l, 50);  CHECK_EQ(r, 100);
	PIDComputationService::Mix(100, 50, 3, PidReduction, l, r);
	CHECK_EQ(l, 100); CHECK_EQ(r, 50);
	PIDComputationService::Mix(100, 0, Robot::LineLostLeft, PidReduction, l, r);
	CHECK_EQ(l, -200); CHECK_EQ(r, 100);
	PIDComputationService::Mix(100, 30, 2, PidDifferential, l, r);
	CHECK_EQ(l, 130); CHECK_EQ(r, 70);
	PIDComputationService::Mix(100, 30, Robot::LineLostRight, PidDifferential, l, r);
	CHECK_EQ(l, 200); CHECK_EQ(r, -200);

	PIDComputationService pid;
	PidGains g = { 10, 0, 20, PidReduction };
	pid.Configure(g, 8);
	pid.Reset();
	CHECK_EQ(pid.Compute(2, 100), 2 * 10 + 2 * 20);
	CHECK_EQ(pid.Compute(3, 102), 3 * 10 + 1 * 20);
	CHECK_EQ(pid.Compute(3, 104), 30 + 20);
	CHECK_EQ(pid.Compute(4, 110), 40 + 2 * 20);
	CHECK_EQ(pid.Compute(4, 112), 40);

	PidGains gi = { 0, 100, 0, PidReduction };
	pid.Configure(gi, 0);
	pid.Reset();
	pid.Compute(5, 0);
	CHECK_EQ(pid.Compute(5, 1), 10);
	CHECK_EQ(pid.Compute(Robot::LineLostLeft, 2), 0);
}

struct Fixture {
	RunSetup setup;
	ProgramPool pool;
	PIDComputationService pid;
	RunSequencer seq;
	FakeLine line;
	UInt32 now;

	Fixture() : seq(pid), now(0)
	{
		std::memset(&setup, 0, sizeof(setup));
		setup.config = DefaultConfig();
		for (UInt8 i = 0; i < Robot::PidSetCount; i++) {
			setup.pid.set[i].kp = 10;
			setup.pid.set[i].kd = 0;
		}
		setup.pid.scan.kp = 10;
		setup.masks.mask[0] = 0;
		setup.masks.mask[1] = 0x4000 | 0x2000;
		setup.masks.mask[2] = 0x00C0;
	}

	ProgramImage &Program(UInt8 id)
	{
		ProgramImage *img = pool.Allocate(id);
		std::memset(&img->header, 0, sizeof(img->header));
		img->header.startSpeed = 30;
		for (UInt8 i = 1; i <= Robot::StepCount; i++) img->Step(i) = PlanStep::Default();
		return *img;
	}

	MotorCommand Step(UInt32 dt = 2)
	{
		now += dt;
		return seq.Update(now, line);
	}

	UInt8 RunUntilPhaseChange(UInt32 limitMs = 5000)
	{
		UInt8 start = seq.GetPhase();
		UInt32 end = now + limitMs;
		while (now < end && seq.GetPhase() == start) Step();
		return seq.GetPhase();
	}
};

static void TestSequencerFullRun()
{
	std::printf("RunSequencer: start -> scan -> motion -> follow -> goto -> end\n");
	Fixture f;

	ProgramImage &p0 = f.Program(0);
	p0.header.startTime = 2;
	p0.header.stopIndex = 2;
	PlanStep &s1 = p0.Step(1);
	s1.SetCommand(StepLeft);
	s1.SetSensorPreset(1);
	s1.SetDelayTime(5);
	s1.SetSpeedLeft(-55);
	s1.SetSpeedRight(60);
	s1.SetFollowTime(10);
	s1.SetFollowSpeed(50);
	s1.SetPidSet(0);
	PlanStep &s2 = p0.Step(2);
	s2.SetCommand(StepGoTo);
	s2.SetSensorPreset(0);
	s2.SetGoToProgram(1);
	s2.SetGoToIndex(1);

	ProgramImage &p1 = f.Program(1);
	p1.header.stopIndex = 1;
	p1.Step(1).SetCommand(StepEnd);

	f.setup.program = 0;
	f.setup.startIndex = 0;
	f.line.pos = 0;
	f.line.bits = 0x00C0;
	f.seq.Start(f.setup, f.pool, f.line, f.now);

	CHECK_EQ(f.seq.GetPhase(), PhasePreDelay);
	MotorCommand m = f.Step();
	CHECK_EQ(m.left, 0);
	CHECK_EQ(f.RunUntilPhaseChange(), PhaseStart);
	CHECK_EQ(f.now >= 50, 1);
	m = f.Step();
	CHECK_EQ(m.left, 60);
	CHECK_EQ(f.RunUntilPhaseChange(), PhaseScan);
	CHECK_EQ(f.seq.GetIndex(), 1);

	m = f.Step();
	CHECK_EQ(m.left, 80);
	CHECK_EQ(m.right, 80);
	f.line.bits = 0x2000;
	m = f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseMotion);
	CHECK_EQ(m.left, -110);
	CHECK_EQ(m.right, 120);

	UInt32 motionStart = f.now;
	CHECK_EQ(f.RunUntilPhaseChange(), PhaseFollow);
	CHECK_EQ(f.now - motionStart >= 50, 1);
	f.line.pos = 0;
	m = f.Step();
	CHECK_EQ(m.left, 100);

	f.line.bits = 0;
	CHECK_EQ(f.RunUntilPhaseChange(), PhaseScan);
	CHECK_EQ(f.seq.GetIndex(), 2);
	f.Step();
	CHECK_EQ(f.seq.GetProgram(), 1);
	CHECK_EQ(f.seq.GetIndex(), 1);
	CHECK_EQ(f.seq.GetPhase(), PhaseScan);
	f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseTerminate);
	m = f.Step();
	CHECK_EQ(m.left, -100);
	CHECK_EQ(f.RunUntilPhaseChange(), PhaseFinished);
	CHECK_EQ(f.seq.IsActive(), 0);
	CHECK_EQ(f.seq.IsTimeout(), 0);
	CHECK_EQ(f.seq.IsPoolMiss(), 0);
	m = f.Step();
	CHECK_EQ(m.left, 0);
}

static void TestSequencerTimeoutAndStop()
{
	std::printf("RunSequencer: timeout, stop index, pool miss, checkpoint\n");
	{
		Fixture f;
		ProgramImage &p0 = f.Program(0);
		p0.header.stopIndex = 1;
		p0.Step(1).SetSensorPreset(2);
		f.setup.startIndex = 1;
		f.line.bits = 0x0001;
		f.seq.Start(f.setup, f.pool, f.line, f.now);
		CHECK_EQ(f.RunUntilPhaseChange(), PhaseScan);
		UInt32 scanStart = f.now;
		CHECK_EQ(f.RunUntilPhaseChange(), PhaseFinished);
		CHECK_EQ(f.now - scanStart >= 990, 1);
		CHECK_EQ(f.seq.IsTimeout(), 1);
	}
	{
		Fixture f;
		ProgramImage &p0 = f.Program(0);
		p0.header.stopIndex = 0;
		f.seq.Start(f.setup, f.pool, f.line, f.now);
		CHECK_EQ(f.RunUntilPhaseChange(), PhaseTerminate);
		CHECK_EQ(f.Step().left, -100);
	}
	{
		Fixture f;
		ProgramImage &p0 = f.Program(0);
		p0.header.stopIndex = 1;
		p0.Step(1).SetCommand(StepGoTo);
		p0.Step(1).SetGoToProgram(5);
		p0.Step(1).SetGoToIndex(1);
		f.setup.startIndex = 1;
		f.seq.Start(f.setup, f.pool, f.line, f.now);
		f.RunUntilPhaseChange();
		f.Step();
		CHECK_EQ(f.seq.IsPoolMiss(), 1);
	}
	{
		Fixture f;
		ProgramImage &p0 = f.Program(0);
		p0.header.stopIndex = 2;
		f.setup.startIndex = 3;
		f.seq.Start(f.setup, f.pool, f.line, f.now);
		f.RunUntilPhaseChange();
		CHECK_EQ(f.seq.GetPhase() >= PhaseTerminate, 1);
	}
}

static void TestSequencerDelaySensorAndInvert()
{
	std::printf("RunSequencer: delay sensor, reverse brake, inverted program\n");
	Fixture f;
	ProgramImage &p0 = f.Program(0);
	p0.header.stopIndex = 1;
	p0.header.inverted = 1;
	PlanStep &s = p0.Step(1);
	s.SetCommand(StepRight);
	s.SetSensorPreset(1);
	s.SetDelaySensor(14);
	s.SetDelayTime(0);
	s.SetSpeedLeft(60);
	s.SetSpeedRight(-55);
	s.SetFollowTime(0);
	f.setup.startIndex = 1;
	f.line.bits = 0x2000;
	f.seq.Start(f.setup, f.pool, f.line, f.now);
	f.RunUntilPhaseChange();
	CHECK_EQ(f.seq.GetPhase(), PhaseScan);
	f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseScan);
	f.line.bits = 0x0001;
	f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseMotion);
	f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseMotion);
	f.line.bits = 0;
	f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseMotion);
	f.line.bits = 0x0001;
	f.Step();
	CHECK_EQ(f.seq.GetPhase(), PhaseTerminate);
	MotorCommand m = f.Step();
	CHECK_EQ(m.left, -200);
	CHECK_EQ(m.right, 200);
}

static void TestPool()
{
	std::printf("ProgramPool\n");
	ProgramPool pool;
	CHECK_EQ(pool.Allocate(3) != NULL, 1);
	CHECK_EQ(pool.Allocate(3) == pool.Allocate(3), 1);
	CHECK_EQ(pool.Allocate(4) != NULL, 1);
	CHECK_EQ(pool.Allocate(5) != NULL, 1);
	CHECK_EQ(pool.Allocate(6) == NULL, 1);
	CHECK_EQ(pool.GetCount(), 3);

	ProgramImage *img = pool.Allocate(3);
	std::memset(img, 0, sizeof(*img));
	img->header.stopIndex = 3;
	img->Step(1).SetCommand(StepGoTo); img->Step(1).SetGoToProgram(7);
	img->Step(2).SetCommand(StepGoTo); img->Step(2).SetGoToProgram(7);
	img->Step(4).SetCommand(StepGoTo); img->Step(4).SetGoToProgram(8);
	UInt8 targets[4];
	CHECK_EQ(ProgramPool::CollectGoToTargets(*img, targets, 4), 1);
	CHECK_EQ(targets[0], 7);

	PlanStep s = PlanStep::Default();
	s.SetCommand(StepLeft);
	ApplyStepPreset(s, 10);
	CHECK_EQ(s.DelaySensor(), 5);
	CHECK_EQ(s.DelayTime(), 5);
	CHECK_EQ(s.SpeedLeft(), -55);
	CHECK_EQ(s.SpeedRight(), 60);
}

static void TestString()
{
	String s("i");
	UInt8 index = 42;
	s.Append(index);
	CHECK_EQ(std::strcmp(s.c_str(), "i42"), 0);

	Int16 negative = -7;
	s.Clear();
	s.Append(negative);
	CHECK_EQ(std::strcmp(s.c_str(), "-7"), 0);

	s = "123456789012345678901234567890";
	CHECK_EQ(s.Length(), String::MaxCapacity);
	CHECK_EQ(std::strlen(s.c_str()), String::MaxCapacity);
	s.Append('x');
	s += "yz";
	CHECK_EQ(s.Length(), String::MaxCapacity);

	CHECK_EQ(s.Format("%s%s", "abcdefghijklmnop", "qrstuvwxyz"), String::MaxCapacity);
	CHECK_EQ(std::strcmp(s.c_str(), "abcdefghijklmnopqrstu"), 0);

	String copy = s;
	s = "P";
	CHECK_EQ(std::strcmp(copy.c_str(), "abcdefghijklmnopqrstu"), 0);
	s = s.c_str();
	CHECK_EQ(std::strcmp(s.c_str(), "P"), 0);

	String part = copy.Substring(2, 3);
	CHECK_EQ(std::strcmp(part.c_str(), "cde"), 0);
}

int main()
{
	TestString();
	TestDecoder();
	TestPid();
	TestPool();
	TestSequencerFullRun();
	TestSequencerTimeoutAndStop();
	TestSequencerDelaySensorAndInvert();

	std::printf("\n%d checks, %d failures\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
