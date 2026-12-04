/*
 * EEPROMDriver.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_DRIVERS_STORAGEDRIVER_H_
#define INC_DRIVERS_STORAGEDRIVER_H_

#include <main.h>
#include <Helper/Typedef.h>

class StorageDriver {
public:
	static constexpr UInt8 Address16Bit = 0x10;
	static constexpr UInt8 Address8Bit  = 0x08;

	static constexpr UInt32 DefaultTimeout = 100;

	StorageDriver(I2C_HandleTypeDef *hi2c,
				  UInt16 deviceAddress,
				  UInt8 addressSize = Address16Bit,
				  UInt32 pageSize = 32,
				  UInt32 timeout = DefaultTimeout);

	UInt8 IsReady() const { return ready; }

	UInt8 Read(UInt16 memAddress, UInt8 *destination, UInt32 length);
	UInt8 Write(UInt16 memAddress, const UInt8 *source, UInt32 length);

private:
	I2C_HandleTypeDef *hi2c;
	UInt16 deviceAddress;
	UInt8 addressSize;
	UInt32 pageSize;
	UInt32 timeout;
	UInt8 ready;

	UInt8 WriteAddress(UInt8 *buffer, UInt16 memAddress) const;
	UInt8 WritePage(UInt16 memAddress, const UInt8 *source, UInt32 length);
	UInt8 WaitReady();
};

#endif /* INC_DRIVERS_STORAGEDRIVER_H_ */
