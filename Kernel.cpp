#include "global.h"

namespace Kernel {
	typedef enum _requests
	{
		invoke_start,
		invoke_base,
		invoke_read,
		invoke_write,
		invoke_success,
		invoke_unique,
		invoke_translate,
		invoke_read_kernel,
		invoke_cr3,
		invoke_peb,
		invoke_protect_virtual

	}requests, * prequests;

	typedef struct _read_invoke {
		uint32_t pid;
		uintptr_t address;
		uintptr_t dtb;
		void* buffer;
		size_t size;
	} read_invoke, * pread_invoke;

	typedef struct _write_invoke {
		uint32_t pid;
		uintptr_t address;
		void* buffer;
		size_t size;
	} write_invoke, * pwrite_invoke;

	typedef struct _base_invoke {
		uint32_t pid;
		uintptr_t handle;
		const char* name;
		size_t size;
	} base_invoke, * pbase_invoke;

	typedef struct _allocate_invoke {
		uintptr_t address;
		SIZE_T dwSize;
		DWORD flAllocationType;
	} allocate_invoke, * palloc_invoke;

	typedef struct _read_kernel_invoke {
		uintptr_t address;
		void* buffer;
		size_t size;
		uint32_t memory_type;
	} read_kernel_invoke, * pread_kernel_invoke;

	typedef struct _translate_invoke {
		uintptr_t virtual_address;
		uintptr_t directory_base;
		void* physical_address;
	} translate_invoke, * ptranslate_invoke;

	typedef struct _dtb_invoke {
		uint32_t pid;
		uintptr_t dtb;
	} dtb_invoke, * pdtb_invoke;

	typedef struct _invoke_peb
	{
		uint32_t pid;
		uintptr_t peb;
	}pidinvoke_peb, * pinvoke_peb;

	typedef struct _invoke_data
	{
		uint32_t unique;
		requests code;
		void* data;
	}invoke_data, * pinvoke_data;

	ULONG64		g_DTB = 0;
	UINT32		g_processId = 0;
	NTSTATUS	g_lastSatus = 0;
	void*		g_kernelHandle = nullptr;

	bool SendToKernel(void* data, requests code) {
		if (!data || !code)
			return false;
		IO_STATUS_BLOCK block;
		invoke_data request { 0 };
		request.unique = requests::invoke_unique;
		request.data = data;
		request.code = code;
		auto result = DirectDeviceControl(g_kernelHandle, nullptr, nullptr, nullptr, &block, 0, &request, sizeof(request), &request, sizeof(request));
		return result;
	}

	bool ConnectToKernel(const std::string& driverPath, const std::string& serviceName) {

		Logger.log(("Attempting to load or connect to existing kernel interface"));
		g_kernelHandle = CreateFileA(
			("\\\\.\\{StarTechRepair}"),
			GENERIC_READ | GENERIC_WRITE, 
			FILE_SHARE_READ | FILE_SHARE_WRITE, 
			NULL, 
			OPEN_EXISTING, 
			0x00000080,
			NULL
		);

		if (g_kernelHandle != INVALID_HANDLE_VALUE) {
			Logger.log(("Successfully reconnected to existing driver using backup name!"));
			return true;
		}

		Logger.log(("Attempting to load driver..."));
		const auto loadResult = DSE::LoadDriver(driverPath, serviceName);
		if (loadResult < 0 && loadResult != -1073741771) { // STATUS_OBJECT_NAME_COLLISION
			Logger.log(LogLevel::ERROR, ("Failed to load driver - contact Echo. Error: {:#x}"), loadResult);
			return false;
		}
		Logger.log(("Driver loaded successfully or was already running."));

		Logger.log(("Attempting to connect to kernel interface..."));

		g_kernelHandle = CreateFileA(
			("\\\\.\\{StarTechRepair}"),
			GENERIC_READ | GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE,
			0,
			3,
			0x00000080,
			0
		);

		if (!g_kernelHandle || g_kernelHandle == INVALID_HANDLE_VALUE) {
				return false;
		}

		return true;
	}

	const UINT32 GetProcessPID(const std::string& processName) {
			PROCESSENTRY32 processEntry32 {
				.dwSize = sizeof(processEntry32)
			};

			HANDLE snapshotHandleRaw = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
			if (snapshotHandleRaw == INVALID_HANDLE_VALUE) {
				return 0;
			}
			unique_handle snapshotHandle(snapshotHandleRaw);

			UINT32 targetPID = 0;
			if (Process32First(snapshotHandle.get(), &processEntry32)) {
				do {
					if (_stricmp(processEntry32.szExeFile, processName.c_str()) == 0) {
						targetPID = processEntry32.th32ProcessID;
						break;
					}
				} while (Process32Next(snapshotHandle.get(), &processEntry32));
			}

			return targetPID;
	}

	const ULONG64 GetProcessPEB() {
		pidinvoke_peb data { 0 };
		data.pid = g_processId;
		data.peb = 0;
		auto result = SendToKernel(&data, invoke_peb);
		return data.peb;
	}

	const ULONG64 GetProcessCR3() {
		dtb_invoke data { 0 };
		data.pid = g_processId;
		data.dtb = 0;
		auto result = SendToKernel(&data, invoke_cr3);
		return data.dtb;
	}

	const ULONG64 GetProcessBaseAddress() {
		base_invoke data { 0 };
		data.pid = g_processId;
		data.handle = 0;
		data.name = nullptr;
		SendToKernel(&data, invoke_base);
		return data.handle;
	}

	bool ReadMemory(const ULONG64 address, void* buffer, const SIZE_T size) {
		read_invoke data { 0 };
		data.pid = g_processId;
		data.dtb = g_DTB;
		data.address = address;
		data.buffer = buffer;
		data.size = size;

		auto result = SendToKernel(&data, invoke_read);
		return result;
	}

	bool WriteMemory(const ULONG64 address, void* buffer, const SIZE_T size) {
		write_invoke data { 0 };
		data.pid = g_processId;
		data.address = address;
		data.buffer = buffer;
		data.size = size;
		auto result = SendToKernel(&data, invoke_write);
		return result;
	}
}
