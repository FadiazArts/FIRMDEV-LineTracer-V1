/*
 * MultiplexerDriver.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_MULTIPLEXERDRIVER_H_
#define INC_DRIVERS_MULTIPLEXERDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

struct GPIO_Pin {
	GPIO_TypeDef *port;
	UInt8 pin;
};

class CD74HC4067 {
public:
	static constexpr UInt8 MaxHardwareChannels = 16;
	static constexpr UInt8 MaxSelectorChannels = 4;

	CD74HC4067(GPIO_Pin s0,
			   GPIO_Pin s1,
			   GPIO_Pin s2,
			   GPIO_Pin s3,
			   UInt8 activeSensorCount = MaxHardwareChannels);

	void SelectChannel(UInt8 channel);
	void ResetToFirstChannel();
	UInt8 AdvanceToNextChannel();
	UInt8 GetCurrentChannel() const;
	UInt8 GetActiveChannelCount() const;


private:
	GPIO_Pin selectPins[MaxSelectorChannels];
	UInt8 activeSensorCount;
	UInt8 currentChannel;

	void WriteSelectPins(UInt8 channel);
};


#endif /* INC_DRIVERS_MULTIPLEXERDRIVER_H_ */
