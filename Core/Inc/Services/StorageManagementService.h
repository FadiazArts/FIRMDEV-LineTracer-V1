/*
 * StorageManagementService.h
 *
 *  Created on: Dec 4, 2026
 *      Author: fadiazartamaulana
 */

#ifndef INC_SERVICES_STORAGEMANAGEMENTSERVICE_H_
#define INC_SERVICES_STORAGEMANAGEMENTSERVICE_H_

#include <cmsis_os.h>
#include <Helper/Typedef.h>
#include <StorageDriver.h>
#include <BuzzerDriver.h>
#include <RobotModel.h>

class StorageManagementService {
public:
	static constexpr UInt8 MaxTones        = 10;
	static constexpr UInt8 MaxPayloadBytes = 32;
	static constexpr UInt8 FileVersion     = 1;
	static constexpr UInt8 Magic0          = 'T';
	static constexpr UInt8 Magic1          = 'N';
	static constexpr UInt8 FileHeaderSize  = 4;
	static constexpr UInt8 EntrySize       = 4;

	static constexpr UInt32 ConfigAddress  = 0x1000;
	static constexpr UInt32 PidAddress     = 0x1100;
	static constexpr UInt32 MaskAddress    = 0x1200;
	static constexpr UInt32 ProgramBase    = 0x2000;
	static constexpr UInt32 ProgramStride  = 0x400;
	static constexpr UInt8  RecordVersion  = 1;
	static constexpr UInt8  RecordHeader   = 8;
	static constexpr UInt8  ChunkSize      = 64;

	enum MountStatus : UInt8 {
		MountOk = 0,
		MountNoDevice,
		MountUnformatted
	};

	enum ResetScope : UInt8 {
		ResetConfig = 1,
		ResetPid,
		ResetPrograms,
		ResetAll
	};

	StorageManagementService(StorageDriver &storage);

	void Init();

	UInt8 LoadInto(BuzzerDriver &buzzer);
	UInt8 GetToneCount() const { return toneCount; }

	MountStatus Mount(SystemConfig &config, PidTable &pid, SensorMaskTable &masks);
	UInt8 FactoryReset(UInt8 scope, SystemConfig &config, PidTable &pid, SensorMaskTable &masks);

	static void DefaultConfig(SystemConfig &config);
	static void DefaultPidTable(PidTable &pid);
	static void DefaultMaskTable(SensorMaskTable &masks);
	static void DefaultProgramHeader(ProgramHeader &header);

	UInt8 SaveConfig(const SystemConfig &config);
	UInt8 SavePidTable(const PidTable &pid);
	UInt8 SaveMaskTable(const SensorMaskTable &masks);

	UInt8 LoadProgramHeader(UInt8 program, ProgramHeader &header);
	UInt8 SaveProgramHeader(UInt8 program, const ProgramHeader &header);
	UInt8 LoadStep(UInt8 program, UInt8 index, PlanStep &step);
	UInt8 SaveStep(UInt8 program, UInt8 index, const PlanStep &step);
	UInt8 LoadProgram(UInt8 program, ProgramImage &image);

	UInt8 CopyProgram(UInt8 source, UInt8 destination);
	UInt8 InvertProgram(UInt8 program);
	UInt8 ClearProgram(UInt8 program);
	UInt8 InsertStep(UInt8 program, UInt8 index);
	UInt8 DeleteStep(UInt8 program, UInt8 index);
	UInt8 CopyStep(UInt8 program, UInt8 from, UInt8 to);

private:
	enum RecordStatus : UInt8 { RecordOk = 0, RecordInvalid, RecordIoError };

	class Lock {
	public:
		explicit Lock(osMutexId id) : id(id) { if (id) osMutexWait(id, osWaitForever); }
		~Lock() { if (id) osMutexRelease(id); }
	private:
		osMutexId id;
	};

	StorageDriver &storage;

	osMutexId mutex;
	osStaticMutexDef_t mutexControl;

	UInt8 data[ChunkSize];
	UInt8 compare[ChunkSize];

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
	UInt8 ReadTone(UInt8 index, UInt8 count, const ToneHeader &header);

	RecordStatus LoadRecord(UInt32 address, UInt8 tag, void *payload, UInt8 length);
	UInt8 SaveRecord(UInt32 address, UInt8 tag, const void *payload, UInt8 length);
	UInt8 Update(UInt32 address, const UInt8 *source, UInt32 length);
	UInt8 Move(UInt32 source, UInt32 destination, UInt32 length);
	UInt8 ClearProgramUnlocked(UInt8 program);

	static UInt16 Crc16(const UInt8 *bytes, UInt32 length);
	static UInt32 ProgramAddress(UInt8 program);
	static UInt32 StepAddress(UInt8 program, UInt8 index);
	static UInt8 ValidProgram(UInt8 program) { return program < Robot::ProgramCount; }
	static UInt8 ValidIndex(UInt8 index) { return index >= 1 && index <= Robot::StepCount; }
};

#endif
