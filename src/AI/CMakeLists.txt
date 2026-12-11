# ============================================================================
# AI Module
# AI-powered chat and command processing for vehicle control
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME}
    PRIVATE
        AIChatController.cc
        AIChatController.h
        AISystemPrompt.h
        POIItem.h
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# DHH: Titan AI is read-only unless this is ON. The command code stays compiled; it is blocked at runtime.
option(DHH_AI_VEHICLE_COMMANDS "Allow Titan AI to send vehicle commands" OFF)
if(DHH_AI_VEHICLE_COMMANDS)
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE DHH_AI_VEHICLE_COMMANDS)
endif()
