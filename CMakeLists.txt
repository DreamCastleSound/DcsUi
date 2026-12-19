cmake_minimum_required(VERSION 3.22)
project(DcsUi VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(DCS_BUILD_CONTROL_CREATOR "Build the standalone DcsUi Control Creator app" ON)

# Header-only library target that plugins and tools link against
add_library(DcsUi INTERFACE)
add_library(Dcs::Ui ALIAS DcsUi)

target_include_directories(DcsUi INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(DcsUi INTERFACE cxx_std_20)

# Optional standalone Control Creator GUI app
if(DCS_BUILD_CONTROL_CREATOR)
    # 1. Reuse JUCE if a parent project already loaded it
    if(NOT TARGET juce::juce_gui_extra)
        set(_DCS_JUCE_CANDIDATES
            "${CMAKE_CURRENT_SOURCE_DIR}/external/JUCE"
            "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE"
            "${CMAKE_CURRENT_SOURCE_DIR}/../../JUCE"
            "C:/JUCE"
            "$ENV{JUCE_DIR}"
        )

        set(_DCS_FOUND_JUCE_DIR "")
        foreach(_dir IN LISTS _DCS_JUCE_CANDIDATES)
            if(EXISTS "${_dir}/CMakeLists.txt")
                set(_DCS_FOUND_JUCE_DIR "${_dir}")
                break()
            endif()
        endforeach()

        if(_DCS_FOUND_JUCE_DIR)
            message(STATUS "DcsUi: Found JUCE at ${_DCS_FOUND_JUCE_DIR}")
            add_subdirectory("${_DCS_FOUND_JUCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/JUCE")
        else()
            find_package(JUCE CONFIG QUIET)
            if(NOT JUCE_FOUND)
                include(FetchContent)
                message(STATUS "DcsUi: Fetching JUCE 8+ automatically...")
                FetchContent_Declare(
                    JUCE
                    GIT_REPOSITORY https://github.com
                    GIT_TAG        8.0.6
                    GIT_SHALLOW    TRUE
                )
                FetchContent_MakeAvailable(JUCE)
            endif()
        endif()
    endif()

    # 2. Enforce JUCE 8.0.0 or newer (required for VBlankAttachment & modern Graphics APIs)
    if(DEFINED JUCE_VERSION AND JUCE_VERSION VERSION_LESS "8.0.0")
        message(FATAL_ERROR "DcsUi requires JUCE 8.0.0 or newer, but found JUCE ${JUCE_VERSION}.")
    endif()

    juce_add_gui_app(DcsControlCreator
        PRODUCT_NAME "DCS Control Creator"
        COMPANY_NAME "Dream Castle Sound"
    )

    target_sources(DcsControlCreator PRIVATE
        tools/ControlCreator/Main.cpp
    )

    target_compile_definitions(DcsControlCreator PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:DcsControlCreator,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:DcsControlCreator,JUCE_VERSION>"
    )

    target_link_libraries(DcsControlCreator PRIVATE
        Dcs::Ui
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )
endif()
