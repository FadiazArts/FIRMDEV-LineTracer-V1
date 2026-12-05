/*
 * LineDetectorService.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <LineDetectorService.h>
#include <adc.h>
#include <tim.h>
#include <FreeRTOS.h>
#include <task.h>

namespace {
	LineDetectorService *activeInstance = NULL;

	const UInt8 ChannelMap[Robot::SensorCount] = {
		0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13
	};

	void dispatchConversion(UInt16 rawValue)
	{
		if (activeInstance != NULL) {
			activeInstance->OnConversionComplete(rawValue);
		}
	}

	void dispatchSample()
	{
		if (activeInstance != NULL) {
			activeInstance->OnSampleTimerElapsedISR();
		}
	}
}

LineDetectorService::LineDetectorService(CD74HC4067 &mux, UInt8 activeSensorCount) :
		mux(mux),
		activeSensorCount(activeSensorCount < 1 ? 1 :
						  (activeSensorCount > MaxChannels ? MaxChannels : activeSensorCount)),
		bufferIndex(0),
		channelIndex(0),
		frameCount(0),
		listener(NULL)
{
	for (UInt8 i = 0; i < MaxChannels; i++) {
		resultRaw[0][i] = 0;
		resultRaw[1][i] = 0;
	}
}

void LineDetectorService::Start()
{
	HAL_ADCEx_Calibration_Start(&hadc1);

	channelIndex = 0;
	mux.ResetToFirstChannel();
	activeInstance = this;
}

void LineDetectorService::Stop()
{
	if (activeInstance == this) {
		activeInstance = NULL;
	}
}

void LineDetectorService::OnSampleTimerElapsedISR()
{
	if (activeInstance != this) return;

	UInt8 channel = channelIndex;
	if (channel >= activeSensorCount) {
		channelIndex = 0;
		mux.ResetToFirstChannel();
		return;
	}

	mux.SelectChannel(channel);
	HAL_ADC_Start_IT(&hadc1);
}

void LineDetectorService::OnConversionComplete(UInt16 rawValue)
{
	if (activeInstance != this) return;

	UInt8 channel = channelIndex;
	if (channel < activeSensorCount) {
		resultRaw[bufferIndex][channel] = rawValue;
	}

	channelIndex = (UInt8)(channel + 1);

	if (channelIndex >= activeSensorCount) {
		channelIndex = 0;
		mux.ResetToFirstChannel();
		publishFrame();
	}
}

void LineDetectorService::publishFrame()
{
	bufferIndex = (UInt8)(bufferIndex ^ 0x01);
	frameCount = frameCount + 1;

	osThreadId thread = listener;
	if (thread != NULL) {
		osSignalSet(thread, (int32_t)SignalFrameReady);
	}
}

void LineDetectorService::CopyLatestFrame(UInt16 *destination) const
{
	if (destination == NULL) return;

	UInt16 raw[Robot::SensorCount];

	taskENTER_CRITICAL();
	const UInt16 *frame = resultRaw[bufferIndex ^ 0x01];
	for (UInt8 i = 0; i < Robot::SensorCount; i++) {
		UInt8 channel = ChannelMap[i];
		raw[i] = (channel < activeSensorCount) ? frame[channel] : 0;
	}
	taskEXIT_CRITICAL();

	for (UInt8 i = 0; i < Robot::SensorCount; i++) {
		UInt16 value = (UInt16)(raw[i] >> 2);
		destination[i] = RawInverted ? (UInt16)(Robot::SensorMaxValue - value) : value;
	}
}

extern "C" void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	if (hadc->Instance != ADC1) return;

	UInt16 raw = (UInt16)HAL_ADC_GetValue(hadc);
	dispatchConversion(raw);
}

extern "C" void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance != TIM2) return;

	dispatchSample();
}
