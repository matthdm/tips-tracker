# CMakeLists.txt repeats some of Toolbox's build settings, because plugin and Toolbox must be built alike. This
# stops the configure step when the files those settings come from change, so that the copy gets reviewed.

# Files in the Toolbox source that CMakeLists.txt mirrors. Everything else it needs is used from there directly.
set(TIPS_TOOLBOX_MIRRORED
    CMakeLists.txt                     # language standard, runtime, definitions and compiler options
    cmake/gwtoolboxdll_plugins.cmake   # the source files and options every plugin is built with
    cmake/gwca.cmake                   # how GWCA is linked
    cmake/imgui_fonts.cmake            # which icon headers are used
    vcpkg-configuration.json)          # which glaze version Toolbox gets

# One "<sha256>  <path>" line per mirrored file. Comments, indentation, line endings and version numbers are left out
# of the fingerprint, so an ordinary release does not trip the check.
function(tips_toolbox_fingerprints toolbox out)
    set(lines "")
    foreach(file IN LISTS TIPS_TOOLBOX_MIRRORED)
        if(NOT EXISTS "${toolbox}/${file}")
            list(APPEND lines "missing  ${file}")
            continue()
        endif()
        file(READ "${toolbox}/${file}" text)
        set(text "\n${text}\n") # file(READ) has already turned CRLF into LF
        string(REGEX REPLACE "\n[ \t]*#[^\n]*" "" text "${text}")
        string(REGEX REPLACE "\n[^\n]*GWTOOLBOX[A-Z_]*VERSION[^\n]*" "" text "${text}")
        # Toolbox's own targets and dependencies: what a plugin links is listed in gwtoolboxdll_plugins.cmake.
        string(REGEX REPLACE "\n[ \t]*(include|find_package|find_library|find_path|add_subdirectory)\\([^\n]*" ""
            text "${text}")
        string(REGEX REPLACE "[ \t]*\n[ \t\n]*" "\n" text "${text}")
        string(SHA256 hash "${text}")
        list(APPEND lines "${hash}  ${file}")
    endforeach()
    set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# Everything that makes this Toolbox source unfit to build against, as a list of sentences (empty when it is fine).
# release is the first line of TOOLBOX_VERSION; recorded is the file of reviewed fingerprints.
function(tips_toolbox_problems toolbox release recorded out)
    set(problems "")

    if(EXISTS "${toolbox}/CMakeLists.txt")
        file(READ "${toolbox}/CMakeLists.txt" text)
        if(text MATCHES "set\\(GWTOOLBOXDLL_VERSION \"([^\"]*)\"\\)")
            set(version "${CMAKE_MATCH_1}")
            if(NOT release STREQUAL "${version}_Release")
                list(APPEND problems "the source is Toolbox ${version} but TOOLBOX_VERSION says ${release}")
            endif()
        endif()
    endif()

    file(STRINGS "${recorded}" reviewed REGEX "^[^#]")
    tips_toolbox_fingerprints("${toolbox}" current)
    foreach(line IN LISTS current)
        string(REGEX REPLACE "^[^ ]+  " "" file "${line}")
        if(line MATCHES "^missing  ")
            list(APPEND problems "${file} is missing")
        elseif(NOT line IN_LIST reviewed)
            list(APPEND problems "${file} changed")
        endif()
    endforeach()

    set(${out} "${problems}" PARENT_SCOPE)
endfunction()
