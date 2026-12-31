# The TIPS Tracker Toolbox plugin and its tests. It uses Toolbox's source but does not build Toolbox.
#   cmake --preset default
#   cmake --build --preset release
#   ctest --preset release
cmake_minimum_required(VERSION 3.29)
project(TipsTracker LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Guild Wars is 32-bit: configure with -A Win32 (or use the preset)")
endif()

set(TIPS_API_BASE "https://tips-run.com" CACHE STRING "The TIPS server the plugin talks to")

include(FetchContent)

# ---- Toolbox's source, at the commit in TOOLBOX_VERSION --------------------------------------------------------------
# -DFETCHCONTENT_SOURCE_DIR_TOOLBOX=<path> uses a checkout you already have instead of downloading one.
file(STRINGS TOOLBOX_VERSION pin)
list(GET pin 0 TOOLBOX_RELEASE)
list(GET pin 1 TOOLBOX_COMMIT)
# SOURCE_SUBDIR names a folder that does not exist, so CMake fetches the source and builds none of it.
FetchContent_Declare(toolbox
    GIT_REPOSITORY https://github.com/gwdevhub/GWToolboxpp.git
    GIT_TAG ${TOOLBOX_COMMIT}
    SOURCE_SUBDIR do-not-build)
FetchContent_MakeAvailable(toolbox)
set(TB "${toolbox_SOURCE_DIR}")

# The Toolbox version this source is ("8.36"): the plugin refuses to run inside any other (plugin/ToolboxVersion.h).
file(STRINGS "${TB}/CMakeLists.txt" version_line REGEX "^set\\(GWTOOLBOXDLL_VERSION \"[^\"]+\"\\)")
string(REGEX REPLACE "^set\\(GWTOOLBOXDLL_VERSION \"([^\"]+)\"\\).*$" "\\1" TIPS_TOOLBOX_VERSION "${version_line}")
if(NOT TIPS_TOOLBOX_VERSION MATCHES "^[0-9]+\\.[0-9.]+$")
    message(FATAL_ERROR "Could not read GWTOOLBOXDLL_VERSION from ${TB}/CMakeLists.txt (got '${TIPS_TOOLBOX_VERSION}')")
endif()
message(STATUS "Building for Toolbox ${TIPS_TOOLBOX_VERSION}")

include(cmake/toolbox_check.cmake)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS TOOLBOX_VERSION cmake/toolbox_reviewed.txt)
foreach(file IN LISTS TIPS_TOOLBOX_MIRRORED)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TB}/${file}")
endforeach()
tips_toolbox_problems("${TB}" "${TOOLBOX_RELEASE}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/toolbox_reviewed.txt" problems)
if(problems)
    list(JOIN problems "\n  " problems)
    tips_toolbox_fingerprints("${TB}" fingerprints)
    list(JOIN fingerprints "\n" fingerprints)
    message(NOTICE "${fingerprints}") # printed apart from the error, which CMake would word-wrap
    message(FATAL_ERROR "Toolbox's build settings need a review:\n  ${problems}\n"
        "Compare those files in ${TB} with the previously pinned release and copy anything that affects plugins into "
        "CMakeLists.txt. Then replace the fingerprints in cmake/toolbox_reviewed.txt with the lines printed above.")
endif()

# ---- Compiler settings -----------------------------------------------------------------------------------------------
# Toolbox itself is built with clang. A plugin only meets it through the C interface in GWToolboxdll/PluginApi.h, so it
# may use another compiler; this one needs MSVC for the crash guard (plugin/CrashGuard.h). The language standard and
# the glaze definitions are Toolbox's, because its headers and a few of its source files are compiled here.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN STRSAFE_NO_DEPRECATE ZMIJ_USE_SIMD=0 GLZ_DISABLE_ALWAYS_INLINE)
add_compile_options(/permissive- /constexpr:depth2048 /constexpr:steps10000000 /templateDepth:2048 /bigobj /MP
    $<$<NOT:$<CONFIG:Debug>>:/GL>)
add_link_options($<$<NOT:$<CONFIG:Debug>>:/LTCG>)
# /EHa, not CMake's /EHsc: the crash guard (plugin/CrashGuard.h) must let go of locks after a bad memory access too.
string(REPLACE "/EHsc" "/EHa" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ---- Libraries -------------------------------------------------------------------------------------------------------
# Dear ImGui is shared with Toolbox at run time, so Toolbox's own file picks the version, patch and configuration.
include("${TB}/cmake/imgui.cmake")

# glaze: the version in Toolbox's vcpkg baseline. Icon headers: the commit Toolbox's imgui-fonts uses.
FetchContent_Declare(glaze
    GIT_REPOSITORY https://github.com/stephenberry/glaze.git
    GIT_TAG v7.6.0
    GIT_SHALLOW TRUE)
FetchContent_Declare(icons
    GIT_REPOSITORY https://github.com/juliettef/IconFontCppHeaders.git
    GIT_TAG 685673dea6fb4012bd2104bf9b8d8da802eade50)
FetchContent_MakeAvailable(glaze icons)

# GWCA is headers only: the plugin looks its functions up in the gwca.dll Toolbox has loaded (plugins/Base/dllmain.cpp).
include("${TB}/cmake/gwca.cmake")

# ---- Our targets -----------------------------------------------------------------------------------------------------
file(GLOB TIPS_CORE CONFIGURE_DEPENDS core/tips/*.cpp)
file(GLOB TIPS_PLUGIN CONFIGURE_DEPENDS plugin/*.cpp plugin/*.h)
file(GLOB TIPS_TESTS CONFIGURE_DEPENDS tests/*.cpp)
# Toolbox's own HTTP client over WinHTTP, compiled into our binaries (it cannot be called in Toolbox's DLL).
set(TOOLBOX_HTTP "${TB}/RestClient/HttpClient.cpp" "${TB}/RestClient/SchannelTls.cpp")
set(TOOLBOX_HTTP_LIBS winhttp secur32 ws2_32)

# The plugin. Sources and options follow add_tb_plugin() in Toolbox's cmake/gwtoolboxdll_plugins.cmake.
add_library(TipsTracker SHARED
    ${TIPS_PLUGIN}
    ${TIPS_CORE}
    ${TOOLBOX_HTTP}
    "${TB}/plugins/Base/dllmain.cpp"
    "${TB}/plugins/Base/PluginApi.cpp"
    "${TB}/plugins/Base/ToolboxPlugin.cpp"
    "${TB}/plugins/Base/ToolboxUIPlugin.cpp"
    "${TB}/plugins/Base/PluginUtils.cpp"
    "${TB}/GWToolboxdll/ToolboxIni.cpp"
    "${TB}/GWToolboxdll/Utils/SettingsDoc.cpp")
target_include_directories(TipsTracker PRIVATE
    core
    plugin
    "${TB}/plugins/Base"
    "${TB}/GWToolboxdll" # headers only: nothing from Toolbox's DLL is linked
    "${TB}/RestClient"
    "${icons_SOURCE_DIR}")
target_link_libraries(TipsTracker PRIVATE imgui gwca glaze::glaze ${TOOLBOX_HTTP_LIBS} version)
target_compile_definitions(TipsTracker PRIVATE BUILD_DLL "TIPS_API_BASE=\"${TIPS_API_BASE}\"" "TIPS_TOOLBOX_VERSION=\"${TIPS_TOOLBOX_VERSION}\"")
target_compile_options(TipsTracker PRIVATE /W4 /WX /wd4201 /wd4505 /Gy $<$<CONFIG:Debug>:/ZI /Od>)
target_link_options(TipsTracker PRIVATE
    /WX /OPT:REF /OPT:ICF /SAFESEH:NO
    $<$<NOT:$<CONFIG:Debug>>:/INCREMENTAL:NO>
    $<$<CONFIG:Debug>:/IGNORE:4098 /OPT:NOREF /OPT:NOICF>
    $<$<CONFIG:RelWithDebInfo>:/OPT:NOICF>)

# The tests: the game-free core and the transport (no GWCA, no ImGui).
add_executable(tips_tests ${TIPS_CORE} ${TIPS_TESTS} plugin/RestClientTransport.cpp plugin/ToolboxVersion.cpp plugin/CrashGuard.cpp ${TOOLBOX_HTTP})
target_include_directories(tips_tests PRIVATE core tests plugin "${TB}/RestClient")
target_link_libraries(tips_tests PRIVATE glaze::glaze ${TOOLBOX_HTTP_LIBS} version)
target_compile_options(tips_tests PRIVATE /W4 /WX /utf-8)
target_compile_definitions(tips_tests PRIVATE "TIPS_PLUGIN_SOURCE=\"${CMAKE_CURRENT_SOURCE_DIR}/plugin/TipsTrackerPlugin.cpp\"")
target_link_options(tips_tests PRIVATE $<$<NOT:$<CONFIG:Debug>>:/INCREMENTAL:NO>)

enable_testing()
add_test(NAME unit COMMAND tips_tests)
add_test(NAME toolbox_check COMMAND ${CMAKE_COMMAND}
    "-DWORK_DIR=${CMAKE_BINARY_DIR}/toolbox_check_test" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cmake/test_toolbox_check.cmake")
