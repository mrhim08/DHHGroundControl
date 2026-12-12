# ============================================================================
# Titan AI read-only lock: Usage Tips must not suggest vehicle-control commands.
#
# Run: cmake -DQML_FILE=<path to AISettings.qml> -P AISettingsReadOnlyTipsTest.cmake
#
# Scope: only lines inside the Usage Tips block. The block starts at the line
# containing  heading: qsTr("Usage Tips")  and ends at the next line that opens
# a new  SettingsGroupLayout {  . Other strings in the file (for example the
# Safety Settings description that mentions the confirmation lock) are not checked.
# ============================================================================

if(NOT QML_FILE OR NOT EXISTS "${QML_FILE}")
    message(FATAL_ERROR "QML_FILE not set or missing: '${QML_FILE}'")
endif()

file(READ "${QML_FILE}" _content)
string(REPLACE "\r" "" _content "${_content}")
# Protect characters that CMake lists would otherwise mangle.
string(REPLACE ";" "<SEMI>" _content "${_content}")
string(REPLACE "[" "<LB>" _content "${_content}")
string(REPLACE "]" "<RB>" _content "${_content}")
string(REPLACE "\n" ";" _lines "${_content}")

# Case-insensitive phrases (compared against the lower-cased line). Short words
# are matched on word boundaries so "island" does not match "land".
set(_patterns
    "arm the vehicle"
    "take[ \t]+off"
    "(^|[^a-z])takeoff([^a-z]|$)"
    "(^|[^a-z])land([^a-z]|$)"
    "return to launch"
    "(^|[^a-z])rtl([^a-z]|$)"
    "change mode to"
    "head[ \t]+(north|south|east|west)"
    "set[ \t]+speed"
)

set(_in_block FALSE)
set(_block_found FALSE)
set(_n 0)
set(_violations "")
foreach(_line IN LISTS _lines)
    math(EXPR _n "${_n} + 1")
    if(NOT _in_block)
        if(_line MATCHES "heading:[ \t]*qsTr\\(\"Usage Tips\"\\)")
            set(_in_block TRUE)
            set(_block_found TRUE)
        endif()
        continue()
    endif()
    if(_line MATCHES "^[ \t]*SettingsGroupLayout[ \t]*{")
        break()
    endif()
    string(TOLOWER "${_line}" _lower)
    foreach(_p IN LISTS _patterns)
        if(_lower MATCHES "${_p}")
            string(REPLACE "<SEMI>" ";" _shown "${_line}")
            string(REPLACE "<LB>" "[" _shown "${_shown}")
            string(REPLACE "<RB>" "]" _shown "${_shown}")
            string(STRIP "${_shown}" _shown)
            string(APPEND _violations "\n  ${QML_FILE}:${_n}: matches /${_p}/ -> ${_shown}")
        endif()
    endforeach()
endforeach()

if(NOT _block_found)
    message(FATAL_ERROR "Usage Tips block not found in ${QML_FILE} (heading: qsTr(\"Usage Tips\") missing); test cannot verify anything")
endif()

if(_violations)
    message(FATAL_ERROR "Usage Tips suggests vehicle-control commands while AI is read-only:${_violations}")
endif()

message(STATUS "OK: Usage Tips has no vehicle-control suggestions")
