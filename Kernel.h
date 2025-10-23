#pragma once

struct IO_STATUS_BLOCK {
	union {
		NTSTATUS Status;
		PVOID Pointer;
	};
	ULONG_PTR Information;
};

using PIO_STATUS_BLOCK = IO_STATUS_BLOCK*;
using PIO_APC_ROUTINE = void(NTAPI*)(PVOID, PIO_STATUS_BLOCK, UINT32);

extern "C" __int64 DirectDeviceControl(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, UINT32 IoControlCode, PVOID InputBuffer, UINT32 InputBufferLength, PVOID OutputBuffer, UINT32 OutputBufferLength);

namespace Kernel {
	extern ULONG64	g_DTB;
	extern UINT32	g_processId;
	extern NTSTATUS g_lastSatus;
	extern void*	g_kernelHandle;

	bool ConnectToKernel(const std::string& driverPath, const std::string& serviceName);
	const UINT32 GetProcessPID(const std::string& processName);
	const ULONG64 GetProcessPEB();
	const ULONG64 GetProcessCR3();
	const ULONG64 GetProcessBaseAddress();

	bool ReadMemory(const ULONG64 address, void* buffer, const SIZE_T size);
	bool WriteMemory(const ULONG64 address, void* buffer, const SIZE_T size);

	template <typename T>
	inline bool Write(const ULONG64 address, T value) {
		return WriteMemory(address, &value, sizeof(T));
	}

	template <typename T>
	inline T Read(const ULONG64 address) {
		T buffer { };
		ReadMemory(address, &buffer, sizeof(T));
		return buffer;
	}

	inline bool IsValidPointer(const ULONG64 address) {
		return !(
				address <= 0x400000
				|| address == 0xCCCCCCCCCCCCCCCC
				|| reinterpret_cast<void*>(address) == nullptr
				|| address > 0x7FFFFFFFFFFFFFFF
			);
	}
}