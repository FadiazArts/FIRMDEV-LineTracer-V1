/*
 * InputService.h
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_INPUTSERVICE_H_
#define INC_SERVICES_INPUTSERVICE_H_

#include <ButtonDriver.h>
#include <BuzzerDriver.h>

enum InputEvent : UInt8 {
	EventNone = 0,
	EventNext,
	EventPrev,
	EventBack,
	EventBackLong,
	EventEnter,
	EventEnterLong,
	EventInc,
	EventDec
};

class InputService {
public:
	static constexpr UInt8  ButtonCount = 6;
	static constexpr UInt8  QueueSize   = 8;
	static constexpr UInt32 TickMs      = 5;

	InputService(Button &btn1, Button &btn2, Button &btn3,
				 Button &btn4, Button &btn5, Button &btn6,
				 BuzzerDriver &buzzer);

	void Init();
	void SetClickTone(Int8 toneIndex) { clickTone = toneIndex; }

	void Poll();
	InputEvent Pop();

	UInt8 TakePressEdge();

	void Swallow();

private:
	Button *buttons[ButtonCount];
	BuzzerDriver &buzzer;
	Int8 clickTone;

	UInt8 down[ButtonCount];
	UInt8 armed[ButtonCount];
	UInt8 repeating[ButtonCount];
	UInt8 swallowed[ButtonCount];
	UInt8 pressEdge;

	InputEvent queue[QueueSize];
	UInt8 head;
	UInt8 count;

	void Push(InputEvent event);
	void Click();
	static UInt8 IsLongType(UInt8 index) { return index == 2 || index == 3; }
};

#endif
