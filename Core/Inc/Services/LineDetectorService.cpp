/*
 * SensorAcquisitionService.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <LineDetectorService.h>
#include <adc.h>
#include <tim.h>

namespace {
	LineDetectorService *activeInstance = NULL;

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

LineDetectorService::LineDetectorService(CD74HC4067 &mux,
										 UInt8 activeSensorCount,
										 UInt16 threshold,
										 UInt16 deadBand,
										 LineColor_t lineColor) :
		mux(mux),
		activeSensorCount(activeSensorCount < 1 ? 1 :
						  (activeSensorCount > MaxChannels ? MaxChannels : activeSensorCount)),
		lineColor(lineColor),
		thresholdValue(threshold),
		deadBandValue(deadBand),
		blackLevel(threshold > (UInt16)(deadBand / 2) ? (UInt16)(threshold - deadBand / 2) : 0),
		whiteLevel((UInt16)(threshold + deadBand / 2)),
		bufferIndex(0),
		channelIndex(0),
		error(0),
		lineType(NORMAL_LINE),
		frameReady(0)
{
	for (UInt8 i = 0; i < MaxChannels; i++) {
		resultRaw[0][i] = 0;
		resultRaw[1][i] = 0;
		resultDiscrete[0][i] = 0;
		resultDiscrete[1][i] = 0;
		calibMin[i] = AdcMaxValue;
		calibMax[i] = 0;
	}
}

void LineDetectorService::Start()
{
	activeInstance = this;
	channelIndex = 0;
	frameReady = 0;
	error = 0;
	lineType = NORMAL_LINE;
	mux.ResetToFirstChannel();
}

void LineDetectorService::Stop()
{
	if (activeInstance == this) {
		activeInstance = NULL;
	}
	frameReady = 0;
}

UInt8 LineDetectorService::rgbToDigit(UInt16 rawValue) const
{
	if (lineColor == LINE_COLOR_WHITE) {
		if (rawValue >= whiteLevel) return 1;
		if (rawValue <= blackLevel) return 0;
		return 0;
	}

	if (rawValue <= blackLevel) return 1;
	if (rawValue >= whiteLevel) return 0;
	return 0;
}

UInt8 LineDetectorService::DigitizeSensorValue(UInt16 rawValue) const
{
	return rgbToDigit(rawValue);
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

	UInt8 frame = bufferIndex;
	UInt8 channel = channelIndex;

	if (channel < activeSensorCount) {
		resultRaw[frame][channel] = rawValue;
		resultDiscrete[frame][channel] = rgbToDigit(rawValue);

		if (rawValue < calibMin[channel]) calibMin[channel] = rawValue;
		if (rawValue > calibMax[channel]) calibMax[channel] = rawValue;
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
	frameReady = 1;

	computeError();
	classifyLine();
}

void LineDetectorService::computeError()
{
	UInt8 frame = (UInt8)(bufferIndex ^ 0x01);
	Int32 weightedSum = 0;
	Int32 weightCount = 0;

	for (UInt8 i = 0; i < activeSensorCount; i++) {
		if (resultDiscrete[frame][i]) {
			weightedSum += (Int32)i * (Int32)resultDiscrete[frame][i];
			weightCount += resultDiscrete[frame][i];
		}
	}

	if (weightCount == 0) {
		error = 0;
		return;
	}

	Int32 centroid = weightedSum / weightCount;
	Int32 maxIndex = (Int32)(activeSensorCount - 1);
	Int32 midpoint = maxIndex / 2;
	Int32 span = (midpoint == 0) ? 1 : midpoint;

	Int32 scaled = ((centroid - midpoint) * MaxError) / span;

	if (scaled > MaxError)  scaled = MaxError;
	if (scaled < -MaxError) scaled = -MaxError;

	error = (Int16)scaled;
}

void LineDetectorService::classifyLine()
{
	UInt8 frame = (UInt8)(bufferIndex ^ 0x01);
	UInt8 active = 0;
	UInt8 firstIndex = MaxChannels;
	UInt8 lastIndex = 0;
	UInt8 transitions = 0;
	UInt8 previous = 0;

	for (UInt8 i = 0; i < activeSensorCount; i++) {
		UInt8 on = resultDiscrete[frame][i];
		if (on) {
			active++;
			if (firstIndex == MaxChannels) firstIndex = i;
			lastIndex = i;
		}
		if (i > 0 && on != previous) transitions++;
		previous = on;
	}

	if (active == 0) {
		lineType = SPLIT_LINE;
		return;
	}

	if (transitions > 1) {
		lineType = SPLIT_LINE;
		return;
	}

	Int32 midpoint = (Int32)(activeSensorCount - 1) / 2;
	Int32 center = ((Int32)firstIndex + (Int32)lastIndex) / 2;

	if (center < midpoint) {
		lineType = LEFT_LINE;
	} else if (center > midpoint) {
		lineType = RIGHT_LINE;
	} else {
		lineType = center == midpoint ? CENTER_LINE : NORMAL_LINE;
	}
}

void LineDetectorService::Calibration()
{
	for (UInt8 i = 0; i < MaxChannels; i++) {
		calibMin[i] = AdcMaxValue;
		calibMax[i] = 0;
	}
}

void LineDetectorService::CopyLatestFrame(UInt16 *destinationBuffer) const
{
	if (destinationBuffer == NULL) return;

	UInt8 frame = (UInt8)(bufferIndex ^ 0x01);
	for (UInt8 i = 0; i < activeSensorCount; i++) {
		destinationBuffer[i] = resultRaw[frame][i];
	}
}

UInt16 LineDetectorService::GetSensorValue(UInt8 channel) const
{
	if (channel >= activeSensorCount) return 0;

	UInt8 frame = (UInt8)(bufferIndex ^ 0x01);
	return resultRaw[frame][channel];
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
