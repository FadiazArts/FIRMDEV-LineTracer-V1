/*
 * LineDecoder.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <LineDecoder.h>

namespace {
const UInt16 LineLut[27] = {
	0x2000, 0x3000, 0x1000, 0x1800, 0x0800, 0x0C00, 0x0400,
	0x0600, 0x0200, 0x0300, 0x0100, 0x0180, 0x0080, 0x00C0,
	0x0040, 0x0060, 0x0020, 0x0030, 0x0010, 0x0018, 0x0008,
	0x000C, 0x0004, 0x0006, 0x0002, 0x0003, 0x0001
};

const Int8 LutPosition[27] = {
	-30, -26, -22, -18, -14, -10, -7, -6, -5, -4, -3, -2, -1,
	0,
	1, 2, 3, 4, 5, 6, 7, 10, 14, 18, 22, 26, 30
};

const UInt8 CentreOrder[27] = {
	13, 12, 14, 11, 15, 10, 16, 9, 17, 8, 18, 7, 19, 6,
	20, 5, 21, 4, 22, 3, 23, 2, 24, 1, 25, 0, 26
};

const UInt8 SplitOrder[27] = {
	0, 26, 1, 25, 2, 24, 3, 23, 4, 22, 5, 21, 6, 20,
	7, 19, 8, 18, 9, 17, 10, 16, 11, 15, 12, 14, 13
};

const UInt8 LeftOrder[27] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
	14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26
};

const UInt8 RightOrder[27] = {
	26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13,
	12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
};
}

LineDecoder::LineDecoder() :
		useAtc(1),
		atcDeltaMin(ManualDeltaMin),
		atcThresDiv(ManualThresDiv),
		calLo(Robot::SensorMaxValue),
		calHi(0),
		resultLow(0),
		resultHigh(0),
		threshold(Robot::SensorMaxValue),
		sensByte(0),
		linePos(0)
{
	for (UInt8 i = 0; i < Count; i++) {
		offset[i] = 0;
		value[i] = 0;
		level[i] = 0;
	}
}

void LineDecoder::Configure(const SystemConfig &config)
{
	useAtc      = config.useAtc ? 1 : 0;
	atcDeltaMin = config.atcDeltaMin;
	atcThresDiv = config.atcThresDiv;
	calLo       = config.calLo;
	calHi       = config.calHi;
	for (UInt8 i = 0; i < Count; i++) {
		offset[i] = config.sensorOffset[i];
	}
}

void LineDecoder::SetCalibration(UInt16 low, UInt16 high)
{
	calLo = low;
	calHi = high;
}

void LineDecoder::ClearOffsets()
{
	for (UInt8 i = 0; i < Count; i++) offset[i] = 0;
}

void LineDecoder::Load(const UInt16 *values)
{
	resultHigh = 0;
	resultLow = Robot::SensorMaxValue;

	for (UInt8 i = 0; i < Count; i++) {
		UInt16 v = values[i];
		v = (v < offset[i]) ? 0 : (UInt16)(v - offset[i]);
		value[i] = v;
		if (v > resultHigh) resultHigh = v;
		if (v < resultLow)  resultLow = v;
	}
}

void LineDecoder::Digitize(UInt8 color)
{
	UInt16 low, high, deltaMin, thresDiv;

	if (useAtc) {
		low = resultLow;
		high = resultHigh;
		deltaMin = atcDeltaMin;
		thresDiv = atcThresDiv;
	} else {
		low = calLo;
		high = calHi;
		deltaMin = ManualDeltaMin;
		thresDiv = ManualThresDiv;
	}

	UInt16 delta = (UInt16)(high - low);

	if (delta < deltaMin) {
		threshold = (low > FlatLowLevel) ? 0 : Robot::SensorMaxValue;
	} else {
		UInt32 t = (UInt32)delta * 100U / (thresDiv ? thresDiv : 1U) + low;
		threshold = (t > 0xFFFFU) ? (UInt16)0xFFFF : (UInt16)t;
	}

	Int32 clearLevel = (Int32)threshold - (Int32)(delta / 50);
	UInt8 count = 0;

	for (UInt8 i = 0; i < Count; i++) {
		if (value[i] >= threshold) {
			level[i] = 1;
		} else if ((Int32)value[i] <= clearLevel) {
			level[i] = 0;
		}
		count = (UInt8)(count + level[i]);
	}

	if (!(level[0] | level[1] | level[Count - 2] | level[Count - 1])) count = 0;

	UInt8 invert = (color == ColorWhite) ||
				   (color == ColorAuto && count >= AutoInvertCount);

	UInt16 bits = 0;
	for (UInt8 i = 0; i < Count; i++) {
		if (level[i] ^ invert) bits = (UInt16)(bits | (1U << (Count - 1 - i)));
	}
	sensByte = bits;
}

Int8 LineDecoder::Detect(UInt8 lineMode)
{
	const UInt8 *order;
	UInt8 anyCount = 0;

	switch (lineMode) {
	case LineSplit: order = SplitOrder; break;
	case LineLeft:  order = LeftOrder;  anyCount = 14; break;
	case LineRight: order = RightOrder; anyCount = 14; break;
	case LineCenter:
	case LineNormal:
	default:        order = CentreOrder; break;
	}

	for (UInt8 k = 0; k < 27; k++) {
		UInt16 pattern = LineLut[order[k]];
		UInt8 match = (k < anyCount) ? ((sensByte & pattern) != 0)
									 : ((sensByte & pattern) == pattern);
		if (match) {
			linePos = LutPosition[order[k]];
			return linePos;
		}
	}

	if (sensByte == 0) {
		switch (lineMode) {
		case LineCenter:
			linePos = 7;
			break;
		case LineLeft:
			linePos = (linePos == -30) ? Robot::LineLostLeft : Robot::LineLostRight;
			break;
		case LineRight:
			linePos = (linePos == 30) ? Robot::LineLostRight : Robot::LineLostLeft;
			break;
		default:
			if (linePos == 30)       linePos = Robot::LineLostRight;
			else if (linePos == -30) linePos = Robot::LineLostLeft;
			break;
		}
	}

	return linePos;
}
