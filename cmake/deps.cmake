# --------------------------------------------------------
# Dependency Manager
# Usage: include(cmake/deps.cmake)
# --------------------------------------------------------

# Only run once
if(DEFINED _DEPS_CMAKE_INCLUDED)
    return()
endif()
set(_DEPS_CMAKE_INCLUDED TRUE)

# Only run for top-level project
if(NOT CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    return()
endif()

# Check if deps.yaml exists
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/deps.yaml")
    message(STATUS "No deps.yaml found - skipping dependency management")
    return()
endif()

# --------------------------------------------------------
# Parse deps.yaml
# --------------------------------------------------------

file(READ "${CMAKE_SOURCE_DIR}/deps.yaml" LOCAL_DEPS)

# Extract package_repo URL
if(LOCAL_DEPS MATCHES "package_repo: +\"([^\"]+)\"")
    set(PKG_REPO_BASE_URL "${CMAKE_MATCH_1}")
elseif(LOCAL_DEPS MATCHES "package_repo: +([^\n]+)")
    string(STRIP "${CMAKE_MATCH_1}" PKG_REPO_BASE_URL)
else()
    message(STATUS "No package_repo configured - skipping")
    return()
endif()

# Ensure URL ends with /
if(NOT PKG_REPO_BASE_URL MATCHES "/$")
    set(PKG_REPO_BASE_URL "${PKG_REPO_BASE_URL}/")
endif()

message(STATUS "Package repository: ${PKG_REPO_BASE_URL}")

# --------------------------------------------------------
# Download files from central repo
# --------------------------------------------------------

set(SCRIPTS_CACHE_DIR "${CMAKE_BINARY_DIR}/_repo_cache")
file(MAKE_DIRECTORY "${SCRIPTS_CACHE_DIR}")

set(PARSE_DEPS_EXEC_NAME "parse_deps")

# Download parse_deps executable
set(PARSE_DEPS_EXECUTABLE "${SCRIPTS_CACHE_DIR}/${PARSE_DEPS_EXEC_NAME}")
set(EXEC_URL "${PKG_REPO_BASE_URL}scripts/${PARSE_DEPS_EXEC_NAME}")

message(STATUS "Downloading parse_deps executable...")
file(DOWNLOAD
    "${EXEC_URL}"
    "${PARSE_DEPS_EXECUTABLE}"
    STATUS download_status
    TLS_VERIFY ON
    TIMEOUT 30
)

list(GET download_status 0 status_code)
if(NOT status_code EQUAL 0)
    list(GET download_status 1 status_message)
    message(FATAL_ERROR "Failed to download parse_deps: ${status_message}\nURL: ${EXEC_URL}")
endif()

# Make executable on Unix-like systems
if(UNIX)
    execute_process(
        COMMAND chmod +x "${PARSE_DEPS_EXECUTABLE}"
        RESULT_VARIABLE chmod_result
    )
    if(chmod_result)
        message(WARNING "Failed to make parse_deps executable")
    endif()
endif()

# Download packages.yaml
set(PACKAGES_YAML "${SCRIPTS_CACHE_DIR}/packages.yaml")
set(PACKAGES_URL "${PKG_REPO_BASE_URL}packages.yaml")

message(STATUS "Downloading packages.yaml...")
file(DOWNLOAD
    "${PACKAGES_URL}"
    "${PACKAGES_YAML}"
    STATUS download_status
    TLS_VERIFY ON
    TIMEOUT 30
)

list(GET download_status 0 status_code)
if(NOT status_code EQUAL 0)
    list(GET download_status 1 status_message)
    message(FATAL_ERROR "Failed to download packages.yaml: ${status_message}\nURL: ${PACKAGES_URL}")
endif()

# --------------------------------------------------------
# Verify executable works
# --------------------------------------------------------

execute_process(
    COMMAND "${PARSE_DEPS_EXECUTABLE}" --help
    RESULT_VARIABLE exec_test
    OUTPUT_QUIET
    ERROR_QUIET
)

if(NOT exec_test EQUAL 0)
    message(FATAL_ERROR
        "parse_deps executable failed to run. This could be due to:\n"
        "  - Incompatible platform/architecture\n"
        "  - Missing system libraries\n"
        "  - Corrupted download\n"
        "Try downloading manually from: ${EXEC_URL}"
    )
endif()

# --------------------------------------------------------
# Generate dependency CMake file
# --------------------------------------------------------

set(GENERATED_DEPS "${CMAKE_BINARY_DIR}/cmake/generated_deps.cmake")

# Check if regeneration is needed
set(NEEDS_REGEN FALSE)
if(NOT EXISTS "${GENERATED_DEPS}")
    set(NEEDS_REGEN TRUE)
elseif("${CMAKE_SOURCE_DIR}/deps.yaml" IS_NEWER_THAN "${GENERATED_DEPS}")
    set(NEEDS_REGEN TRUE)
elseif("${PACKAGES_YAML}" IS_NEWER_THAN "${GENERATED_DEPS}")
    set(NEEDS_REGEN TRUE)
elseif("${PARSE_DEPS_EXECUTABLE}" IS_NEWER_THAN "${GENERATED_DEPS}")
    set(NEEDS_REGEN TRUE)
endif()

if(NEEDS_REGEN)
    message(STATUS "Generating dependency script...")
    execute_process(
        COMMAND "${PARSE_DEPS_EXECUTABLE}"
                --local-deps "${CMAKE_SOURCE_DIR}/deps.yaml"
                --packages "${PACKAGES_YAML}"
                --output "${GENERATED_DEPS}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
    )

    if(result)
        message(FATAL_ERROR "Failed to generate dependencies:\n${error}")
    endif()

    if(output)
        message(STATUS "${output}")
    endif()
endif()

# --------------------------------------------------------
# Include generated dependencies
# --------------------------------------------------------

include(${GENERATED_DEPS})

message(STATUS "✓ Dependencies loaded")
