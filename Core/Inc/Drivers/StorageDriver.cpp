/*
 * EEPROM_Driver.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <StorageDriver.h>
#include <FreeRTOS.h>
#include <task.h>

StorageDriver::StorageDriver(I2C_HandleTypeDef *hi2c,
							  UInt16 deviceAddress,
							  UInt8 addressSize,
							  UInt32 pageSize,
							  UInt32 timeout) :
		hi2c(hi2c),
		deviceAddress(deviceAddress),
		addressSize(addressSize),
		pageSize(pageSize == 0 ? 1 : pageSize),
		timeout(timeout),
		ready(hi2c != NULL)
{
}

UInt8 StorageDriver::WriteAddress(UInt8 *buffer, UInt16 memAddress) const
{
	if (addressSize == Address8Bit) {
		buffer[0] = (UInt8)(memAddress & 0xFF);
		return 1;
	}

	buffer[0] = (UInt8)((memAddress >> 8) & 0xFF);
	buffer[1] = (UInt8)(memAddress & 0xFF);
	return 2;
}

UInt8 StorageDriver::Read(UInt16 memAddress, UInt8 *destination, UInt32 length)
{
	if (!ready || destination == NULL || length == 0) return 0;

	UInt8 header[2];
	UInt8 headerLength = WriteAddress(header, memAddress);

	if (HAL_I2C_Master_Transmit(hi2c, (UInt16)(deviceAddress << 1),
								header, headerLength, timeout) != HAL_OK) {
		return 0;
	}

	if (HAL_I2C_Master_Receive(hi2c, (UInt16)((deviceAddress << 1) | 0x01),
							   destination, (UInt16)length, timeout) != HAL_OK) {
		return 0;
	}

	return 1;
}

UInt8 StorageDriver::Write(UInt16 memAddress, const UInt8 *source, UInt32 length)
{
	if (!ready || source == NULL || length == 0) return 0;

	while (length > 0) {
		UInt16 pageOffset = memAddress % pageSize;
		UInt32 chunk = pageSize - pageOffset;
		if (chunk > length) chunk = length;

		if (!WritePage(memAddress, source, chunk)) return 0;
		if (!WaitReady()) return 0;

		memAddress = (UInt16)(memAddress + chunk);
		source += chunk;
		length -= chunk;
	}

	return 1;
}

UInt8 StorageDriver::WritePage(UInt16 memAddress, const UInt8 *source, UInt32 length)
{
	UInt8 buffer[2 + 32];
	UInt8 headerLength = WriteAddress(buffer, memAddress);

	if (length > sizeof(buffer) - 2) return 0;

	for (UInt32 i = 0; i < length; i++) {
		buffer[headerLength + i] = source[i];
	}

	return (HAL_I2C_Master_Transmit(hi2c, (UInt16)(deviceAddress << 1),
									buffer, (UInt16)(headerLength + length), timeout) == HAL_OK);
}

UInt8 StorageDriver::WaitReady()
{
	UInt32 start = (UInt32)xTaskGetTickCount();
	while (((UInt32)xTaskGetTickCount() - start) < timeout) {
		if (HAL_I2C_IsDeviceReady(hi2c, (UInt16)(deviceAddress << 1), 1, timeout) == HAL_OK) {
			return 1;
		}
	}

	return 0;
}
