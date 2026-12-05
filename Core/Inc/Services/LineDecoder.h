/*
 * LineDecoder.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_LINEDECODER_H_
#define INC_SERVICES_LINEDECODER_H_

#include <RobotModel.h>

class LineDecoder : public LineSource {
public:
	static constexpr UInt8  Count           = Robot::SensorCount;
	static constexpr UInt16 ManualDeltaMin  = 400;
	static constexpr UInt16 ManualThresDiv  = 180;
	static constexpr UInt16 FlatLowLevel    = 400;
	static constexpr UInt16 SaturationLevel = 1015;
	static constexpr UInt8  AutoInvertCount = 8;

	LineDecoder();

	void Configure(const SystemConfig &config);
	void SetCalibration(UInt16 low, UInt16 high);
	void ClearOffsets();

	void Load(const UInt16 *values);

	void Digitize(UInt8 color);

	Int8 Detect(UInt8 lineMode) override;
	UInt16 GetSensByte() const override { return sensByte; }
	void ResetPosition() override { linePos = 0; }

	Int8   GetLinePos() const { return linePos; }
	UInt16 GetValue(UInt8 position) const { return position < Count ? value[position] : 0; }
	UInt16 GetResultLow() const { return resultLow; }
	UInt16 GetResultHigh() const { return resultHigh; }
	UInt16 GetThreshold() const { return threshold; }
	UInt16 GetCalLo() const { return calLo; }
	UInt16 GetCalHi() const { return calHi; }

private:
	UInt8  useAtc;
	UInt16 atcDeltaMin;
	UInt16 atcThresDiv;
	UInt16 calLo;
	UInt16 calHi;
	UInt16 offset[Count];

	UInt16 value[Count];
	UInt8  level[Count];
	UInt16 resultLow;
	UInt16 resultHigh;
	UInt16 threshold;
	UInt16 sensByte;
	Int8   linePos;
};

#endif
