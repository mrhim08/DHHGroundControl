# ============================================================================
# Dhh Migration Unit Tests
# Daily -> Stable first-run migration and the mobile save-folder helper
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME}
    PRIVATE
        LegacyDataMigrationTest.cc
        LegacyDataMigrationTest.h
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
                                                         ${CMAKE_SOURCE_DIR}/src/Utilities/Platform
)

add_qgc_test(LegacyDataMigrationTest LABELS Unit)
