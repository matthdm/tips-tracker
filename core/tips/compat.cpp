#include "tips/compat.h"

namespace tips {
namespace {

std::string_view trimmed(std::string_view text)
{
    constexpr std::string_view blanks{" \t\r\n\0", 5};
    const auto first = text.find_first_not_of(blanks);
    if (first == std::string_view::npos) return {};
    return text.substr(first, text.find_last_not_of(blanks) - first + 1);
}

} // namespace

Compat toolbox_compat(const std::string_view built_for, const std::string_view running)
{
    const auto want = trimmed(built_for);
    const auto have = trimmed(running);
    if (want.empty() || have.empty()) return Compat::Unknown;
    return want == have ? Compat::Match : Compat::Mismatch;
}

std::string mismatch_name(const std::string_view plugin, const std::string_view built_for, const std::string_view running)
{
    std::string name(plugin);
    name += " - NOT RUNNING: built for Toolbox ";
    name += trimmed(built_for);
    name += ", this is ";
    name += trimmed(running);
    return name;
}

} // namespace tips
