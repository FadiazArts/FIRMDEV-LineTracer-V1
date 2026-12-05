/*
 * ButtonDriver.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include <Drivers/ButtonDriver.h>

Button::Button(GPIO_TypeDef* port, UInt16 pin)
{
	this->port = port;
	this->pin  = pin;

	tick         = 0;
	prevTimer    = 0;
	presentState = IDLE;
	stateChanged = 0x00;

	SetDebounceTime(30);
	SetHoldingTime(600);
	SetRepeatTime(80);
}

void Button::Listening()
{
	tick++;

	switch (presentState) {
	case IDLE:
		HandleIdle();
		break;
	case PRESSED:
		HandlePressed();
		break;
	case HOLD:
		HandleHold();
	break;
	case AUTO_REPEAT:
		HandleAutoRepeat();
		break;
	case RELEASED:
		NextState(IDLE);
	break;
	}
}

Button::State_t Button::GetState()
{
	if (stateChanged) {
		stateChanged = 0x00;
		return presentState;
	}

	return IDLE;
}

void Button::SetDebounceTime(UInt32 value)
{
	debounceTime = value;
}

void Button::SetHoldingTime(UInt32 value)
{
	holdTime = value;
}

void Button::SetRepeatTime(UInt32 value)
{
	repeatTime = value;
}

void Button::HandleReleased()
{
	NextState(IDLE);
}

void Button::NextState(State_t nextState)
{
	if (presentState != nextState) {
		presentState = nextState;
		stateChanged = 0x01;
	}
}

void Button::HandleIdle()
{
	if (!HAL_GPIO_ReadPin(port, pin)) {
		if ((tick - prevTimer) >= debounceTime) {
			NextState(PRESSED);
		}
	} else {
		prevTimer = tick;
	}
}

void Button::HandlePressed()
{
	if (!HAL_GPIO_ReadPin(port, pin)) {
		if ((tick - prevTimer) >= holdTime) {
			NextState(HOLD);
		}
	} else {
		NextState(RELEASED);
	}
}

void Button::HandleHold()
{
	if (!HAL_GPIO_ReadPin(port, pin)) {
		NextState(AUTO_REPEAT);
	} else {
		NextState(RELEASED);
	}
}

void Button::HandleAutoRepeat()
{
	if (!HAL_GPIO_ReadPin(port, pin)) {
		if ((tick - prevTimer) >= repeatTime) {
			prevTimer = tick;
			stateChanged = 0x01;
		}
	} else {
		NextState(RELEASED);
	}
}

UInt8 Button::isPressed() {
	if (GetState() == PRESSED)
		return 0x01;
	else
		return 0x00;
}
