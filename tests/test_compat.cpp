#include <string>

#include "test_main.h"
#include "tips/compat.h"

using namespace tips;

TEST(the_same_toolbox_release_matches)
{
    CHECK(toolbox_compat("8.34", "8.34") == Compat::Match);
    CHECK(toolbox_compat(" 8.34 ", "8.34\n") == Compat::Match);
    CHECK(toolbox_compat("8.34", std::string("8.34\0", 5)) == Compat::Match);
}

TEST(another_toolbox_release_is_a_mismatch)
{
    CHECK(toolbox_compat("8.34", "8.35") == Compat::Mismatch);
    CHECK(toolbox_compat("8.34", "8.3") == Compat::Mismatch);
    CHECK(toolbox_compat("8.34", "8.34.1") == Compat::Mismatch);
}

TEST(a_version_that_cannot_be_read_is_unknown_not_a_mismatch)
{
    CHECK(toolbox_compat("8.34", "") == Compat::Unknown);
    CHECK(toolbox_compat("8.34", "  ") == Compat::Unknown);
    CHECK(toolbox_compat("", "8.34") == Compat::Unknown);
}

TEST(the_name_shown_for_a_mismatch_says_both_versions)
{
    CHECK(mismatch_name("TIPS Tracker", "8.34", "8.35 ") == "TIPS Tracker - NOT RUNNING: built for Toolbox 8.34, this is 8.35");
}

// ---------- reading a version from a file's details (plugin/ToolboxVersion.cpp) ----------

#include <cstdio>
#include <cstdlib>

#include "ToolboxVersion.h"

TEST(a_windows_dll_has_a_product_version)
{
    const auto version = product_version_of(L"C:/Windows/System32/kernel32.dll");
    CHECK(!version.empty());
    CHECK(version.find('.') != std::string::npos);
}

TEST(a_file_with_no_version_or_no_file_reads_as_empty)
{
    CHECK(product_version_of(L"C:/Windows/win.ini").empty());
    CHECK(product_version_of(L"C:/no-such-folder/no-such.dll").empty());
}

// Set TIPS_TOOLBOX_DLL to an installed GWToolboxdll.dll and TIPS_TOOLBOX_EXPECT to its version ("8.34") to check
// that the plugin reads a real Toolbox the way it expects.
TEST(an_installed_toolbox_reads_as_its_version_when_configured)
{
    char* dll = nullptr;
    char* expect = nullptr;
    size_t n = 0;
    _dupenv_s(&dll, &n, "TIPS_TOOLBOX_DLL");
    _dupenv_s(&expect, &n, "TIPS_TOOLBOX_EXPECT");
    if (dll && expect) {
        const std::string narrow(dll);
        const std::wstring path(narrow.begin(), narrow.end());
        const auto read = product_version_of(path.c_str());
        std::printf("    read [%s] from %s\n", read.c_str(), dll);
        CHECK(toolbox_compat(expect, read) == Compat::Match);
    }
    free(dll);
    free(expect);
}
