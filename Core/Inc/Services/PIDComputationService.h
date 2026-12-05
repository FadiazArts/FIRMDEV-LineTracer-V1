/*
 * PIDComputationService.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_PIDCOMPUTATIONSERVICE_H_
#define INC_SERVICES_PIDCOMPUTATIONSERVICE_H_

#include <RobotModel.h>

class PIDComputationService {
public:
	static constexpr Int16 IntegralLimit   = 1000;
	static constexpr Int16 LostTurnSpeed   = 200;
	static constexpr Int16 VelocityLimit   = 6000;

	PIDComputationService();

	void Configure(const PidGains &gains, UInt32 derivativeIntervalMs);

	void Reset();

	Int16 Compute(Int8 position, UInt32 nowMs);

	Int16 GetOutput() const { return output; }
	const PidGains &GetGains() const { return gains; }

	static void Mix(Int16 base, Int16 correction, Int8 position, UInt8 mode,
					Int16 &left, Int16 &right);

private:
	PidGains gains;
	UInt32 derivativeIntervalMs;
	UInt32 lastSampleMs;
	Int8   lastError;
	Int16  integral;
	Int16  output;
};

#endif
