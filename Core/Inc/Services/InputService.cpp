/*
 * InputService.cpp
 *
 *  Created on: Dec 5, 2026
 *      Author: fadiazartamaulana
 */

#include <InputService.h>

namespace {
	const InputEvent PressEvents[InputService::ButtonCount] = {
		EventNext, EventPrev, EventBack, EventEnter, EventInc, EventDec
	};
	const InputEvent LongEvents[InputService::ButtonCount] = {
		EventNone, EventNone, EventBackLong, EventEnterLong, EventNone, EventNone
	};

	const UInt32 DebounceTicks   = 6;
	const UInt32 RepeatHoldTicks = 100;
	const UInt32 RepeatTicks     = 6;
	const UInt32 LongPressTicks  = 60;
}

InputService::InputService(Button &btn1, Button &btn2, Button &btn3,
						   Button &btn4, Button &btn5, Button &btn6,
						   BuzzerDriver &buzzer) :
		buttons { &btn1, &btn2, &btn3, &btn4, &btn5, &btn6 },
		buzzer(buzzer),
		clickTone(-1),
		pressEdge(0),
		head(0),
		count(0)
{
	for (UInt8 i = 0; i < ButtonCount; i++) {
		down[i] = 0;
		armed[i] = 0;
		repeating[i] = 0;
		swallowed[i] = 0;
	}
	for (UInt8 i = 0; i < QueueSize; i++) queue[i] = EventNone;
}

void InputService::Init()
{
	for (UInt8 i = 0; i < ButtonCount; i++) {
		buttons[i]->SetDebounceTime(DebounceTicks);
		buttons[i]->SetHoldingTime(IsLongType(i) ? LongPressTicks : RepeatHoldTicks);
		buttons[i]->SetRepeatTime(RepeatTicks);
	}
}

void InputService::Push(InputEvent event)
{
	if (event == EventNone || count >= QueueSize) return;
	queue[(head + count) % QueueSize] = event;
	count++;
}

InputEvent InputService::Pop()
{
	if (count == 0) return EventNone;
	InputEvent event = queue[head];
	head = (UInt8)((head + 1) % QueueSize);
	count--;
	return event;
}

UInt8 InputService::TakePressEdge()
{
	UInt8 edge = pressEdge;
	pressEdge = 0;
	return edge;
}

void InputService::Swallow()
{
	head = 0;
	count = 0;
	for (UInt8 i = 0; i < ButtonCount; i++) {
		if (down[i]) swallowed[i] = 1;
		armed[i] = 0;
	}
}

void InputService::Click()
{
	if (clickTone >= 0) buzzer.Play((UInt8)clickTone);
}

void InputService::Poll()
{
	for (UInt8 i = 0; i < ButtonCount; i++) {
		buttons[i]->Listening();
		Button::State_t state = buttons[i]->GetState();

		switch (state) {
		case Button::PRESSED:
			down[i] = 1;
			repeating[i] = 0;
			pressEdge = 1;
			Click();
			if (IsLongType(i)) armed[i] = 1;
			else Push(PressEvents[i]);
			break;

		case Button::HOLD:
			if (IsLongType(i) && armed[i]) {
				armed[i] = 0;
				if (!swallowed[i]) {
					Push(LongEvents[i]);
					Click();
				}
			}
			break;

		case Button::AUTO_REPEAT:
			if (!IsLongType(i) && !swallowed[i]) {
				if (repeating[i]) Push(PressEvents[i]);
				repeating[i] = 1;
			}
			break;

		case Button::RELEASED:
			if (IsLongType(i) && armed[i] && !swallowed[i]) Push(PressEvents[i]);
			down[i] = 0;
			armed[i] = 0;
			repeating[i] = 0;
			swallowed[i] = 0;
			break;

		default:
			break;
		}
	}
}
