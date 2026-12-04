/*
 * SensorAcquisitionService.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_LINEDETECTORSERVICE_H_
#define INC_SERVICES_LINEDETECTORSERVICE_H_

#include <main.h>
#include <MultiplexerDriver.h>

class LineDetectorService {
public:
	enum LineType_t {
		NORMAL_LINE,
		CENTER_LINE,
		SPLIT_LINE,
		LEFT_LINE,
		RIGHT_LINE
	};

	enum LineColor_t {
		LINE_COLOR_BLACK,
		LINE_COLOR_WHITE,
		LINE_COLOR_AUTO
	};

	static constexpr UInt8  MaxChannels       = CD74HC4067::MaxHardwareChannels;
	static constexpr UInt16 AdcMaxValue       = 4095;
	static constexpr UInt16 DefaultThreshold  = 1200;
	static constexpr UInt16 DefaultDeadBand   = 400;
	static constexpr Int16  MaxError          = 1000;
	static constexpr UInt32 SignalFrameReady  = 0x01;

	LineDetectorService(CD74HC4067 &mux,
						UInt8 activeSensorCount = MaxChannels,
						UInt16 threshold = DefaultThreshold,
						UInt16 deadBand  = DefaultDeadBand,
						LineColor_t lineColor = LINE_COLOR_BLACK);

	void Start();
	void Stop();

	void OnSampleTimerElapsedISR();
	void OnConversionComplete(UInt16 rawValue);

	void Calibration();
	void CopyLatestFrame(UInt16 *destinationBuffer) const;
	void CopyLastestFrame(UInt16 *destinationBuffer) const { CopyLatestFrame(destinationBuffer); }
	UInt16 GetSensorValue(UInt8 channel) const;

	Int16 GetError() const { return error; }
	LineType_t GetLineType() const { return lineType; }

	UInt8 IsFrameReady() const { return frameReady; }
	void ClearFrameReady() { frameReady = 0; }

	UInt8 GetActiveChannelCount() const { return activeSensorCount; }

	UInt8 DigitizeSensorValue(UInt16 rawValue) const;

private:
	CD74HC4067 &mux;
	UInt8 activeSensorCount;
	LineColor_t lineColor;

	UInt16 thresholdValue;
	UInt16 deadBandValue;
	UInt16 blackLevel;
	UInt16 whiteLevel;

	UInt16 resultRaw[2][MaxChannels];
	UInt8  resultDiscrete[2][MaxChannels];
	volatile UInt8 bufferIndex;
	volatile UInt8 channelIndex;

	volatile Int16 error;
	volatile LineType_t lineType;
	volatile UInt8 frameReady;

	UInt16 calibMin[MaxChannels];
	UInt16 calibMax[MaxChannels];

	void publishFrame();
	void computeError();
	void classifyLine();
	UInt8 rgbToDigit(UInt16 rawValue) const;
};

#endif /* INC_SERVICES_LINEDETECTORSERVICE_H_ */
