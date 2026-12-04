/*
 * BuzzerDriver.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include <BuzzerDriver.h>
#include <FreeRTOS.h>
#include <task.h>

BuzzerDriver::BuzzerDriver(GPIO_TypeDef *port, UInt16 pin, UInt8 activeLevel) :
		port(port),
		pin(pin),
		activeLevel(activeLevel),
		presentState(BUZZER_STATE_IDLE),
		toneIndex(0),
		segmentIndex(0),
		segmentStart(0),
		tickCount(0),
		toneCount(0)
{
	for (UInt8 i = 0; i < MaxToneRegistry; i++) {
		tone[i].codec    = NULL;
		tone[i].duration = NULL;
		tone[i].length   = 0;
	}

	WritePin(0);
}

void BuzzerDriver::WritePin(UInt8 on)
{
	GPIO_PinState state = (on == 1) ? (GPIO_PinState)activeLevel
									: (GPIO_PinState)(activeLevel ? 0 : 1);
	HAL_GPIO_WritePin(port, pin, state);
}

UInt8 BuzzerDriver::AddTone(const Tone &toneToAdd)
{
	if (toneCount >= MaxToneRegistry) return MaxToneRegistry;

	tone[toneCount] = toneToAdd;
	return toneCount++;
}

UInt8 BuzzerDriver::Play(UInt8 index)
{
	if (index >= toneCount) return 0;

	const Tone &selected = tone[index];
	if (selected.codec == NULL || selected.duration == NULL || selected.length == 0) {
		return 0;
	}

	toneIndex    = index;
	segmentIndex = 0;
	segmentStart = (UInt32)xTaskGetTickCount();
	presentState = BUZZER_STATE_ACTIVE;

	ApplySegment();
	return 1;
}

void BuzzerDriver::Stop()
{
	presentState = BUZZER_STATE_IDLE;
	segmentIndex = 0;
	WritePin(0);
}

void BuzzerDriver::ApplySegment()
{
	const Tone &selected = tone[toneIndex];
	if (selected.codec[segmentIndex] == 0) {
		WritePin(0);
	} else {
		WritePin(1);
	}
}

void BuzzerDriver::Routine()
{
	tickCount = (UInt32)xTaskGetTickCount();

	if (presentState != BUZZER_STATE_ACTIVE) return;

	const Tone &selected = tone[toneIndex];
	if (segmentIndex >= selected.length) {
		Stop();
		return;
	}

	UInt32 elapsed = tickCount - segmentStart;
	if (elapsed < selected.duration[segmentIndex]) return;

	segmentIndex++;
	segmentStart = tickCount;

	if (segmentIndex >= selected.length) {
		Stop();
		return;
	}

	ApplySegment();
}

BuzzerDriver::BuzzerState_t BuzzerDriver::GetStatus() const
{
	if (presentState == BUZZER_STATE_ACTIVE) return BUZZER_STATE_ACTIVE;

	return BUZZER_STATE_IDLE;
}
