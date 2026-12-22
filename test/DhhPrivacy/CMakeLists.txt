# ============================================================================
# Dhh Privacy Unit Tests
# The DHH build contains and runs no analytics sender
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME}
    PRIVATE
        DhhPrivacyTest.cc
        DhhPrivacyTest.h
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_qgc_test(DhhPrivacyTest LABELS Unit)
