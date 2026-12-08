cmake_minimum_required(VERSION 3.10)

project(utility
    VERSION 2026.3.3
    DESCRIPTION "A comprehensive C++ utilities library tailored for the development of modern desktop and extended reality (XR) applications."
    HOMEPAGE_URL "https://etib-corp.github.io/utility"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 01. Platform-specific configuration
# Load the matching config module for the current platform. These modules
# apply compiler warnings, debug/release flags, and platform defines.
if(ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "Android")
    include(cmake/ConfigAndroid.cmake)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    include(cmake/ConfigMacOS.cmake)
elseif(WIN32)
    include(cmake/ConfigWindows.cmake)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(cmake/ConfigLinux.cmake)
else()
    message(WARNING "No platform configuration found for system '${CMAKE_SYSTEM_NAME}'")
endif()

# 02. Options & configuration
option(BUILD_DOCS "Build Doxygen documentation" OFF)
option(BUILD_DOCS_ONLY "Configure only the documentation target" OFF)
option(BUILD_ALL_DOCS "Build documentation for all libraries" OFF)
option(BUILD_BENCHMARKS "Build the benchmark harness" OFF)

if(BUILD_DOCS_ONLY)
    set(BUILD_DOCS ON)
    set(BUILD_TESTING OFF)
endif()

# 03. Global properties
include(FetchContent)


if(NOT BUILD_DOCS_ONLY)
    # Fetch external dependencies
    FetchContent_Declare(
        tinyobjloader
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/tinyobjloader
    )
    # tinyobjloader may call add_sanitizers() even when the helper module is unavailable.
    if(NOT COMMAND add_sanitizers)
        function(add_sanitizers)
        endfunction()
    endif()
    FetchContent_MakeAvailable(tinyobjloader)

    set(GLM_BUILD_TESTS OFF)

    add_compile_definitions(GLM_FORCE_RADIANS)
    add_compile_definitions(GLM_FORCE_DEPTH_ZERO_TO_ONE)

    FetchContent_Declare(glm
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm
    )
    FetchContent_MakeAvailable(glm)

    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

    # Ensure FreeType is configured without HarfBuzz.
    set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "Disable HarfBuzz in FreeType" FORCE)
    set(FT_REQUIRE_HARFBUZZ OFF CACHE BOOL "Do not require HarfBuzz in FreeType" FORCE)

    FetchContent_Declare(
        freetype
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/freetype
    )
    FetchContent_MakeAvailable(freetype)

    FetchContent_Declare(stb
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
    )
    FetchContent_MakeAvailable(stb)

    FetchContent_Declare(
        fmt
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/fmt
    )
    set(FMT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(FMT_INSTALL OFF CACHE BOOL "" FORCE)
    set(FMT_OS_X_VERSION 10.15 CACHE STRING "" FORCE)
    FetchContent_MakeAvailable(fmt)

    # fmt declares its public headers as paths relative to its own source
    # directory, but install(TARGETS) resolves them against the project that
    # installs the target. Make them absolute so the export installs them from
    # the right place.
    get_target_property(UTILITY_FMT_PUBLIC_HEADERS fmt PUBLIC_HEADER)
    if(UTILITY_FMT_PUBLIC_HEADERS)
        set(UTILITY_FMT_ABSOLUTE_HEADERS)
        foreach(header IN LISTS UTILITY_FMT_PUBLIC_HEADERS)
            if(NOT IS_ABSOLUTE "${header}")
                set(header "${fmt_SOURCE_DIR}/${header}")
            endif()
            list(APPEND UTILITY_FMT_ABSOLUTE_HEADERS "${header}")
        endforeach()
        set_target_properties(fmt PROPERTIES
            PUBLIC_HEADER "${UTILITY_FMT_ABSOLUTE_HEADERS}")
    endif()

    # Disable building examples, tests, and utilities for OpenAL Soft.
    set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
    set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
    set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)

    # OpenAL Soft enables C++20 modules for MSVC 14.34+, but the Visual Studio
    # generator does not build the module interfaces before the translation
    # units importing them, failing with C2230/C2027. utility only uses
    # OpenAL's C API and never imports its modules, so prefer the
    # header/source implementation on MSVC to keep the build deterministic.
    if(MSVC)
        set(ALSOFT_ENABLE_MODULES OFF CACHE BOOL "" FORCE)
    endif()

    # Build OpenAL as a static library on all platforms. This avoids shipping
    # a runtime DLL, so test executables can run without PATH manipulation
    # (e.g. on Windows where gtest discovery failed to locate OpenAL32.dll).
    set(LIBTYPE STATIC CACHE STRING "" FORCE)

    # Force OpenAL to NOT use its bundled fmt and instead use the project-wide fmt
    set(ALSOFT_USE_BUNDLED_FMT OFF CACHE BOOL "" FORCE)
    set(ALSOFT_CONFIG_FMT "fmt" CACHE STRING "" FORCE)

    FetchContent_Declare(openal
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/openal-soft
    )
    FetchContent_MakeAvailable(openal)

    # OpenAL promotes -Wundef to an error, but newer Apple SDK headers use
    # feature macros that may be undefined. Keep the warning without failing
    # the build on a system header.
    if(APPLE AND TARGET OpenAL)
        target_compile_options(OpenAL PRIVATE -Wno-error=undef)
    endif()

    FetchContent_Declare(
        dr_libs
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/dr_libs
    )
    FetchContent_MakeAvailable(dr_libs)

    # Set the files directories
    set(HEADERS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/headers")

    # Explicit source list (no file(GLOB)) for reproducible packaging.
    include(cmake/Sources.cmake)

    # 04. Library definition
    add_library(${PROJECT_NAME} ${UTILITY_SOURCES})

    # 06. Compile definitions
    target_compile_definitions(${PROJECT_NAME}
        PUBLIC
            GLM_ENABLE_EXPERIMENTAL
    )

    # 07. Link dependencies
    # PUBLIC deps are referenced by public headers and must be exported;
    # PRIVATE deps are implementation-only and need not appear in the export set.
    target_link_libraries(${PROJECT_NAME}
        PUBLIC
            tinyobjloader
            glm
            freetype
            OpenAL::OpenAL
        PRIVATE
            fmt::fmt
    )

    if(WIN32)
        target_link_libraries(${PROJECT_NAME}
            PUBLIC
                Dbghelp
        )
    endif()

    # 05. Include directories
    target_include_directories(${PROJECT_NAME}
        PUBLIC
            $<BUILD_INTERFACE:${HEADERS_DIR}>
            $<INSTALL_INTERFACE:include>
            $<BUILD_INTERFACE:${stb_SOURCE_DIR}>
            $<BUILD_INTERFACE:${dr_libs_SOURCE_DIR}>
    )

    # 10. Install & export rules
    # Allow downstream projects to consume the library via find_package().

    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    set(UTILITY_INSTALL_CMAKEDIR
        "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}")

    # Install the PUBLIC dependency targets into the same export set so the
    # exported utility target's PUBLIC link dependencies resolve for consumers.
    install(TARGETS ${PROJECT_NAME} glm glm-header-only tinyobjloader freetype
        EXPORT ${PROJECT_NAME}Targets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    # fmt declares its headers through PUBLIC_HEADER, so exporting it requires an
    # explicit destination. Its headers keep their fmt/ prefix so that
    # #include <fmt/...> resolves from the installed tree.
    install(TARGETS fmt
        EXPORT ${PROJECT_NAME}Targets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/fmt
    )

    # OpenAL declares its public headers as a FILE_SET, which must be installed
    # when the target is exported. Handle it in a dedicated install command.
    if(TARGET OpenAL)
        install(TARGETS OpenAL
            EXPORT ${PROJECT_NAME}Targets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
            FILE_SET public_headers
                DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        )
    endif()

    install(DIRECTORY ${HEADERS_DIR}/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.hpp"
    )

    install(EXPORT ${PROJECT_NAME}Targets
        NAMESPACE ${PROJECT_NAME}::
        DESTINATION ${UTILITY_INSTALL_CMAKEDIR}
    )

    configure_package_config_file(
        cmake/${PROJECT_NAME}Config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
        INSTALL_DESTINATION ${UTILITY_INSTALL_CMAKEDIR}
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
        DESTINATION ${UTILITY_INSTALL_CMAKEDIR}
    )

    # CPack packaging
    set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
    set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_PACKAGE_VENDOR "ETIB Corporation")
    set(CPACK_PACKAGE_CONTACT "clement-antoine.xavier@epitech.eu")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")
    include(CPack)
endif()

# 08. Documentations

if(BUILD_ALL_DOCS OR BUILD_DOCS_ONLY)
    message(STATUS "Building documentation...")
    include(cmake/Docs.cmake)
    add_subdirectory(docs)
else()
    message(STATUS "Skipping documentation...")
endif()

# 09. Tests

if(BUILD_TESTING)
    message(STATUS "Building tests...")
    add_subdirectory(tests)
else()
    message(STATUS "Skipping tests...")
endif()

# 10. Benchmarks

if(BUILD_BENCHMARKS)
    message(STATUS "Building benchmarks...")
    add_subdirectory(benchmarks)
endif()

# 11. Examples

add_subdirectory(examples)