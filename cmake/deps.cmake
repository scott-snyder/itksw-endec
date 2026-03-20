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

# Find Python
find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT Python3_FOUND)
    message(WARNING "Python3 not found - dependency auto-fetching disabled")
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

# Download parse_deps.py
set(PARSE_DEPS_SCRIPT "${SCRIPTS_CACHE_DIR}/parse_deps.py")
set(SCRIPT_URL "${PKG_REPO_BASE_URL}scripts/parse_deps.py")

message(STATUS "Downloading parse_deps.py...")
file(DOWNLOAD
    "${SCRIPT_URL}"
    "${PARSE_DEPS_SCRIPT}"
    STATUS download_status
    TLS_VERIFY ON
    TIMEOUT 30
)

list(GET download_status 0 status_code)
if(NOT status_code EQUAL 0)
    list(GET download_status 1 status_message)
    message(FATAL_ERROR "Failed to download parse_deps.py: ${status_message}\nURL: ${SCRIPT_URL}")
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
# Ensure PyYAML is available
# --------------------------------------------------------

execute_process(
    COMMAND ${Python3_EXECUTABLE} -c "import yaml"
    RESULT_VARIABLE pyyaml_check
    OUTPUT_QUIET ERROR_QUIET
)

if(pyyaml_check)
    message(STATUS "Installing PyYAML...")
    execute_process(
        COMMAND ${Python3_EXECUTABLE} -m pip install --user --quiet PyYAML
        RESULT_VARIABLE pip_result
    )
    if(pip_result)
        message(FATAL_ERROR "Failed to install PyYAML. Install manually: pip install PyYAML")
    endif()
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
elseif("${PARSE_DEPS_SCRIPT}" IS_NEWER_THAN "${GENERATED_DEPS}")
    set(NEEDS_REGEN TRUE)
endif()

if(NEEDS_REGEN)
    message(STATUS "Generating dependency script...")
    execute_process(
        COMMAND ${Python3_EXECUTABLE} ${PARSE_DEPS_SCRIPT}
                --local-deps ${CMAKE_SOURCE_DIR}/deps.yaml
                --packages ${PACKAGES_YAML}
                --output ${GENERATED_DEPS}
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
