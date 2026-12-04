/*
 * BuzzerDriver.cpp
 *
 *  Created on: Dec 3, 2026
 *      Author: fadiazartamaulana
 */

#include <BuzzerDriver.h>

BuzzerDriver::BuzzerDriver(GPIO_TypeDef *port, UInt16 pin, UInt8 activeLevel):
			port(port),
			pin(pin) {};



