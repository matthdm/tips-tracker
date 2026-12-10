# Tests for cmake/toolbox_check.cmake, run by ctest or on their own:
#   cmake -DWORK_DIR=<an empty folder> -P tests/cmake/test_toolbox_check.cmake
cmake_minimum_required(VERSION 3.29)
if(NOT WORK_DIR)
    message(FATAL_ERROR "WORK_DIR is not set")
endif()
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/toolbox_check.cmake")

set(toolbox "${WORK_DIR}/toolbox")
set(recorded "${WORK_DIR}/recorded.txt")
set(failures 0)

# A stand-in for the parts of a Toolbox checkout the check reads.
function(write_toolbox)
    file(REMOVE_RECURSE "${toolbox}")
    file(WRITE "${toolbox}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.29)
set(GWTOOLBOXEXE_VERSION "4.8")
set(GWTOOLBOXDLL_VERSION "8.34")
set(GWTOOLBOX_MODULE_VERSION "8,34,0,0")
# the plugin has to be built the same way
add_compile_definitions(
    "NOMINMAX"
    "GWTOOLBOXDLL_VERSION=\"${GWTOOLBOXDLL_VERSION}\""
    )
set(CMAKE_CXX_STANDARD 23)
]=])
    file(WRITE "${toolbox}/cmake/gwtoolboxdll_plugins.cmake" "target_sources(plugin_base INTERFACE\n    \"plugins/Base/dllmain.cpp\")\n")
    file(WRITE "${toolbox}/cmake/gwca.cmake" "add_library(gwca SHARED IMPORTED GLOBAL)\n")
    file(WRITE "${toolbox}/cmake/imgui_fonts.cmake" "FetchContent_Declare(imgui_fonts GIT_TAG 51e143a)\n")
    file(WRITE "${toolbox}/vcpkg-configuration.json" "{ \"baseline\": \"2b65c20\" }\n")
endfunction()

# Record the stand-in as it is now, the way a maintainer does after a review.
function(record)
    tips_toolbox_fingerprints("${toolbox}" lines)
    list(JOIN lines "\n" text)
    file(WRITE "${recorded}" "# a comment line\n${text}\n")
endfunction()

function(change file before after)
    file(READ "${toolbox}/${file}" text)
    string(REPLACE "${before}" "${after}" changed "${text}")
    if(changed STREQUAL text)
        message(FATAL_ERROR "test bug: '${before}' is not in ${file}")
    endif()
    file(WRITE "${toolbox}/${file}" "${changed}")
endfunction()

# expect(<name> [<regex> ...]): exactly one problem per regex; none given means the check passes.
function(expect name)
    tips_toolbox_problems("${toolbox}" "8.34_Release" "${recorded}" problems)
    list(LENGTH problems found)
    set(wanted ${ARGN})
    list(LENGTH wanted count)
    set(ok TRUE)
    if(NOT found EQUAL count)
        set(ok FALSE)
    endif()
    foreach(pattern IN LISTS wanted)
        if(NOT "${problems}" MATCHES "${pattern}")
            set(ok FALSE)
        endif()
    endforeach()
    if(ok)
        message(STATUS "PASS ${name}")
    else()
        message(STATUS "FAIL ${name}: wanted [${wanted}], got [${problems}]")
        math(EXPR next "${failures} + 1")
        set(failures ${next} PARENT_SCOPE)
    endif()
endfunction()

write_toolbox()
record()
expect(an_unchanged_toolbox_passes)

write_toolbox()
record()
change(CMakeLists.txt "\"4.8\"" "\"4.9\"")
change(CMakeLists.txt "8,34,0,0" "8,34,1,0")
expect(version_numbers_other_than_the_release_are_ignored)

write_toolbox()
record()
change(CMakeLists.txt "# the plugin has to be built the same way" "  # reworded\n# and longer\n\n")
change(CMakeLists.txt "    \"NOMINMAX\"" "\t\"NOMINMAX\"   ")
change(cmake/gwca.cmake "add_library" "# a new note\nadd_library")
expect(comments_blank_lines_and_indentation_are_ignored)

write_toolbox()
record()
set(two_lines "add_library(gwca SHARED IMPORTED GLOBAL)\nfind_package(minhook CONFIG REQUIRED)\n")
# file(CONFIGURE), unlike file(WRITE), lets the line ending be chosen.
file(CONFIGURE OUTPUT "${toolbox}/cmake/gwca.cmake" CONTENT "${two_lines}" @ONLY NEWLINE_STYLE LF)
record()
file(CONFIGURE OUTPUT "${toolbox}/cmake/gwca.cmake" CONTENT "${two_lines}" @ONLY NEWLINE_STYLE CRLF)
expect(line_endings_do_not_matter)

write_toolbox()
record()
change(CMakeLists.txt "set(CMAKE_CXX_STANDARD 23)"
    "set(CMAKE_CXX_STANDARD 23)\ninclude(nativefiledialog)\nfind_package(ctre CONFIG REQUIRED)\nadd_subdirectory(bake_pathing)")
expect(toolboxs_own_targets_and_dependencies_are_ignored)

write_toolbox()
record()
change(CMakeLists.txt "\"NOMINMAX\"" "\"NOMINMAX\"\n    \"ZMIJ_USE_SIMD=0\"")
expect(a_new_compile_setting_is_reported "CMakeLists.txt changed")

write_toolbox()
record()
change(cmake/gwtoolboxdll_plugins.cmake "dllmain.cpp\"" "dllmain.cpp\"\n    \"GWToolboxdll/ToolboxIni.cpp\"")
expect(a_change_to_the_plugin_file_list_is_reported "cmake/gwtoolboxdll_plugins.cmake changed")

write_toolbox()
record()
change(vcpkg-configuration.json "2b65c20" "9999999")
change(cmake/imgui_fonts.cmake "51e143a" "0000000")
expect(every_changed_file_is_reported "vcpkg-configuration.json changed" "cmake/imgui_fonts.cmake changed")

write_toolbox()
record()
file(REMOVE "${toolbox}/cmake/gwca.cmake")
expect(a_missing_file_is_reported "cmake/gwca.cmake is missing")

write_toolbox()
file(WRITE "${recorded}" "# nothing recorded yet\n")
expect(files_without_a_recorded_fingerprint_are_reported
    "CMakeLists.txt changed" "gwtoolboxdll_plugins.cmake changed" "gwca.cmake changed" "imgui_fonts.cmake changed"
    "vcpkg-configuration.json changed")

write_toolbox()
change(CMakeLists.txt "GWTOOLBOXDLL_VERSION \"8.34\"" "GWTOOLBOXDLL_VERSION \"8.35\"")
record()
expect(source_of_another_release_is_reported "8.35.*8.34_Release")

if(failures)
    message(FATAL_ERROR "${failures} toolbox check test(s) failed")
endif()
message(STATUS "toolbox check tests passed")
