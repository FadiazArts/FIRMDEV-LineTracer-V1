/*
 * VoltageSensorDriver.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <VoltageSensorDriver.h>

VoltageSensor::VoltageSensor(ADC_HandleTypeDef *hadc) :
		hadc(hadc),
		millivolts(0),
		primed(0)
{
}

void VoltageSensor::Init()
{
	HAL_ADCEx_Calibration_Start(hadc);
}

UInt8 VoltageSensor::ReadMillivolts(UInt16 &value)
{
	if (HAL_ADC_Start(hadc) != HAL_OK) return 0;

	UInt8 ok = (HAL_ADC_PollForConversion(hadc, 2) == HAL_OK);
	UInt32 raw = ok ? HAL_ADC_GetValue(hadc) : 0;
	HAL_ADC_Stop(hadc);
	if (!ok) return 0;

	UInt32 adcMv = raw * AdcReferenceMv / AdcFullScale;
	UInt32 mv = adcMv * DividerRatioX1000 / 1000U + OffsetMv;
	value = (mv > 0xFFFFU) ? (UInt16)0xFFFF : (UInt16)mv;
	return 1;
}

UInt16 VoltageSensor::Sample()
{
	UInt16 a, b;
	if (!ReadMillivolts(a) || !ReadMillivolts(b)) return millivolts;

	UInt16 reading = (UInt16)(((UInt32)a + b) / 2U);
	if (!primed) {
		millivolts = reading;
		primed = 1;
	} else {
		millivolts = (UInt16)(((UInt32)millivolts + reading) / 2U);
	}
	return millivolts;
}
