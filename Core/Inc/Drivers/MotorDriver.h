/*
 * MotorDriver.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_MOTORDRIVER_H_
#define INC_DRIVERS_MOTORDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

class MotorDriver {
public:
	static constexpr UInt16 MaxResolution = 1023;
	static constexpr UInt16 DefaultVLimit = 1023;
	static constexpr UInt8  DefaultOffset = 100;

	MotorDriver(TIM_HandleTypeDef *htim);

	void Init();
	void Config(UInt16 vLimit, UInt8 offsetL, UInt8 offsetR);
	void Drive(Int16 vLeft, Int16 vRight);
	void Brake();
	void Coast();

	UInt16 GetVLimit() const { return _vLimit; }

private:
	TIM_HandleTypeDef *_htim;

	UInt16 _vLimit;
	UInt8  _offsetL;
	UInt8  _offsetR;

	void SetLeft(Int16 v);
	void SetRight(Int16 v);
	void WriteChannel(UInt32 channel, UInt16 value);
	UInt16 ApplyOffset(Int16 v, UInt8 offset) const;
};

#endif
