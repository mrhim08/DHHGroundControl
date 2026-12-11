# ============================================================================
# Titan AI Chat Controller Unit Tests
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME} PRIVATE AIChatControllerTest.cc AIChatControllerTest.h)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_qgc_test(AIChatControllerTest LABELS Integration Vehicle)
