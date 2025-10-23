#include "global.h"
#include "Scanner/scanner.h"

#include "IntelDriver/intelDriver.h"
namespace IntelDriver = intel_driver;

#include <filesystem>

#pragma comment(lib, "ntdll.lib")
using NtLoadDriver_t = NTSTATUS(__fastcall*)(PUNICODE_STRING);
using NtUnloadDriver_t = NTSTATUS(__fastcall*)(PUNICODE_STRING);

EXTERN_C_START
	VOID
	NTAPI
	RtlInitAnsiString(
		PANSI_STRING DestinationString,
		const char* SourceString
	);

	NTSTATUS
	NTAPI
	RtlAnsiStringToUnicodeString(
		PUNICODE_STRING DestinationString,
		PCANSI_STRING SourceString,
		BOOLEAN AllocateDestinationString
	);

EXTERN_C_END

namespace {
	static const char* serviceKeyName = "System\\CurrentControlSet\\Services\\";

	inline bool DeleteServiceEntry(const std::string& serviceName) {
		HKEY registryHandle = nullptr;

		const auto result = RegOpenKeyA(
			HKEY_LOCAL_MACHINE, 
			serviceKeyName, 
			&registryHandle
		);

		return ERROR_SUCCESS == RegDeleteKeyA(registryHandle, serviceKeyName) && ERROR_SUCCESS == RegCloseKey(registryHandle);
	}

	inline bool CreateServiceEntry(const std::string& driverPath, const std::string& serviceName) {
		HKEY registryHandle = nullptr;
		std::string registryKey(serviceKeyName + serviceName);

		auto result = RegCreateKeyA(
			HKEY_LOCAL_MACHINE,
			registryKey.c_str(),
			&registryHandle
		);

		if (result != ERROR_SUCCESS)
			return false;

		constexpr UCHAR typeValue = 1;
		result = RegSetValueExA(
			registryHandle,
			"Type",
			NULL,
			REG_DWORD,
			&typeValue,
			4u
		);

		if (result != ERROR_SUCCESS) {
			RegCloseKey(registryHandle);
			return false;
		}

		constexpr UCHAR errorControlValue = 3;
		result = RegSetValueExA(
			registryHandle,
			"ErrorControl",
			NULL,
			REG_DWORD,
			&errorControlValue,
			4u
		);

		if (result != ERROR_SUCCESS) {
			RegCloseKey(registryHandle);
			return false;
		}

		constexpr std::uint8_t startValue = 3;
		result = RegSetValueExA(
			registryHandle,
			"Start",
			NULL,
			REG_DWORD,
			&startValue,
			4u
		);

		if (result != ERROR_SUCCESS) {
			RegCloseKey(registryHandle);
			return false;
		}

		result = RegSetValueExA(
			registryHandle,
			"ImagePath",
			NULL,
			REG_SZ,
			(UCHAR*)driverPath.c_str(),
			driverPath.size()
		);
		
		if (result != ERROR_SUCCESS) {
			RegCloseKey(registryHandle);
			return false;
		}

		return ERROR_SUCCESS == RegCloseKey(registryHandle);
	}

	inline bool EnablePrivilege(const std::wstring& privilegeName) {
		HANDLE tokenHandleRaw = nullptr;
		if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tokenHandleRaw)) {
			return false;
		}
		unique_handle tokenHandle(tokenHandleRaw);

		LUID luid { };
		if (!LookupPrivilegeValueW(nullptr, privilegeName.data(), &luid)) {
			return false;
		}

		TOKEN_PRIVILEGES tokenState { };
		tokenState.PrivilegeCount = 1;
		tokenState.Privileges[0].Luid = luid;
		tokenState.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
		if (!AdjustTokenPrivileges(tokenHandle.get(), FALSE, &tokenState, sizeof(TOKEN_PRIVILEGES), nullptr, nullptr)) {
			return false;
		}

		return true;
	}

	inline std::string GetServiceImagePath(const std::string& serviceName) {
		ULONG bytesRead = 0;
		HKEY registryHandle = nullptr;

		auto result = RegOpenKeyA(
			HKEY_LOCAL_MACHINE,
			serviceKeyName,
			&registryHandle
		);

		if (result != ERROR_SUCCESS) {
			return std::string();
		}

		std::string imagePath;
		result = RegGetValueA(
			registryHandle,
			serviceName.c_str(),
			"ImagePath",
			REG_SZ,
			NULL,
			imagePath.data(),
			&bytesRead
		);

		RegCloseKey(registryHandle);
		return imagePath;
	}

	inline NTSTATUS Load(const std::string& driverPath, const std::string& serviceName) {
		if (!EnablePrivilege(L"SeLoadDriverPrivilege")) {
			return 0xc0000061; // STATUS_PRIVILEGE_NOT_HELD
		}

		if (!CreateServiceEntry("\\??\\" + std::filesystem::absolute(std::filesystem::path(driverPath)).string(), serviceName)) {
			return 0xC0000001; // STATUS_UNSUCCESSFUL
		}

		std::string registryPath("\\Registry\\Machine\\System\\CurrentControlSet\\Services\\" + serviceName);
		static const auto paNtLoadDriver = GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtLoadDriver");
		if (!paNtLoadDriver) {
			return 0xC0000225; //  STATUS_NOT_FOUND
		}

		ANSI_STRING driverPathAnsi { };
		UNICODE_STRING driverPathUni { };

		RtlInitAnsiString(&driverPathAnsi, registryPath.c_str());
		RtlAnsiStringToUnicodeString(&driverPathUni, &driverPathAnsi, true);
		return reinterpret_cast<NtLoadDriver_t>(paNtLoadDriver)(&driverPathUni);;
	}

	inline NTSTATUS Unload(const std::string& serviceName) {
		std::string registryPath("\\Registry\\Machine\\System\\CurrentControlSet\\Services\\" + serviceName);

		static const auto paNtUnloadDriver = GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtUnloadDriver");
		if (!paNtUnloadDriver) {
			return 0xC0000225; //  STATUS_NOT_FOUND
		}

		ANSI_STRING driverPathAnsi { };
		UNICODE_STRING driverPathUni { };

		RtlInitAnsiString(&driverPathAnsi, registryPath.c_str());
		RtlAnsiStringToUnicodeString(&driverPathUni, &driverPathAnsi, true);

		const auto status = reinterpret_cast<NtUnloadDriver_t>(paNtUnloadDriver)(&driverPathUni);
		if (!(((NTSTATUS)(status)) >= 0)) {
			return status;
		}

		auto imagePath = GetServiceImagePath(serviceName);
		const std::string prefix = "\\??\\";
		if (imagePath.starts_with(prefix)) {
			imagePath = imagePath.substr(prefix.length());
		}

		try {
			DeleteServiceEntry(serviceName);
			std::filesystem::remove(imagePath);
		} catch (const std::exception& e) {

		}

		return status;
	}

	static const std::string kernelPath = "C:\\Windows\\System32\\ntoskrnl.exe";

	ULONG64 GetSeValidateImageHeaderOffset() {
		auto SeValidateImageHeaderSig = Scanner::Pattern(kernelPath.c_str())
			.ScanNow(
				"SeValidateImageHeader", 
				"48 39 35 ? ? ? ? 48 8B F9 48 89 70 F0 44 8B DE"
			).GetResult();

		auto sigPatternBegin = SeValidateImageHeaderSig.As<UCHAR*>();

		// WINDOWS 11 24H2
		if (sigPatternBegin == nullptr) {
			auto MiValidateSectionCreateSig = Scanner::Pattern(kernelPath.c_str())
				.ScanNow(
					"MiValidateSectionCreate", 
					"48 83 3D ? ? ? 00 00 0F 84 DB"
				).GetResult();

			sigPatternBegin = MiValidateSectionCreateSig.As<UCHAR*>();

			UINT ripOffset_CiValidateImageHeaderCallback = *(UINT*)(&sigPatternBegin[3]);
			constexpr UINT ripInstructionLength = 8;

			auto MiValidateSectionCreate_Callback = MiValidateSectionCreateSig.Add(
				ripOffset_CiValidateImageHeaderCallback + ripInstructionLength
			).As<ULONG64*>();

			return (ULONG64)MiValidateSectionCreate_Callback - (ULONG64)MiValidateSectionCreateSig.GetBase<ULONG64*>();
		}
		
		// Older than WINDOWS 11 24H2
		UINT ripOffset_CiValidateImageHeaderCallback = *(UINT*)(&sigPatternBegin[3]);
		constexpr UINT ripInstructionLength = 7;

		auto SeValidateImageHeaderCallback = SeValidateImageHeaderSig.Add(
			ripOffset_CiValidateImageHeaderCallback + ripInstructionLength
		).As<ULONG64*>();

		return (ULONG64)SeValidateImageHeaderCallback - (ULONG64)SeValidateImageHeaderSig.GetBase<ULONG64*>();
	}
	
	ULONG64 GetSeValidateImageDataOffset() {
		auto SeValidateImageDataSig = Scanner::Pattern(kernelPath.c_str()).ScanNow(
			"SeValidateImageData", 
			"48 8B 05 ? ? ? ? 4C 8B D1 48 85 C0 74 ?"
		).GetResult();

		auto sigPatternBegin = SeValidateImageDataSig.As<UCHAR*>();

		UINT ripOffset_SeValidateImageDataCallback = *(UINT*)(&sigPatternBegin[3]);
		constexpr UINT ripInstructionLength = 7;

		auto SeValidateImageDataCallback = SeValidateImageDataSig.Add(
			ripOffset_SeValidateImageDataCallback + ripInstructionLength
		).As<ULONG64*>();

		return (ULONG64)SeValidateImageDataCallback - (ULONG64)SeValidateImageDataSig.GetBase<ULONG64*>();
	}

	ULONG64 GetRetOffset() {
		auto retSig = Scanner::Pattern(kernelPath.c_str()).ScanNow(
			"ret", 
			"B8 01 00 00 00 C3", 
			".text"
		).GetResult();

		auto retAddress = retSig.As<ULONG64*>();
		return (ULONG64)retAddress - (ULONG64)retSig.GetBase<ULONG64*>();
	}
}

NTSTATUS DSE::LoadDriver(const std::string& driverPath, const std::string& serviceName) {
	HANDLE intelDriverHandle = IntelDriver::Load();
	if (!intelDriverHandle || intelDriverHandle == INVALID_HANDLE_VALUE) {
		Logger.log(LogLevel::ERROR, "Could not load vulnurable driver!");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	char SeValidateImageDataOriginal[8] = { 0 };
	char SeValidateImageHeaderOriginal[8] = { 0 };

	Logger.log("Searching for DSE bypass offsets...");
	
	auto SeValidateImageDataOffset = GetSeValidateImageDataOffset();
	if (!SeValidateImageDataOffset) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not find DSE bypass offset #12");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	auto SeValidateImageHeaderOffset = GetSeValidateImageHeaderOffset();
	if (!SeValidateImageHeaderOffset) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not find DSE bypass offset #1!");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	auto retOffset = GetRetOffset();
	if (!retOffset) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not find Kernel ROP gadget!");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	auto retGadget = IntelDriver::ntoskrnlAddr + retOffset;
	auto SeValidateImageData = IntelDriver::ntoskrnlAddr + SeValidateImageDataOffset;
	auto SeValidateImageHeader = IntelDriver::ntoskrnlAddr + SeValidateImageHeaderOffset;

	Logger.log("Kernel ROP gadget found @ {:p}!", (void*)retGadget);
	Logger.log("DSE Bypass address #1 found @ {:p}!", (void*)SeValidateImageData);
	Logger.log("DSE Bypass address #2 found @ {:p}!", (void*)SeValidateImageHeader);

	Logger.log("Attempting to patch DSE...");

	// store original bytes
	if (!IntelDriver::ReadMemory(intelDriverHandle, SeValidateImageData, &SeValidateImageDataOriginal, sizeof(SeValidateImageDataOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not read original bytes for address #1...");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::ReadMemory(intelDriverHandle, SeValidateImageHeader, &SeValidateImageHeaderOriginal, sizeof(SeValidateImageHeaderOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not read original bytes for address #2...");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	// patch
	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageData, &retGadget, sizeof(SeValidateImageDataOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not patch address #1...");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageHeader, &retGadget, sizeof(SeValidateImageHeaderOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not patch address #2 - you will most likley blue screen shortly, remind Echo to restore first patch!");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	// load cheat driver
	Logger.log("Patched DSE! Attempting to load main driver...");

	const auto status = Load(driverPath, serviceName);
	Logger.log("Main driver load status: {:#x}", static_cast<ULONG>(status));

	// restore patch with original bytes
	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageData, &SeValidateImageDataOriginal, sizeof(SeValidateImageDataOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not restore patch made to address #1 - you will most likley blue screen shortly, contact Echo!");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageHeader, &SeValidateImageHeaderOriginal, sizeof(SeValidateImageHeaderOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not restore patch made to address #2 - you will most likley blue screen shortly, contact Echo!");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}
	
	Logger.log("Restored DSE patch successfully!");

	if (!IntelDriver::Unload(intelDriverHandle)) {
		Logger.log(LogLevel::WARNING, "Could not unload vulnurable driver - Recommended NOT to play, contact Echo!");
	}

	return status;
}

// TODO
NTSTATUS DSE::UnloadDriver(const std::string& serviceName) {
	HANDLE intelDriverHandle = IntelDriver::Load();
	if (!intelDriverHandle || intelDriverHandle == INVALID_HANDLE_VALUE) {
		Logger.log(LogLevel::ERROR, "Could not load vulnurable driver!");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	char SeValidateImageDataOriginal[8] = { 0 };
	char SeValidateImageHeaderOriginal[8] = { 0 };

	auto SeValidateImageDataOffset = GetSeValidateImageDataOffset();
	if (!SeValidateImageDataOffset) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not find DSE bypass offset #12");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	auto SeValidateImageHeaderOffset = GetSeValidateImageHeaderOffset();
	if (!SeValidateImageHeaderOffset) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not find DSE bypass offset #1!");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	auto retOffset = GetRetOffset();
	if (!retOffset) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not find Kernel ROP gadget!");
		return 0xC0000225; // STATUS_NOT_FOUND
	}

	auto retGadget = IntelDriver::ntoskrnlAddr + retOffset;
	auto SeValidateImageData = IntelDriver::ntoskrnlAddr + SeValidateImageDataOffset;
	auto SeValidateImageHeader = IntelDriver::ntoskrnlAddr + SeValidateImageHeaderOffset;

	// store original bytes
	if (!IntelDriver::ReadMemory(intelDriverHandle, SeValidateImageData, &SeValidateImageDataOriginal, sizeof(SeValidateImageDataOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not read original bytes for address #1...");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::ReadMemory(intelDriverHandle, SeValidateImageHeader, &SeValidateImageHeaderOriginal, sizeof(SeValidateImageHeaderOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not read original bytes for address #2...");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	// patch
	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageData, &retGadget, sizeof(SeValidateImageDataOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not patch address #1...");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageHeader, &retGadget, sizeof(SeValidateImageHeaderOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not patch address #2 - you will most likley blue screen shortly, remind Echo to restore first patch!");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	const auto status = Unload(serviceName);

	// restore patch with original bytes
	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageData, &SeValidateImageDataOriginal, sizeof(SeValidateImageDataOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not restore patch made to address #1 - you will most likley blue screen shortly, contact Echo!");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::WriteToReadOnlyMemory(intelDriverHandle, SeValidateImageHeader, &SeValidateImageHeaderOriginal, sizeof(SeValidateImageHeaderOriginal))) {
		IntelDriver::Unload(intelDriverHandle);
		Logger.log(LogLevel::ERROR, "Could not restore patch made to address #2 - you will most likley blue screen shortly, contact Echo!");
		return 0xC0000001; // STATUS_UNSUCCESSFUL
	}

	if (!IntelDriver::Unload(intelDriverHandle)) {
		Logger.log(LogLevel::WARNING, "Could not unload vulnurable driver - Recommended NOT to play, contact Echo!");
	}

	return status;
}
