/*
 * StorageManagement.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_STORAGEMANAGEMENTSERVICE_H_
#define INC_SERVICES_STORAGEMANAGEMENTSERVICE_H_

#include <Helper/Typedef.h>
#include <StorageDriver.h>
#include <BuzzerDriver.h>

class StorageManagementService {
public:
	static constexpr UInt8 MaxTones        = 10;
	static constexpr UInt8 MaxPayloadBytes = 32;
	static constexpr UInt8 FileVersion     = 1;
	static constexpr UInt8 Magic0          = 'T';
	static constexpr UInt8 Magic1          = 'N';

	StorageManagementService(StorageDriver &storage);

	UInt8 LoadInto(BuzzerDriver &buzzer);
	UInt8 GetToneCount() const { return toneCount; }

private:
	StorageDriver &storage;

	Tone tone[MaxTones];
	UInt8 codecCache[MaxTones][MaxPayloadBytes];
	UInt8 durationCache[MaxTones][MaxPayloadBytes];
	UInt8 toneCount;

	struct ToneHeader {
		UInt16 address;
		UInt8 length;
		UInt8 reserved;
	};

	UInt8 ReadHeader(ToneHeader *headers);
	UInt8 ReadTone(UInt8 index, const ToneHeader &header);
};

#endif /* INC_SERVICES_STORAGEMANAGEMENTSERVICE_H_ */
