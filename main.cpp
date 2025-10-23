#include "global.h"

int __fastcall main(void) {
	const auto readyForUIAccess = Render::PrepareForUIAccess();
	if (readyForUIAccess != ERROR_SUCCESS) {
		Logger.log(
			LogLevel::ERROR, 
			("Could not assign UI access token - ensure you are running as administrator! Status: {:#x}"),
			readyForUIAccess
		);

		std::getchar();
		return EXIT_FAILURE;
	}

	timeBeginPeriod(1);

	const auto connectResult = Kernel::ConnectToKernel(
		("C:\\Users\\EchoL\\Desktop\\Development\\Call of Duty External\\Simple External\\COD Simple Xbox\\bin\\x64\\Usermode\\AMD_CC_x64.sys"),
		("AMD_RyzenMaster_ClockControl64")
	);

	if (!connectResult) {
		Logger.log(
			LogLevel::ERROR,
			("Could not connect to kernel interface contact Echo! Status: {:#x}"),
			readyForUIAccess
		); 
		
		std::getchar();
		return EXIT_FAILURE;
	} Logger.log(("Connected to kernel interface successfully!"));

	Kernel::g_processId = Kernel::GetProcessPID(("cod.exe"));
	if (!Kernel::g_processId) {
		Logger.log(("Please start Call Of Duty (waiting)..."));

		while (!Kernel::g_processId) {
			Kernel::g_processId = Kernel::GetProcessPID(("cod.exe"));
			Sleep(1000);
		}
	}

	Logger.log(("Testing kernel interface..."));
	globals::g_baseAddress = Kernel::GetProcessBaseAddress();
	if (!globals::g_baseAddress) {
		Logger.log(
			LogLevel::ERROR,
			("Getting base address [FAIL]! Last Status: {:#x}"),
			Kernel::g_lastSatus
		);

		std::getchar();
		return EXIT_FAILURE;
	}  Logger.log(("Got base address {:#x} [PASS]!"), globals::g_baseAddress);

	globals::g_peb = Kernel::GetProcessPEB();
	if (!globals::g_peb) {
		Logger.log(
			LogLevel::ERROR,
			("Getting process environment block (PEB) [FAIL]! Last Status: {:#x}"),
			Kernel::g_lastSatus
		);

		std::getchar();
		return EXIT_FAILURE;
	} Logger.log(("Got process environment block (PEB) {:#x} [PASS]!"), globals::g_peb);

	Kernel::g_DTB = Kernel::GetProcessCR3();
	if (!Kernel::g_DTB) {
		Logger.log(
			LogLevel::ERROR,
			("Getting process page mapping level 4 (PML4/CR3) [FAIL]! Last Status: {:#x}"),
			Kernel::g_lastSatus
		);

		std::getchar();
		return EXIT_FAILURE;
	} Logger.log(("Fixed process page mapping level 4 (PML4/CR3) {:#x} [PASS]!"), Kernel::g_DTB);

	Cache::Start();

	Render::Setup();
	Render::MainLoop();

	Cache::Stop();

	timeEndPeriod(1); 

	return 0;
}