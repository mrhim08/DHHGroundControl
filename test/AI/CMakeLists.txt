# ============================================================================
# Titan AI Chat Controller Unit Tests
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME} PRIVATE AIChatControllerTest.cc AIChatControllerTest.h)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_qgc_test(AIChatControllerTest LABELS Integration Vehicle)

# Read-only lock: Usage Tips text must not suggest vehicle-control commands.
# Script-mode test, does not run the QGC binary, so add_qgc_test is not used.
add_test(
    NAME AISettingsReadOnlyTipsTest
    COMMAND ${CMAKE_COMMAND}
        -DQML_FILE=${CMAKE_SOURCE_DIR}/src/AppSettings/AISettings.qml
        -P ${CMAKE_CURRENT_SOURCE_DIR}/AISettingsReadOnlyTipsTest.cmake
)
set_tests_properties(AISettingsReadOnlyTipsTest PROPERTIES LABELS "Unit")
