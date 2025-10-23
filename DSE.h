#pragma once

namespace DSE {
	NTSTATUS LoadDriver(const std::string& driverPath, const std::string& serviceName);
	NTSTATUS UnloadDriver(const std::string& serviceName);
}