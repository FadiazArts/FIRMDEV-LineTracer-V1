/*
 * ButtonDriver.h
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_BUTTONDRIVER_H_
#define INC_DRIVERS_BUTTONDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

class Button {
public:
	enum State_t {
		IDLE,
		PRESSED,
		RELEASED,
		HOLD,
		AUTO_REPEAT
	};

	Button(GPIO_TypeDef* port, UInt16 pin);
	State_t GetState();
	void Listening();
	void SetDebounceTime(UInt32);
	void SetHoldingTime(UInt32);
	void SetRepeatTime(UInt32);
	UInt8 isPressed();

private:
	UInt32 tick;
	UInt32 prevTimer;

	volatile UInt32 debounceTime;
	volatile UInt32 holdTime;
	volatile UInt32 repeatTime;
	volatile UInt8 stateChanged;
	volatile State_t presentState;
	volatile State_t prevState;

	GPIO_TypeDef* port;
	UInt16 pin;

	void NextState(State_t);

	void HandleIdle();
	void HandlePressed();
	void HandleReleased();
	void HandleHold();
	void HandleAutoRepeat();
};


#endif /* INC_DRIVERS_BUTTONDRIVER_H_ */
