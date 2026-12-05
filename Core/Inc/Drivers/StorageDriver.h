/*
 * StorageDriver.h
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

	static constexpr UInt32 DefaultTimeout  = 100;
	static constexpr UInt32 DefaultPageSize = 256;
	static constexpr UInt32 DefaultCapacity = 131072;

	StorageDriver(I2C_HandleTypeDef *hi2c,
				  UInt16 deviceAddress,
				  UInt8 addressSize = Address16Bit,
				  UInt32 pageSize = DefaultPageSize,
				  UInt32 capacity = DefaultCapacity,
				  UInt32 timeout = DefaultTimeout);

	UInt8 IsReady() const { return ready; }
	UInt32 GetCapacity() const { return capacity; }
	UInt32 GetPageSize() const { return pageSize; }

	UInt8 Read(UInt32 memAddress, UInt8 *destination, UInt32 length);
	UInt8 Write(UInt32 memAddress, const UInt8 *source, UInt32 length);

private:
	I2C_HandleTypeDef *hi2c;
	UInt16 deviceAddress;
	UInt8 addressSize;
	UInt32 pageSize;
	UInt32 capacity;
	UInt32 timeout;
	UInt8 ready;

	UInt32 BankSize() const;
	UInt16 DeviceAddressFor(UInt32 memAddress) const;
	UInt16 MemAddSize() const;
	UInt8 InRange(UInt32 memAddress, UInt32 length) const;
	UInt8 WaitReady(UInt16 devAddress);
};

#endif
