/*
 * PIDComputationService.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <PIDComputationService.h>

PIDComputationService::PIDComputationService() :
		derivativeIntervalMs(0),
		lastSampleMs(0),
		lastError(0),
		integral(0),
		output(0)
{
	gains.kp = 0;
	gains.ki = 0;
	gains.kd = 0;
	gains.mode = PidReduction;
}

void PIDComputationService::Configure(const PidGains &newGains, UInt32 intervalMs)
{
	gains = newGains;
	derivativeIntervalMs = intervalMs;
}

void PIDComputationService::Reset()
{
	lastError = 0;
	integral = 0;
	output = 0;
}

Int16 PIDComputationService::Compute(Int8 position, UInt32 nowMs)
{
	if (position == Robot::LineLostLeft || position == Robot::LineLostRight) {
		integral = 0;
	} else {
		integral = (Int16)Clamp((Int32)integral + position, -IntegralLimit, IntegralLimit);
	}

	Int32 p = (Int32)position * gains.kp;
	Int32 i = ((Int32)integral * gains.ki) / 100;
	Int32 d = ((Int32)position - lastError) * gains.kd;

	if ((UInt32)(nowMs - lastSampleMs) >= derivativeIntervalMs) {
		lastSampleMs = nowMs;
		lastError = position;
	}

	output = (Int16)Clamp(p + i + d, -32767, 32767);
	return output;
}

void PIDComputationService::Mix(Int16 base, Int16 correction, Int8 position, UInt8 mode,
								Int16 &left, Int16 &right)
{
	Int32 l, r;

	if (mode == PidDifferential) {
		l = (Int32)base + correction;
		r = (Int32)base - correction;
		if (position == Robot::LineLostLeft) {
			l = -LostTurnSpeed;
			r = LostTurnSpeed;
		} else if (position == Robot::LineLostRight) {
			l = LostTurnSpeed;
			r = -LostTurnSpeed;
		}
	} else {
		if (correction < 0) {
			l = (Int32)base + correction;
			r = base;
		} else {
			l = base;
			r = (Int32)base - correction;
		}
		if (position == Robot::LineLostLeft) {
			l = -LostTurnSpeed;
			r = base;
		} else if (position == Robot::LineLostRight) {
			l = base;
			r = -LostTurnSpeed;
		}
	}

	left = (Int16)Clamp(l, -VelocityLimit, VelocityLimit);
	right = (Int16)Clamp(r, -VelocityLimit, VelocityLimit);
}
