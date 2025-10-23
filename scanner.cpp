#include "scanner.h"

namespace Scanner
{
    static std::vector<std::optional<uint8_t>> ParseIDASignature(const char* sig) {
        std::vector<std::optional<uint8_t>> bytes;
        std::stringstream ss(sig);

        while (!ss.eof()) {
            std::string byteString;
            ss >> byteString;

            if (byteString == "?" || byteString == "??") {
                bytes.push_back(std::nullopt);
                continue;
            }

            if (byteString.length() != 2) {
                throw std::runtime_error("Invalid byte: " + byteString);
            }

            char* end;
            long value = strtol(byteString.c_str(), &end, 16);

            if (*end != '\0') {
                throw std::runtime_error("Invalid byte: " + byteString);
            }

            bytes.push_back(static_cast<uint8_t>(value));
        }

        return bytes;
    }


    Pattern::Pattern(const std::string& module) : m_module(module.c_str()), m_moduleName(module), m_result(0, (ULONG64)0)
    {
        m_moduleHandle = LoadLibraryA(m_moduleName.c_str());

        if (m_moduleHandle == nullptr) {
            throw std::runtime_error("Could not find module: " + m_moduleName);
        }

        MODULEINFO mi = { 0 };

        if (!GetModuleInformation(GetCurrentProcess(), m_moduleHandle, &mi, sizeof(mi))) {
            throw std::runtime_error("Could not get module information");
        }
        m_moduleSize = mi.SizeOfImage;
    }

    Pattern::~Pattern() {
        if (m_moduleHandle) {
            FreeLibrary(m_moduleHandle);
        }
    }

    Pattern& Pattern::ScanNow(const char* sig_name, const char* ida_sig, const char* section_name) {
        auto signature = ParseIDASignature(ida_sig);

        ULONG64 baseAddress = reinterpret_cast<ULONG64>(m_moduleHandle);

        size_t sigSize = signature.size();
        ULONG64 endAddress = baseAddress + m_moduleSize - sigSize;

        std::array<int, 256> badChar;
        for (int i = 0; i < 256; ++i) {
            badChar[i] = sigSize;
        }
        for (int i = 0; i < sigSize - 1; ++i) {
            if (signature[i].has_value()) {
                badChar[signature[i].value()] = sigSize - i - 1;
            } else {
                for (int j = 0; j < 256; ++j) {
                    badChar[j] = min(badChar[j], sigSize - i - 1);
                }
            }
        }

        ULONG64 i = 0;
        if (section_name == nullptr) {
            i = baseAddress + sigSize - 1;
        } else {
            PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)baseAddress;
            PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((LPBYTE)baseAddress + dosHeader->e_lfanew);
            PIMAGE_SECTION_HEADER sectionHeader = IMAGE_FIRST_SECTION(ntHeaders);

            LPVOID lpFoundAddress = NULL;

            for (WORD j = 0; j < ntHeaders->FileHeader.NumberOfSections; j++) {
                if (strcmp((CHAR*)sectionHeader[j].Name, section_name) == 0) {
                    lpFoundAddress = (LPVOID)((LPBYTE)baseAddress + sectionHeader[j].VirtualAddress);
                    i = (ULONG64)lpFoundAddress + sigSize - 1;

                    SIZE_T dwSectionSize = sectionHeader[j].Misc.VirtualSize;
                    endAddress = (ULONG64)lpFoundAddress + dwSectionSize - sigSize;
                    break;
                }
            }

            if (lpFoundAddress == NULL) {
                throw std::runtime_error(std::string("Section ") + section_name + " not found!");
            }
        }

        while (i < endAddress) {
            int j = sigSize - 1;
            while (j >= 0) {
                if (signature[j].has_value() && signature[j].value() != *reinterpret_cast<uint8_t*>(i - sigSize + j + 1))
                    break;

                --j;
            }
            if (j < 0) {
                m_result = Handle(i - sigSize + 1, (ULONG64)m_moduleHandle);
                return *this;
            }
            i += max(badChar[*reinterpret_cast<uint8_t*>(i)], static_cast<int>(sigSize - j - 1));
        }

        m_result = Handle(0, (ULONG64)m_moduleHandle);
        return *this;
    }

    Handle Pattern::GetResult() {
        return m_result;
    }
}