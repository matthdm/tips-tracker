#pragma once
#include <string>

namespace tips {

/// The "Product version" in a file's details ("8.34" for Toolbox's DLL); empty if it has none or cannot be read.
std::string product_version_of(const wchar_t* path);

/// The version of the Toolbox DLL in this process; empty if it cannot be read.
std::string running_toolbox_version();

} // namespace tips
