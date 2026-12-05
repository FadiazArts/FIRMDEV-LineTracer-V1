/*
 * ControlLoop.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_APP_CONTROLLOOP_H_
#define INC_APP_CONTROLLOOP_H_

#include <cmsis_os.h>
#include <MotorDriver.h>
#include <LineDetectorService.h>
#include <LineDecoder.h>
#include <PIDComputationService.h>
#include <PathPlanningService.h>
#include <ControlPort.h>

class ControlLoop : public ControlPort {
public:
	static constexpr UInt32 FrameTimeoutMs  = 10;
	static constexpr UInt8  QueueLength     = 8;
	static constexpr Int16  VelocityToPwm   = 5;
	static constexpr Int16  MotorTestPwm    = 500;
	static constexpr UInt8  LedActiveLevel  = 1;

	ControlLoop(LineDetectorService &sensors, MotorDriver &motor);

	void SetQueue(osMessageQId id) { queue = id; }

	void Run();

	UInt8 ApplyConfig(const SystemConfig &config) override;
	UInt8 StartRun(const RunSetup &setup) override;
	UInt8 StartTestPd(const RunSetup &setup) override;
	UInt8 Stop() override;
	UInt8 MotorTest(UInt8 motorTestMode) override;
	UInt8 Calibrate(UInt8 calibrationMode) override;
	void ReadTelemetry(ControlTelemetry &out) override;
	ProgramPool &Pool() override { return pool; }
	void PublishVbat(UInt16 millivolts) override { vbatMv = millivolts; }

private:
	LineDetectorService &sensors;
	MotorDriver &motor;
	osMessageQId queue;

	LineDecoder decoder;
	PIDComputationService pid;
	RunSequencer sequencer;
	ProgramPool pool;

	RunSetup pendingRun;
	SystemConfig pendingConfig;

	SystemConfig config;
	volatile UInt16 vbatMv;
	UInt16 runVbatMv;

	UInt8 mode;
	UInt8 motorTest;
	UInt8 calibration;
	UInt16 calLo;
	UInt16 calHi;
	UInt8 sensorFault;
	UInt8 runResult;

	UInt16 frame[Robot::SensorCount];
	ControlTelemetry telemetry;
	UInt32 sequence;

	UInt8 Post(UInt8 type, UInt8 arg);
	void ProcessCommands(UInt32 now);
	void Execute(UInt8 type, UInt8 arg, UInt32 now);
	void EnterIdle();
	void Step(UInt32 now);
	void DriveVelocity(Int16 left, Int16 right);
	void SetLed(UInt8 on);
	void Publish();
};

#endif
