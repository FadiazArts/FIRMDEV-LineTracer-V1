/*
 * BuzzerDriver.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_BUZZERDRIVER_H_
#define INC_DRIVERS_BUZZERDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

struct Tone {
	const UInt8 *codec;
	const UInt8 *duration;
	UInt8 length;
};

class BuzzerDriver {
public:
	enum BuzzerState_t {
		BUZZER_STATE_IDLE,
		BUZZER_STATE_ACTIVE
	};

	static constexpr UInt8 MaxToneRegistry = 10;

	BuzzerDriver(GPIO_TypeDef *port, UInt16 pin, UInt8 activeLevel = 0x01);

	void Routine();
	UInt8 Play(UInt8 toneIndex);
	void Stop();
	UInt8 AddTone(const Tone &tone);

	UInt8 isPlaying() const { return presentState; }
	BuzzerState_t GetStatus() const;

private:
	GPIO_TypeDef *port;
	UInt16 pin;

	UInt8 activeLevel;
	UInt8 presentState;

	UInt8 toneIndex;
	UInt8 segmentIndex;
	UInt32 segmentStart;
	UInt32 tickCount;

	Tone tone[MaxToneRegistry];
	UInt8 toneCount;

	void WritePin(UInt8 on);
	void ApplySegment();
};

#endif /* INC_DRIVERS_BUZZERDRIVER_H_ */
