/*
 * LineDetectorService.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_LINEDETECTORSERVICE_H_
#define INC_SERVICES_LINEDETECTORSERVICE_H_

#include <main.h>
#include <cmsis_os.h>
#include <MultiplexerDriver.h>
#include <RobotModel.h>

class LineDetectorService {
public:
	static constexpr UInt8  MaxChannels      = CD74HC4067::MaxHardwareChannels;
	static constexpr UInt8  SensorCount      = Robot::SensorCount;
	static constexpr UInt32 SignalFrameReady = 0x01;

	static constexpr UInt8  RawInverted      = 1;

	LineDetectorService(CD74HC4067 &mux, UInt8 activeSensorCount = SensorCount);

	void Start();
	void Stop();

	void SetFrameListener(osThreadId thread) { listener = thread; }

	void OnSampleTimerElapsedISR();
	void OnConversionComplete(UInt16 rawValue);

	void CopyLatestFrame(UInt16 *destination) const;

	UInt32 GetFrameCount() const { return frameCount; }
	UInt8 GetActiveChannelCount() const { return activeSensorCount; }

private:
	CD74HC4067 &mux;
	UInt8 activeSensorCount;

	UInt16 resultRaw[2][MaxChannels];
	volatile UInt8 bufferIndex;
	volatile UInt8 channelIndex;
	volatile UInt32 frameCount;
	volatile osThreadId listener;

	void publishFrame();
};

#endif
