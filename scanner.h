#pragma once

#include <cstdint>   
#include <string>   
#include <Windows.h> 
#include <Psapi.h>
#include <vector>
#include <optional>
#include <sstream>
#include <array>

namespace Scanner {
    class Handle {
    public:
        Handle() = default;
        explicit Handle(ULONG64 address, ULONG64 moduleHandle) : m_address(address), m_moduleHandle(moduleHandle) { }

        template <typename T>
        T As() const {
            return reinterpret_cast<T>(m_address);
        }

        Handle Add(ULONG64 offset) const {
            if (m_address != 0)
            {
                return Handle(m_address + offset, m_moduleHandle);
            }

            return *this;
        }

        Handle Sub(ULONG64 offset) const {
            if (m_address != 0)
            {
                return Handle(m_address - offset, m_moduleHandle);
            }

            return *this;
        }

        Handle Rip() const {
            if (m_address != 0)
            {
                auto offset = *As<int*>();
                return Add(offset + sizeof(int));
            }

            return *this;
        }

        template <typename T>
        T GetBase() const {
            return reinterpret_cast<T>(m_moduleHandle);
        }

    private:
        ULONG64 m_address = 0;
        ULONG64 m_moduleHandle = 0;
    };


    class Module {
    public:
        Module(const char* module) : m_module(module) {
            m_moduleHandle = LoadLibraryA(m_module);
        }

        Handle GetExport(const char* func) {
            return Handle((ULONG64)GetProcAddress(m_moduleHandle, func), (ULONG64)m_moduleHandle);
        }

        HMODULE GetHandle() {
            return m_moduleHandle;
        }

    private:
        const char* m_module;
        HMODULE m_moduleHandle;
    };

    class Pattern {
    public:
        Pattern(const std::string& module);
        ~Pattern() noexcept;

        Pattern& ScanNow(const char* sigName, const char* idaSig, const char* sectionSame = nullptr);

        Handle GetResult();

    private:
        Handle m_result;
        Module m_module;
        size_t m_moduleSize;
        HMODULE m_moduleHandle;
        std::string m_moduleName;
    };
}