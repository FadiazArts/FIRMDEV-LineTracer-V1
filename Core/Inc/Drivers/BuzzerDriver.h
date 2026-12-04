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
	UInt8 *codec;
	UInt8 *duration;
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
	void Play(UInt8 toneIndex);
	void Stop();
	UInt8 AddTone(Tone tone);
	UInt8 isPlaying() const { return presentState; }
	BuzzerState_t GetStatus() const;

private:
	GPIO_TypeDef *port;
	UInt16 pin;
	UInt32 tick;
	UInt32 previousTime;
	UInt8 presentState;
	UInt8 activeLevel;
	Tone tone[MaxToneRegistry];
};




#endif /* INC_DRIVERS_BUZZERDRIVER_H_ */
