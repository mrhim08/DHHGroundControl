# ============================================================================
# Dhh Secrets Module
# The Claude and Groq API keys in the operating system's key store instead of
# the settings file. The C++ types register in the app's QML module.
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME}
    PRIVATE
        AISecrets.cc
        AISecrets.h
        ClearStoredAISecrets.cc
        ClearStoredAISecrets.h
        PlainSettingsBackend.cc
        PlainSettingsBackend.h
        SecretBackend.h
        SecretBackendFactory.cc
        SecretBackendFactory.h
        SecretMigration.cc
        SecretMigration.h
)

if(WIN32)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE WindowsCredentialBackend.cc WindowsCredentialBackend.h)
    target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE advapi32)
elseif(ANDROID)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE AndroidKeystoreBackend.cc AndroidKeystoreBackend.h)
endif()

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
