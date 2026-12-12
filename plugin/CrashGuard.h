#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <type_traits>

namespace tips {

/// What went wrong inside a guarded call: a bad memory access, a C++ exception, or anything else Windows raises.
struct Fault {
    uint32_t code = 0;     // the Windows exception code; 0xE06D7363 is a C++ exception
    uintptr_t address = 0; // the instruction that raised it
};

/// Runs `call(arg)`. Built with /EHa, so locals are destroyed (and locks let go) on the way out of a bad memory access
/// too. A stack overflow and a debugger's breakpoint are left alone: neither can be carried on from here.
std::optional<Fault> call_guarded(void (*call)(void*), void* arg);

template <typename Body>
std::optional<Fault> run_guarded(Body&& body)
{
    using Plain = std::remove_reference_t<Body>;
    return call_guarded([](void* b) { (*static_cast<Plain*>(b))(); }, const_cast<void*>(static_cast<const void*>(&body)));
}

/// One line such as "code 0xC0000005 at gwca.dll+0x1234": file names only, never a folder.
std::string describe(const Fault& fault);

/// Adds a dated line to a text file. Toolbox writes no crash report while a plugin is loaded, so this is the only record.
/// Never throws.
void append_fault(const wchar_t* file, const char* where, const Fault& fault) noexcept;

} // namespace tips
