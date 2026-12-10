#pragma once
#include <string>

#include <ToolboxPlugin.h>

namespace tips {

/// What Toolbox is given instead of the plugin when it was built for another Toolbox release. It shows why in
/// its name and does nothing else: no Dear ImGui, no game reads, no settings file.
class InertPlugin final : public ToolboxPlugin {
public:
    explicit InertPlugin(std::string name) : name_(std::move(name)) {}
    const char* Name() const override { return name_.c_str(); }
    void Initialize(ImGuiContext*, ImGuiAllocFns, HMODULE) override {}
    void LoadSettings(const wchar_t*) override {}
    void SaveSettings(const wchar_t*) override {}

private:
    std::string name_;
};

} // namespace tips
