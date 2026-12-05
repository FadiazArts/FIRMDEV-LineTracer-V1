/*
 * MultiplexerDriver.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <MultiplexerDriver.h>

CD74HC4067::CD74HC4067(GPIO_Pin s0,
					   GPIO_Pin s1,
					   GPIO_Pin s2,
					   GPIO_Pin s3,
					   UInt8 activeSensorCount) :
		selectPins { s0, s1, s2, s3},
		activeSensorCount(activeSensorCount < 1 ? 1 :
						  (activeSensorCount > MaxHardwareChannels ? MaxHardwareChannels
																   : activeSensorCount)),
		currentChannel(0)
		{}

void CD74HC4067::SelectChannel(UInt8 channel)
{
		if (channel >= MaxHardwareChannels) return;
		currentChannel = channel;
		WriteSelectPins(channel);
}

void CD74HC4067::WriteSelectPins(UInt8 channel)
{
	for (UInt8 bitIndex = 0; bitIndex < MaxSelectorChannels; bitIndex++)
	{
		GPIO_PinState pinState = (((channel >> bitIndex) & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
		HAL_GPIO_WritePin(selectPins[bitIndex].port, selectPins[bitIndex].pin, pinState);
	}
}

UInt8 CD74HC4067::GetCurrentChannel() const
{
	return currentChannel;
}

UInt8 CD74HC4067::GetActiveChannelCount() const
{
	return activeSensorCount;
}

UInt8 CD74HC4067::AdvanceToNextChannel()
{
	currentChannel++;

	if (currentChannel >= GetActiveChannelCount())
	{
		currentChannel = 0;
		WriteSelectPins(currentChannel);
		return 1;
	}

	WriteSelectPins(currentChannel);
	return 0;
}

void CD74HC4067::ResetToFirstChannel()
{
	currentChannel = 0;
	WriteSelectPins(currentChannel);
}
