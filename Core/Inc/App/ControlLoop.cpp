/*
 * ControlLoop.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <ControlLoop.h>
#include <FreeRTOS.h>
#include <task.h>
#include <string.h>

ControlLoop::ControlLoop(LineDetectorService &sensors, MotorDriver &motor) :
		sensors(sensors),
		motor(motor),
		queue(NULL),
		sequencer(pid),
		vbatMv(0),
		runVbatMv(0),
		mode(ModeIdle),
		motorTest(MotorTestStop),
		calibration(0),
		calLo(Robot::SensorMaxValue),
		calHi(0),
		sensorFault(0),
		runResult(0),
		sequence(0)
{
	memset(&pendingRun, 0, sizeof(pendingRun));
	memset(&pendingConfig, 0, sizeof(pendingConfig));
	memset(&config, 0, sizeof(config));
	config.prescT = 1;
	config.prescD = 1;
	config.motorOffsetL = MotorDriver::DefaultOffset;
	config.motorOffsetR = MotorDriver::DefaultOffset;
	memset(frame, 0, sizeof(frame));
	memset(&telemetry, 0, sizeof(telemetry));
}

UInt8 ControlLoop::Post(UInt8 type, UInt8 arg)
{
	if (queue == NULL) return 0;
	return osMessagePut(queue, ((UInt32)type << 24) | arg, 0) == osOK;
}

UInt8 ControlLoop::ApplyConfig(const SystemConfig &newConfig)
{
	taskENTER_CRITICAL();
	pendingConfig = newConfig;
	taskEXIT_CRITICAL();
	return Post(CommandApplyConfig, 0);
}

UInt8 ControlLoop::StartRun(const RunSetup &setup)
{
	taskENTER_CRITICAL();
	pendingRun = setup;
	pendingRun.testPd = 0;
	taskEXIT_CRITICAL();
	return Post(CommandStartRun, 0);
}

UInt8 ControlLoop::StartTestPd(const RunSetup &setup)
{
	taskENTER_CRITICAL();
	pendingRun = setup;
	pendingRun.testPd = 1;
	taskEXIT_CRITICAL();
	return Post(CommandStartTestPd, 0);
}

UInt8 ControlLoop::Stop()
{
	return Post(CommandStop, 0);
}

UInt8 ControlLoop::MotorTest(UInt8 motorTestMode)
{
	return Post(CommandMotorTest, motorTestMode);
}

UInt8 ControlLoop::Calibrate(UInt8 calibrationMode)
{
	return Post(CommandCalibrate, calibrationMode);
}

void ControlLoop::ReadTelemetry(ControlTelemetry &out)
{
	taskENTER_CRITICAL();
	out = telemetry;
	taskEXIT_CRITICAL();
}

void ControlLoop::ProcessCommands(UInt32 now)
{
	if (queue == NULL) return;

	for (;;) {
		osEvent event = osMessageGet(queue, 0);
		if (event.status != osEventMessage) break;

		UInt32 word = event.value.v;
		Execute((UInt8)(word >> 24), (UInt8)(word & 0xFF), now);
	}
}

void ControlLoop::EnterIdle()
{
	sequencer.Abort();
	mode = ModeIdle;
	motorTest = MotorTestStop;
	calibration = 0;
	decoder.Configure(config);
	motor.Coast();
	SetLed(0);
}

void ControlLoop::Execute(UInt8 type, UInt8 arg, UInt32 now)
{
	switch (type) {
	case CommandApplyConfig:
		config = pendingConfig;
		motor.Config(MotorDriver::MaxResolution, config.motorOffsetL, config.motorOffsetR);
		if (mode == ModeIdle || mode == ModeMotorTest) decoder.Configure(config);
		break;

	case CommandStartRun:
	case CommandStartTestPd:
		if (mode != ModeIdle) break;
		config = pendingRun.config;
		decoder.Configure(config);
		runVbatMv = pendingRun.vbatMv;
		sequencer.Start(pendingRun, pool, decoder, now);
		mode = (type == CommandStartRun) ? ModeRun : ModeTestPd;
		runResult = 0;
		break;

	case CommandStop:
		EnterIdle();
		runResult = 0;
		break;

	case CommandMotorTest:
		if (mode != ModeIdle && mode != ModeMotorTest) break;
		motorTest = (arg < MotorTestCount) ? arg : (UInt8)MotorTestStop;
		mode = (motorTest == MotorTestStop) ? ModeIdle : ModeMotorTest;
		break;

	case CommandCalibrate:
		if (mode != ModeIdle && mode != ModeCalibrate) break;
		mode = ModeCalibrate;
		calibration = (arg == 2) ? 2 : 1;
		if (calibration == 1) {
			decoder.Configure(config);
			calLo = Robot::SensorMaxValue;
			calHi = 0;
		} else {
			decoder.ClearOffsets();
			calLo = 0;
			calHi = Robot::SensorMaxValue;
		}
		decoder.SetCalibration(calLo, calHi);
		break;

	default:
		break;
	}
}

void ControlLoop::SetLed(UInt8 on)
{
	const UInt8 active = LedActiveLevel;
	UInt8 high = on ? active : (UInt8)!active;
	HAL_GPIO_WritePin(LED_BUILTIN_GPIO_Port, LED_BUILTIN_Pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void ControlLoop::DriveVelocity(Int16 left, Int16 right)
{
	Int32 compensation = 0;
	if (config.vbatComp != 0 && runVbatMv >= Robot::VbatPresentMv) {
		Int32 diff = (Int32)Robot::VbatNominalMv - (Int32)runVbatMv;
		if (diff < 0) compensation = (-diff) * config.vbatComp / 10000;
		else          compensation = diff * config.vbatComp / 1000;
	}

	UInt8 offsetL = (UInt8)Clamp(config.motorOffsetL + compensation, 0, 255);
	UInt8 offsetR = (UInt8)Clamp(config.motorOffsetR + compensation, 0, 255);
	motor.Config(MotorDriver::MaxResolution, offsetL, offsetR);

	motor.Drive((Int16)Clamp((Int32)left * VelocityToPwm, -32767, 32767),
				(Int16)Clamp((Int32)right * VelocityToPwm, -32767, 32767));
}

void ControlLoop::Step(UInt32 now)
{
	sensors.CopyLatestFrame(frame);
	decoder.Load(frame);

	UInt8 color = (mode == ModeRun || mode == ModeTestPd) ? sequencer.GetColor() : (UInt8)ColorAuto;
	decoder.Digitize(color);

	switch (mode) {
	case ModeRun:
	case ModeTestPd: {
		MotorCommand command = sequencer.Update(now, decoder);
		if (!sequencer.IsActive()) {
			runResult = sequencer.IsFinished();
			UInt8 finished = runResult;
			EnterIdle();
			runResult = finished;
			break;
		}
		DriveVelocity(command.left, command.right);
		SetLed(sequencer.GetLed());
		break;
	}

	case ModeMotorTest:
		motor.Config(MotorDriver::MaxResolution, config.motorOffsetL, config.motorOffsetR);
		switch (motorTest) {
		case MotorTestReverse: motor.Drive(-MotorTestPwm, -MotorTestPwm); break;
		case MotorTestForward: motor.Drive(MotorTestPwm, MotorTestPwm);   break;
		case MotorTestRight:   motor.Drive(MotorTestPwm, -MotorTestPwm);  break;
		case MotorTestLeft:    motor.Drive(-MotorTestPwm, MotorTestPwm);  break;
		default:               motor.Coast();                             break;
		}
		break;

	case ModeCalibrate:
		if (calibration == 1) {
			UInt16 low = decoder.GetResultLow();
			UInt16 high = decoder.GetResultHigh();
			if (low < calLo && high != Robot::SensorMaxValue) calLo = low;
			if (high > calHi && high != Robot::SensorMaxValue) calHi = high;
			decoder.SetCalibration(calLo, calHi);
		}
		motor.Coast();
		break;

	default:
		motor.Coast();
		break;
	}
}

void ControlLoop::Publish()
{
	ControlTelemetry t;

	t.sequence        = ++sequence;
	t.mode            = mode;
	t.phase           = sequencer.GetPhase();
	t.program         = sequencer.GetProgram();
	t.index           = sequencer.GetIndex();
	t.inverted        = sequencer.IsInverted();
	t.timeout         = sequencer.IsTimeout();
	t.sensorFault     = sensorFault;
	t.runResult       = runResult;
	t.runTime         = sequencer.GetRunTime();
	t.linePos         = decoder.GetLinePos();
	t.calibrationMode = calibration;
	t.sensByte        = decoder.GetSensByte();
	t.threshold       = decoder.GetThreshold();
	t.resultLow       = decoder.GetResultLow();
	t.resultHigh      = decoder.GetResultHigh();
	t.calLo           = (mode == ModeCalibrate) ? calLo : decoder.GetCalLo();
	t.calHi           = (mode == ModeCalibrate) ? calHi : decoder.GetCalHi();
	for (UInt8 i = 0; i < Robot::SensorCount; i++) t.raw[i] = decoder.GetValue(i);

	taskENTER_CRITICAL();
	telemetry = t;
	taskEXIT_CRITICAL();
}

void ControlLoop::Run()
{
	EnterIdle();

	for (;;) {
		osEvent event = osSignalWait((int32_t)LineDetectorService::SignalFrameReady, FrameTimeoutMs);
		UInt32 now = osKernelSysTick();

		ProcessCommands(now);

		if (event.status != osEventSignal) {
			sensorFault = 1;
			if (mode != ModeIdle) EnterIdle();
			motor.Coast();
		} else {
			sensorFault = 0;
			Step(now);
		}

		Publish();
	}
}
