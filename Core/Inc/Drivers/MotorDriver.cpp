/*
 * MotorDriver.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <MotorDriver.h>
#include <tim.h>

MotorDriver::MotorDriver(TIM_HandleTypeDef *htim) :
		_htim(htim),
		_vLimit(DefaultVLimit),
		_offsetL(DefaultOffset),
		_offsetR(DefaultOffset)
{
}

void MotorDriver::Init()
{
	HAL_TIM_PWM_Start(_htim, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(_htim, TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(_htim, TIM_CHANNEL_3);
	HAL_TIM_PWM_Start(_htim, TIM_CHANNEL_4);

	__HAL_TIM_MOE_ENABLE(_htim);

	Coast();
}

void MotorDriver::Config(UInt16 vLimit, UInt8 offsetL, UInt8 offsetR)
{
	_vLimit  = (vLimit > MaxResolution) ? MaxResolution : vLimit;
	_offsetL = offsetL;
	_offsetR = offsetR;
}

void MotorDriver::WriteChannel(UInt32 channel, UInt16 value)
{
	if (value > MaxResolution) value = MaxResolution;

	__HAL_TIM_SET_COMPARE(_htim, channel, value);
}

UInt16 MotorDriver::ApplyOffset(Int16 v, UInt8 offset) const
{
	Int32 scaled = ((Int32)v * (Int32)offset) / 100;

	if (scaled > (Int32)MaxResolution)  scaled = (Int32)MaxResolution;
	if (scaled < -(Int32)MaxResolution) scaled = -(Int32)MaxResolution;

	return (UInt16)scaled;
}

void MotorDriver::SetLeft(Int16 v)
{
	v = (Int16)ApplyOffset(v, _offsetL);

	if (v >= 0) {
		if (v > (Int16)_vLimit) v = (Int16)_vLimit;
		WriteChannel(TIM_CHANNEL_1, MaxResolution);
		WriteChannel(TIM_CHANNEL_2, (UInt16)(MaxResolution - v));
	} else {
		if (v < -(Int16)_vLimit) v = -(Int16)_vLimit;
		WriteChannel(TIM_CHANNEL_2, MaxResolution);
		WriteChannel(TIM_CHANNEL_1, (UInt16)(MaxResolution + v));
	}
}

void MotorDriver::SetRight(Int16 v)
{
	v = (Int16)ApplyOffset(v, _offsetR);

	if (v >= 0) {
		if (v > (Int16)_vLimit) v = (Int16)_vLimit;
		WriteChannel(TIM_CHANNEL_4, MaxResolution);
		WriteChannel(TIM_CHANNEL_3, (UInt16)(MaxResolution - v));
	} else {
		if (v < -(Int16)_vLimit) v = -(Int16)_vLimit;
		WriteChannel(TIM_CHANNEL_3, MaxResolution);
		WriteChannel(TIM_CHANNEL_4, (UInt16)(MaxResolution + v));
	}
}

void MotorDriver::Drive(Int16 vLeft, Int16 vRight)
{
	SetLeft(vLeft);
	SetRight(vRight);
}

void MotorDriver::Brake()
{
	WriteChannel(TIM_CHANNEL_1, MaxResolution);
	WriteChannel(TIM_CHANNEL_2, MaxResolution);
	WriteChannel(TIM_CHANNEL_3, MaxResolution);
	WriteChannel(TIM_CHANNEL_4, MaxResolution);
}

void MotorDriver::Coast()
{
	WriteChannel(TIM_CHANNEL_1, 0);
	WriteChannel(TIM_CHANNEL_2, 0);
	WriteChannel(TIM_CHANNEL_3, 0);
	WriteChannel(TIM_CHANNEL_4, 0);
}
