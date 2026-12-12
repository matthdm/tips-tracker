#include "CrashGuard.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <string>

#include "test_main.h"

using namespace tips;

namespace {

int read_through(const volatile int* pointer)
{
    return *pointer;
}

} // namespace

TEST(a_guarded_call_that_goes_well_reports_nothing)
{
    int ran = 0;
    CHECK(!run_guarded([&] { ++ran; }));
    CHECK(ran == 1);
}

TEST(a_bad_memory_read_is_caught_not_only_a_cpp_exception)
{
    const volatile int* volatile nowhere = nullptr;
    const auto bad_read = run_guarded([&] { read_through(nowhere); });
    CHECK(bad_read && bad_read->code == 0xC0000005);
    const auto thrown = run_guarded([] { throw std::runtime_error("no"); });
    CHECK(thrown && thrown->code == 0xE06D7363);
}

TEST(a_bad_memory_read_lets_go_of_the_lock_it_held)
{
    std::timed_mutex m;
    const volatile int* volatile nowhere = nullptr;
    CHECK(run_guarded([&] {
        std::lock_guard lock(m);
        read_through(nowhere);
    }).has_value());
    const bool free_again = m.try_lock();
    CHECK(free_again);
    if (free_again) m.unlock();
}

TEST(a_fault_is_written_down_with_the_module_it_was_in_and_no_folder)
{
    const auto file = std::filesystem::temp_directory_path() / "tips_fault_test.txt";
    std::filesystem::remove(file);
    const volatile int* volatile nowhere = nullptr;
    const auto fault = run_guarded([&] { read_through(nowhere); });
    CHECK(fault.has_value());
    if (!fault) return;
    append_fault(file.c_str(), "Update", *fault);
    append_fault(file.c_str(), "Draw", *fault);
    std::string text;
    {
        std::ifstream in(file, std::ios::binary);
        text.assign(std::istreambuf_iterator<char>(in), {});
    }
    std::filesystem::remove(file);
    CHECK(text.find("Update: code 0xC0000005 at tips_tests.exe+0x") != std::string::npos);
    CHECK(text.find("Draw: ") != std::string::npos);
    CHECK(text.find('\\') == std::string::npos);
}

// ToolboxUIPlugin::Initialize adds a /tb chat command that reads past the words it was given ("/tb" crashed the game).
TEST(the_plugin_does_not_take_on_toolboxs_unsafe_chat_command)
{
    std::ifstream in(TIPS_PLUGIN_SOURCE);
    const std::string source(std::istreambuf_iterator<char>(in), {});
    CHECK(source.find("    ToolboxPlugin::Initialize(") != std::string::npos);
    CHECK(source.find("    ToolboxUIPlugin::Initialize(") == std::string::npos);
    CHECK(source.find("    ToolboxUIPlugin::SignalTerminate(") == std::string::npos);
}
