# ============================================================================
# Dhh Secrets Unit Tests
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME}
    PRIVATE
        AISecretsTest.cc
        AISecretsTest.h
        FakeSecretBackend.cc
        FakeSecretBackend.h
        PlainSettingsBackendTest.cc
        PlainSettingsBackendTest.h
        SecretMigrationTest.cc
        SecretMigrationTest.h
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_qgc_test(SecretMigrationTest LABELS Unit)
add_qgc_test(AISecretsTest LABELS Unit)
add_qgc_test(PlainSettingsBackendTest LABELS Unit)
