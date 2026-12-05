/*
 * StorageDriver.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <StorageDriver.h>

StorageDriver::StorageDriver(I2C_HandleTypeDef *hi2c,
							  UInt16 deviceAddress,
							  UInt8 addressSize,
							  UInt32 pageSize,
							  UInt32 capacity,
							  UInt32 timeout) :
		hi2c(hi2c),
		deviceAddress(deviceAddress),
		addressSize(addressSize),
		pageSize(pageSize == 0 ? 1 : pageSize),
		capacity(capacity),
		timeout(timeout),
		ready(hi2c != NULL && capacity != 0)
{
}

UInt32 StorageDriver::BankSize() const
{
	return (addressSize == Address8Bit) ? 0x100UL : 0x10000UL;
}

UInt16 StorageDriver::DeviceAddressFor(UInt32 memAddress) const
{
	UInt16 bank = (UInt16)(memAddress / BankSize());
	return (UInt16)((deviceAddress | bank) << 1);
}

UInt16 StorageDriver::MemAddSize() const
{
	return (addressSize == Address8Bit) ? I2C_MEMADD_SIZE_8BIT : I2C_MEMADD_SIZE_16BIT;
}

UInt8 StorageDriver::InRange(UInt32 memAddress, UInt32 length) const
{
	return memAddress < capacity && length <= capacity - memAddress;
}

UInt8 StorageDriver::Read(UInt32 memAddress, UInt8 *destination, UInt32 length)
{
	if (!ready || destination == NULL || length == 0) return 0;
	if (!InRange(memAddress, length)) return 0;

	while (length > 0) {
		UInt32 chunk = BankSize() - (memAddress % BankSize());
		if (chunk > length) chunk = length;
		if (chunk > 0xFFFFUL) chunk = 0xFFFFUL;

		if (HAL_I2C_Mem_Read(hi2c, DeviceAddressFor(memAddress),
							 (UInt16)(memAddress % BankSize()), MemAddSize(),
							 destination, (UInt16)chunk, timeout) != HAL_OK) {
			return 0;
		}

		memAddress += chunk;
		destination += chunk;
		length -= chunk;
	}

	return 1;
}

UInt8 StorageDriver::Write(UInt32 memAddress, const UInt8 *source, UInt32 length)
{
	if (!ready || source == NULL || length == 0) return 0;
	if (!InRange(memAddress, length)) return 0;

	while (length > 0) {
		UInt32 chunk = pageSize - (memAddress % pageSize);
		if (chunk > length) chunk = length;

		UInt16 devAddress = DeviceAddressFor(memAddress);
		if (HAL_I2C_Mem_Write(hi2c, devAddress,
							  (UInt16)(memAddress % BankSize()), MemAddSize(),
							  (UInt8 *)source, (UInt16)chunk, timeout) != HAL_OK) {
			return 0;
		}

		if (!WaitReady(devAddress)) return 0;

		memAddress += chunk;
		source += chunk;
		length -= chunk;
	}

	return 1;
}

UInt8 StorageDriver::WaitReady(UInt16 devAddress)
{
	UInt32 start = HAL_GetTick();
	do {
		if (HAL_I2C_IsDeviceReady(hi2c, devAddress, 1, timeout) == HAL_OK) {
			return 1;
		}
	} while ((HAL_GetTick() - start) < timeout);

	return 0;
}
