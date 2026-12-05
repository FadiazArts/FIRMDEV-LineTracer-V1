/*
 * ControlPort.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_CONTROLPORT_H_
#define INC_SERVICES_CONTROLPORT_H_

#include <PathPlanningService.h>

class ControlPort {
public:
	virtual UInt8 ApplyConfig(const SystemConfig &config) = 0;

	virtual UInt8 StartRun(const RunSetup &setup) = 0;

	virtual UInt8 StartTestPd(const RunSetup &setup) = 0;

	virtual UInt8 Stop() = 0;

	virtual UInt8 MotorTest(UInt8 motorTestMode) = 0;

	virtual UInt8 Calibrate(UInt8 calibrationMode) = 0;

	virtual void ReadTelemetry(ControlTelemetry &out) = 0;

	virtual ProgramPool &Pool() = 0;

	virtual void PublishVbat(UInt16 millivolts) = 0;

protected:
	~ControlPort() = default;
};

#endif
