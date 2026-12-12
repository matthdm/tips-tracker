#include "CrashGuard.h"

#include <format>

#include <Windows.h>

namespace tips {
namespace {

int take(const EXCEPTION_POINTERS* raised, Fault* fault)
{
    const auto code = raised->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_STACK_OVERFLOW || code == EXCEPTION_BREAKPOINT || code == EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    fault->code = code;
    fault->address = reinterpret_cast<uintptr_t>(raised->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_EXECUTE_HANDLER;
}

// On its own because a function with __try may not have locals that need destroying.
bool finished(void (*call)(void*), void* arg, Fault* fault)
{
    __try {
        call(arg);
        return true;
    }
    __except (take(GetExceptionInformation(), fault)) {
        return false;
    }
}

} // namespace

std::optional<Fault> call_guarded(void (*call)(void*), void* arg)
{
    Fault fault;
    if (finished(call, arg, &fault)) return std::nullopt;
    return fault;
}

std::string describe(const Fault& fault)
{
    HMODULE module = nullptr;
    char path[MAX_PATH] = {};
    const auto found = GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                          reinterpret_cast<LPCSTR>(fault.address), &module) &&
                       GetModuleFileNameA(module, path, MAX_PATH) > 0;
    if (!found) return std::format("code 0x{:08X} at 0x{:08X}", fault.code, fault.address);
    std::string name(path);
    name = name.substr(name.find_last_of('\\') + 1);
    return std::format("code 0x{:08X} at {}+0x{:X}", fault.code, name, fault.address - reinterpret_cast<uintptr_t>(module));
}

void append_fault(const wchar_t* file, const char* where, const Fault& fault) noexcept
{
    try {
        SYSTEMTIME t;
        GetLocalTime(&t);
        const auto line = std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}  {}: {}\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
                                      where, describe(fault));
        const HANDLE out = CreateFileW(file, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (out == INVALID_HANDLE_VALUE) return;
        DWORD written = 0;
        WriteFile(out, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
        CloseHandle(out);
    }
    catch (...) {
        // no record, then
    }
}

} // namespace tips
