/*
 * SensorAcquisitionService.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_LINEDETECTORSERVICE_H_
#define INC_SERVICES_LINEDETECTORSERVICE_H_

#include <MultiplexerDriver.h>

class LineDetectorService : public CD74HC4067 {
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

	static constexpr UInt32 SignalFrameReady 	  = 0x01;
	static constexpr UInt16 DefaultThreshold      = 1200;
	static constexpr UInt16 DefaultDeadBand       = 400;

	LineDetectorService(CD74HC4067 MuxDriver,
							 UInt16 threshold = DefaultThreshold,
							 UInt16 deadBand  = DefaultDeadBand);

	void Start();
	void Stop();
	void OnSampleTimerElapsedISR();
	void Calibration();
	void CopyLastestFrame(UInt16 *destinationBuffer) const;
	UInt16 GetSensorValue(UInt8 channel) const;
	void DigitizeSensorValue(UInt16 ResultLow, UInt16 ResultHigh, UInt16 DeltaMin, LineColor_t lineColor = LINE_COLOR_BLACK);

private:
	UInt16 resultRaw[MaxHardwareChannels];
	UInt8 resultDiscrete[MaxHardwareChannels];
	LineType_t lineType;
	UInt16 thresholdValue;
	UInt16 deadBandValue;
	UInt16 DeltaValue;

};



#endif /* INC_SERVICES_LINEDETECTORSERVICE_H_ */
