/*
 * StorageManagement.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <StorageManagementService.h>

StorageManagementService::StorageManagementService(StorageDriver &storage) :
		storage(storage),
		toneCount(0)
{
}

UInt8 StorageManagementService::LoadInto(BuzzerDriver &buzzer)
{
	ToneHeader headers[MaxTones];

	UInt8 count = ReadHeader(headers);
	if (count == 0) return 0;

	UInt8 loaded = 0;
	for (UInt8 i = 0; i < count; i++) {
		if (!ReadTone(i, headers[i])) continue;
		if (buzzer.AddTone(tone[i]) >= BuzzerDriver::MaxToneRegistry) break;
		loaded++;
	}

	toneCount = loaded;
	return loaded;
}

UInt8 StorageManagementService::ReadHeader(ToneHeader *headers)
{
	UInt8 file[4];
	if (!storage.Read(0, file, sizeof(file))) {
		toneCount = 0;
		return 0;
	}

	if (file[0] != Magic0 || file[1] != Magic1 || file[2] != FileVersion) {
		toneCount = 0;
		return 0;
	}

	UInt8 count = file[3];
	if (count > MaxTones) count = MaxTones;

	for (UInt8 i = 0; i < count; i++) {
		UInt8 raw[4];
		if (!storage.Read((UInt16)(4 + i * 4), raw, sizeof(raw))) {
			toneCount = 0;
			return 0;
		}

		headers[i].address  = (UInt16)(raw[0] | (raw[1] << 8));
		headers[i].length   = raw[2];
		headers[i].reserved = raw[3];
	}

	toneCount = count;
	return count;
}

UInt8 StorageManagementService::ReadTone(UInt8 index, const ToneHeader &header)
{
	if (header.length == 0 || header.length > MaxPayloadBytes) return 0;

	UInt8 blob[MaxPayloadBytes * 2];
	if (!storage.Read(header.address, blob, (UInt32)header.length * 2)) {
		return 0;
	}

	for (UInt8 i = 0; i < header.length; i++) {
		codecCache[index][i]    = blob[i];
		durationCache[index][i] = blob[header.length + i];
	}

	tone[index].codec    = codecCache[index];
	tone[index].duration = durationCache[index];
	tone[index].length   = header.length;
	return 1;
}
