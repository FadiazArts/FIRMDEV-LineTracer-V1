/*
 * StorageManagementService.cpp
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#include <StorageManagementService.h>
#include <string.h>

namespace {
	const UInt8 TagConfig = 'C';
	const UInt8 TagPid    = 'P';
	const UInt8 TagMask   = 'M';

	const UInt16 SensorPresets[11] = {
		0x00C0,
		0x41E0,
		0x6000,
		0x7000,
		0x7800,
		0x4001,
		0x4003,
		0x4007,
		0x01E0,
		0x0780,
		0x0078
	};
}

StorageManagementService::StorageManagementService(StorageDriver &storage) :
		storage(storage),
		mutex(NULL),
		toneCount(0)
{
	memset(&mutexControl, 0, sizeof(mutexControl));
}

void StorageManagementService::Init()
{
	if (mutex != NULL) return;

	osMutexDef_t def;
	def.dummy = 0;
	def.controlblock = &mutexControl;
	mutex = osMutexCreate(&def);
}

UInt8 StorageManagementService::LoadInto(BuzzerDriver &buzzer)
{
	Lock lock(mutex);
	ToneHeader headers[MaxTones];

	UInt8 count = ReadHeader(headers);
	if (count == 0) return 0;

	UInt8 loaded = 0;
	for (UInt8 i = 0; i < count; i++) {
		if (!ReadTone(i, count, headers[i])) continue;
		if (buzzer.AddTone(tone[i]) >= BuzzerDriver::MaxToneRegistry) break;
		loaded++;
	}

	toneCount = loaded;
	return loaded;
}

UInt8 StorageManagementService::ReadHeader(ToneHeader *headers)
{
	toneCount = 0;

	UInt8 file[FileHeaderSize];
	if (!storage.Read(0, file, sizeof(file))) return 0;

	if (file[0] != Magic0 || file[1] != Magic1 || file[2] != FileVersion) return 0;

	UInt8 count = file[3];
	if (count > MaxTones) count = MaxTones;
	if (count == 0) return 0;

	UInt8 raw[MaxTones * EntrySize];
	if (!storage.Read(FileHeaderSize, raw, (UInt32)count * EntrySize)) return 0;

	for (UInt8 i = 0; i < count; i++) {
		const UInt8 *entry = &raw[i * EntrySize];
		headers[i].address  = (UInt16)(entry[0] | (entry[1] << 8));
		headers[i].length   = entry[2];
		headers[i].reserved = entry[3];
	}

	toneCount = count;
	return count;
}

UInt8 StorageManagementService::ReadTone(UInt8 index, UInt8 count, const ToneHeader &header)
{
	if (header.length == 0 || header.length > MaxPayloadBytes) return 0;

	UInt32 tableEnd = FileHeaderSize + (UInt32)count * EntrySize;
	UInt32 payloadSize = (UInt32)header.length * 2;
	if (header.address < tableEnd) return 0;
	if ((UInt32)header.address + payloadSize > ConfigAddress) return 0;

	UInt8 blob[MaxPayloadBytes * 2];
	if (!storage.Read(header.address, blob, payloadSize)) {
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

void StorageManagementService::DefaultConfig(SystemConfig &c)
{
	memset(&c, 0, sizeof(c));
	c.progSel      = 0;
	c.scanSpeed    = 40;
	c.prescT       = 20;
	c.prescD       = 10;
	c.motorOffsetL = 100;
	c.motorOffsetR = 100;
	c.vbatComp     = 13;
	c.runDelay     = 20;
	c.timeout      = 5;
	c.brakeTime    = 35;
	c.useAtc       = 1;
	c.atcDeltaMin  = 400;
	c.atcThresDiv  = 180;
	c.calLo        = 1023;
	c.calHi        = 0;
}

void StorageManagementService::DefaultPidTable(PidTable &pid)
{
	memset(&pid, 0, sizeof(pid));

	pid.scan.kp = 10;
	pid.scan.kd = 20;
	pid.scan.mode = PidReduction;

	pid.set[0].kp = 3;
	pid.set[0].kd = 10;
	pid.set[0].mode = PidReduction;

	UInt8 kp = 17, kd = 30;
	for (UInt8 i = 1; i < 5; i++) {
		pid.set[i].kp = kp;
		pid.set[i].kd = kd;
		pid.set[i].mode = PidReduction;
		kp = (UInt8)(kp + 3);
		kd = (UInt8)(kd + 5);
	}

	kp = 15;
	kd = 80;
	for (UInt8 i = 5; i < Robot::PidSetCount; i++) {
		pid.set[i].kp = kp;
		pid.set[i].kd = kd;
		pid.set[i].mode = PidDifferential;
		kp = (UInt8)(kp + 2);
		kd = (UInt8)(kd + 20);
	}
}

void StorageManagementService::DefaultMaskTable(SensorMaskTable &masks)
{
	memset(&masks, 0, sizeof(masks));
	for (UInt8 i = 0; i < 11; i++) {
		masks.mask[i + 1] = SensorPresets[i];
	}
}

void StorageManagementService::DefaultProgramHeader(ProgramHeader &header)
{
	memset(&header, 0, sizeof(header));
	header.startSpeed = 55;
}

UInt16 StorageManagementService::Crc16(const UInt8 *bytes, UInt32 length)
{
	UInt16 crc = 0xFFFF;
	for (UInt32 i = 0; i < length; i++) {
		crc = (UInt16)(crc ^ ((UInt16)bytes[i] << 8));
		for (UInt8 b = 0; b < 8; b++) {
			crc = (crc & 0x8000) ? (UInt16)((crc << 1) ^ 0x1021) : (UInt16)(crc << 1);
		}
	}
	return crc;
}

StorageManagementService::RecordStatus StorageManagementService::LoadRecord(UInt32 address, UInt8 tag,
																			void *payload, UInt8 length)
{
	UInt8 buffer[RecordHeader + ChunkSize];
	if (length > ChunkSize) return RecordInvalid;

	if (!storage.Read(address, buffer, (UInt32)RecordHeader + length)) return RecordIoError;

	if (buffer[0] != 'G' || buffer[1] != tag || buffer[2] != RecordVersion || buffer[3] != length) {
		return RecordInvalid;
	}

	UInt16 crc = (UInt16)(buffer[4] | (buffer[5] << 8));
	if (crc != Crc16(&buffer[RecordHeader], length)) return RecordInvalid;

	memcpy(payload, &buffer[RecordHeader], length);
	return RecordOk;
}

UInt8 StorageManagementService::SaveRecord(UInt32 address, UInt8 tag, const void *payload, UInt8 length)
{
	UInt8 buffer[RecordHeader + ChunkSize];
	if (length > ChunkSize) return 0;

	UInt16 crc = Crc16((const UInt8 *)payload, length);
	buffer[0] = 'G';
	buffer[1] = tag;
	buffer[2] = RecordVersion;
	buffer[3] = length;
	buffer[4] = (UInt8)(crc & 0xFF);
	buffer[5] = (UInt8)(crc >> 8);
	buffer[6] = 0;
	buffer[7] = 0;
	memcpy(&buffer[RecordHeader], payload, length);

	return Update(address, buffer, (UInt32)RecordHeader + length);
}

UInt8 StorageManagementService::Update(UInt32 address, const UInt8 *source, UInt32 length)
{
	while (length > 0) {
		UInt32 chunk = ChunkSize - (address % ChunkSize);
		if (chunk > length) chunk = length;

		if (!storage.Read(address, compare, chunk)) return 0;
		if (memcmp(compare, source, chunk) != 0) {
			if (!storage.Write(address, source, chunk)) return 0;
		}

		address += chunk;
		source += chunk;
		length -= chunk;
	}
	return 1;
}

UInt8 StorageManagementService::Move(UInt32 source, UInt32 destination, UInt32 length)
{
	if (length == 0 || source == destination) return 1;

	if (destination > source) {
		while (length > 0) {
			UInt32 chunk = (length > ChunkSize) ? ChunkSize : length;
			length -= chunk;
			if (!storage.Read(source + length, data, chunk)) return 0;
			if (!Update(destination + length, data, chunk)) return 0;
		}
	} else {
		UInt32 offset = 0;
		while (offset < length) {
			UInt32 chunk = length - offset;
			if (chunk > ChunkSize) chunk = ChunkSize;
			if (!storage.Read(source + offset, data, chunk)) return 0;
			if (!Update(destination + offset, data, chunk)) return 0;
			offset += chunk;
		}
	}
	return 1;
}

UInt32 StorageManagementService::ProgramAddress(UInt8 program)
{
	return ProgramBase + (UInt32)program * ProgramStride;
}

UInt32 StorageManagementService::StepAddress(UInt8 program, UInt8 index)
{
	return ProgramAddress(program) + sizeof(ProgramHeader) + (UInt32)(index - 1) * sizeof(PlanStep);
}

StorageManagementService::MountStatus StorageManagementService::Mount(SystemConfig &config,
																	   PidTable &pid,
																	   SensorMaskTable &masks)
{
	Lock lock(mutex);

	RecordStatus c = LoadRecord(ConfigAddress, TagConfig, &config, sizeof(config));
	if (c == RecordIoError) {
		DefaultConfig(config);
		DefaultPidTable(pid);
		DefaultMaskTable(masks);
		return MountNoDevice;
	}

	RecordStatus p = LoadRecord(PidAddress, TagPid, &pid, sizeof(pid));
	RecordStatus m = LoadRecord(MaskAddress, TagMask, &masks, sizeof(masks));

	if (c != RecordOk) DefaultConfig(config);
	if (p != RecordOk) DefaultPidTable(pid);
	if (m != RecordOk) DefaultMaskTable(masks);

	if (c != RecordOk || p != RecordOk || m != RecordOk || !config.programsFormatted) {
		return MountUnformatted;
	}

	if (config.progSel >= Robot::ProgramCount) config.progSel = 0;
	return MountOk;
}

UInt8 StorageManagementService::FactoryReset(UInt8 scope, SystemConfig &config,
											  PidTable &pid, SensorMaskTable &masks)
{
	Lock lock(mutex);
	UInt8 ok = 1;

	if (scope == ResetConfig || scope == ResetAll) {
		UInt8 formatted = config.programsFormatted;
		DefaultConfig(config);
		config.programsFormatted = formatted;

		PidTable defaults;
		DefaultPidTable(defaults);
		pid.scan = defaults.scan;
	}

	if (scope == ResetPid || scope == ResetAll) {
		PidTable defaults;
		DefaultPidTable(defaults);
		for (UInt8 i = 0; i < Robot::PidSetCount; i++) pid.set[i] = defaults.set[i];
	}

	if (scope == ResetPrograms || scope == ResetAll) {
		DefaultMaskTable(masks);
		ok &= SaveRecord(MaskAddress, TagMask, &masks, sizeof(masks));
		for (UInt8 p = 0; p < Robot::ProgramCount && ok; p++) {
			ok &= ClearProgramUnlocked(p);
		}
		config.progSel = 0;
		if (ok) config.programsFormatted = 1;
	}

	ok &= SaveRecord(ConfigAddress, TagConfig, &config, sizeof(config));
	ok &= SaveRecord(PidAddress, TagPid, &pid, sizeof(pid));
	return ok;
}

UInt8 StorageManagementService::SaveConfig(const SystemConfig &config)
{
	Lock lock(mutex);
	return SaveRecord(ConfigAddress, TagConfig, &config, sizeof(config));
}

UInt8 StorageManagementService::SavePidTable(const PidTable &pid)
{
	Lock lock(mutex);
	return SaveRecord(PidAddress, TagPid, &pid, sizeof(pid));
}

UInt8 StorageManagementService::SaveMaskTable(const SensorMaskTable &masks)
{
	Lock lock(mutex);
	return SaveRecord(MaskAddress, TagMask, &masks, sizeof(masks));
}

UInt8 StorageManagementService::LoadProgramHeader(UInt8 program, ProgramHeader &header)
{
	if (!ValidProgram(program)) return 0;
	Lock lock(mutex);
	return storage.Read(ProgramAddress(program), (UInt8 *)&header, sizeof(header));
}

UInt8 StorageManagementService::SaveProgramHeader(UInt8 program, const ProgramHeader &header)
{
	if (!ValidProgram(program)) return 0;
	Lock lock(mutex);
	return Update(ProgramAddress(program), (const UInt8 *)&header, sizeof(header));
}

UInt8 StorageManagementService::LoadStep(UInt8 program, UInt8 index, PlanStep &step)
{
	if (!ValidProgram(program) || !ValidIndex(index)) return 0;
	Lock lock(mutex);
	return storage.Read(StepAddress(program, index), step.raw, sizeof(step.raw));
}

UInt8 StorageManagementService::SaveStep(UInt8 program, UInt8 index, const PlanStep &step)
{
	if (!ValidProgram(program) || !ValidIndex(index)) return 0;
	Lock lock(mutex);
	return Update(StepAddress(program, index), step.raw, sizeof(step.raw));
}

UInt8 StorageManagementService::LoadProgram(UInt8 program, ProgramImage &image)
{
	if (!ValidProgram(program)) return 0;
	Lock lock(mutex);
	return storage.Read(ProgramAddress(program), (UInt8 *)&image, sizeof(image));
}

UInt8 StorageManagementService::CopyProgram(UInt8 source, UInt8 destination)
{
	if (!ValidProgram(source) || !ValidProgram(destination)) return 0;
	if (source == destination) return 1;
	Lock lock(mutex);
	return Move(ProgramAddress(source), ProgramAddress(destination), sizeof(ProgramImage));
}

UInt8 StorageManagementService::InvertProgram(UInt8 program)
{
	if (!ValidProgram(program)) return 0;
	Lock lock(mutex);

	UInt32 address = StepAddress(program, 1);
	UInt32 remaining = (UInt32)Robot::StepCount * sizeof(PlanStep);
	while (remaining > 0) {
		UInt32 chunk = (remaining > ChunkSize) ? ChunkSize : remaining;
		if (!storage.Read(address, data, chunk)) return 0;
		for (UInt32 offset = 0; offset < chunk; offset += sizeof(PlanStep)) {
			MirrorStep(*(PlanStep *)&data[offset]);
		}
		if (!Update(address, data, chunk)) return 0;
		address += chunk;
		remaining -= chunk;
	}

	ProgramHeader header;
	if (!storage.Read(ProgramAddress(program), (UInt8 *)&header, sizeof(header))) return 0;
	header.inverted = header.inverted ? 0 : 1;
	return Update(ProgramAddress(program), (const UInt8 *)&header, sizeof(header));
}

UInt8 StorageManagementService::ClearProgram(UInt8 program)
{
	if (!ValidProgram(program)) return 0;
	Lock lock(mutex);
	return ClearProgramUnlocked(program);
}

UInt8 StorageManagementService::ClearProgramUnlocked(UInt8 program)
{
	ProgramHeader header;
	DefaultProgramHeader(header);
	if (!Update(ProgramAddress(program), (const UInt8 *)&header, sizeof(header))) return 0;

	PlanStep step = PlanStep::Default();
	for (UInt32 offset = 0; offset < ChunkSize; offset += sizeof(PlanStep)) {
		memcpy(&data[offset], step.raw, sizeof(PlanStep));
	}

	UInt32 address = StepAddress(program, 1);
	UInt32 remaining = (UInt32)Robot::StepCount * sizeof(PlanStep);
	while (remaining > 0) {
		UInt32 chunk = (remaining > ChunkSize) ? ChunkSize : remaining;
		if (!Update(address, data, chunk)) return 0;
		address += chunk;
		remaining -= chunk;
	}
	return 1;
}

UInt8 StorageManagementService::InsertStep(UInt8 program, UInt8 index)
{
	if (!ValidProgram(program) || !ValidIndex(index)) return 0;
	Lock lock(mutex);

	UInt32 count = (UInt32)(Robot::StepCount - index) * sizeof(PlanStep);
	if (!Move(StepAddress(program, index), StepAddress(program, index) + sizeof(PlanStep), count)) return 0;

	PlanStep step = PlanStep::Default();
	return Update(StepAddress(program, index), step.raw, sizeof(step.raw));
}

UInt8 StorageManagementService::DeleteStep(UInt8 program, UInt8 index)
{
	if (!ValidProgram(program) || !ValidIndex(index)) return 0;
	Lock lock(mutex);

	UInt32 count = (UInt32)(Robot::StepCount - index) * sizeof(PlanStep);
	if (!Move(StepAddress(program, index) + sizeof(PlanStep), StepAddress(program, index), count)) return 0;

	PlanStep step = PlanStep::Default();
	return Update(StepAddress(program, Robot::StepCount), step.raw, sizeof(step.raw));
}

UInt8 StorageManagementService::CopyStep(UInt8 program, UInt8 from, UInt8 to)
{
	if (!ValidProgram(program) || !ValidIndex(from) || !ValidIndex(to)) return 0;
	if (from == to) return 1;
	Lock lock(mutex);

	PlanStep step;
	if (!storage.Read(StepAddress(program, from), step.raw, sizeof(step.raw))) return 0;
	return Update(StepAddress(program, to), step.raw, sizeof(step.raw));
}
