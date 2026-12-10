#pragma once
#include <string>
#include <string_view>

namespace tips {

/// Whether the Toolbox that loaded this plugin is the release the plugin was built for. Toolbox itself loads any
/// plugin DLL without checking, and one built for another release shares the wrong C++ types with it: a likely crash.
enum class Compat {
    Match,
    Unknown,  // the running version could not be read: the plugin runs as before
    Mismatch, // a different release: the plugin must do nothing
};

/// `built_for` and `running` are Toolbox version texts such as "8.34". Blanks around them do not count.
Compat toolbox_compat(std::string_view built_for, std::string_view running);

/// The name shown in Toolbox's plugin list instead of the plugin's own when it will not run.
std::string mismatch_name(std::string_view plugin, std::string_view built_for, std::string_view running);

} // namespace tips
