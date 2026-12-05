/*
 * VoltageSensorDriver.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_VOLTAGESENSORDRIVER_H_
#define INC_DRIVERS_VOLTAGESENSORDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

class VoltageSensor {
public:
	static constexpr UInt32 AdcReferenceMv = 3300;
	static constexpr UInt32 AdcFullScale   = 4095;

	static constexpr UInt32 DividerRatioX1000 = 4030;
	static constexpr UInt16 OffsetMv          = 0;

	VoltageSensor(ADC_HandleTypeDef *hadc);

	void Init();

	UInt16 Sample();

	UInt16 GetMillivolts() const { return millivolts; }

private:
	ADC_HandleTypeDef *hadc;
	UInt16 millivolts;
	UInt8 primed;

	UInt8 ReadMillivolts(UInt16 &value);
};

#endif
