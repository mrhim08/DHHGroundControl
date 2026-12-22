# ============================================================================
# Titan Updater Module
# Updates from the GitHub releases, stable or development, and the Help
# page's source code and release links. The C++ type registers in the app's
# QML module.
# ============================================================================

target_sources(${CMAKE_PROJECT_NAME} PRIVATE TitanUpdater.cc TitanUpdater.h)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# The GitHub repository ("owner/name") that updates and the Help links come from.
# Defaults to the DHH repository so a build without flags never asks for, or offers, a Titan build.
set(DHH_UPDATE_REPOSITORY "mrhim08/DHHGroundControl" CACHE STRING "GitHub repository updates are fetched from")
if(NOT DHH_UPDATE_REPOSITORY MATCHES "^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")
    message(FATAL_ERROR "DHH_UPDATE_REPOSITORY must be owner/name, got '${DHH_UPDATE_REPOSITORY}'")
endif()
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE DHH_UPDATE_REPOSITORY="${DHH_UPDATE_REPOSITORY}")

qt_add_library(TitanUpdaterModule STATIC)

qt_add_qml_module(
    TitanUpdaterModule
    URI QGroundControl.TitanUpdater
    VERSION 1.0
    RESOURCE_PREFIX /qml
    QML_FILES TitanHelpSection.qml
    NO_PLUGIN
)

target_link_libraries(TitanUpdaterModule PUBLIC Qt6::Core Qt6::Qml Qt6::Quick)
