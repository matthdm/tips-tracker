#pragma once

#include <memory>
#include <optional>
#include <string>

#include <ToolboxUIPlugin.h>

#include "tips/sample_clock.h"
#include "tips/types.h"
#include "tips/uplink.h"
#include "tips/zone_watcher.h"

/// The TIPS tracker as a Toolbox plugin: tells the TIPS run board which map the runner is in and, only if they
/// switch it on, where, and which character they are playing.
/// It uses only the plugin interface and GWCA's public API: no hooks, no window procedure, no chat commands of its own.
class TipsTrackerPlugin : public ToolboxUIPlugin {
public:
    const char* Name() const override { return "TIPS Tracker"; }

    void Initialize(ImGuiContext* ctx, ImGuiAllocFns allocator_fns, HMODULE toolbox_dll) override;
    void SignalTerminate() override;
    bool CanTerminate() override;
    void Terminate() override;

    /// Toolbox calls this every frame with the frame time in seconds (not milliseconds).
    void Update(float delta_seconds) override;
    void Draw(IDirect3DDevice9*) override;

    void LoadSettings(const wchar_t* folder) override;
    void SaveSettings(const wchar_t* folder) override;

private:
    void sample_position();
    void sample_character(); // only reads the name while the runner shows it
    std::optional<tips::Bounds> read_bounds() const;
    void draw_panel();
    void update(float delta_seconds);
    void load_settings(const wchar_t* folder);
    void save_settings(const wchar_t* folder);
    /// Runs `body` unless something has already gone wrong; an exception or a bad memory access in it
    /// switches the plugin off, and is written to "TIPS Tracker errors.txt", instead of taking the game down.
    template <typename Body>
    void guarded(const char* where, Body&& body);

    bool broken_ = false; // an internal error happened: nothing more is read from the game or sent

    std::unique_ptr<tips::Uplink> uplink_;
    tips::ZoneWatcher zone_;
    tips::SampleClock sample_clock_{0.25f}; // the position is read about four times a second
    std::wstring settings_folder_; // remembered so the panel's Save button can write the settings at once
    char token_buf_[160] = {};
};
