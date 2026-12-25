# CustomCondaCheck.cmake
#
# huira_check_conda_environment()
#   When building against a conda environment, warns if it lacks any of the packages that
#   packaging/environment.yml lists, and says how to update it. An environment made before a
#   dependency was added otherwise fails in find_package(), whose error doesn't mention conda.
#
#   It only warns, as not every build needs every package (catch2 is only for the tests, for
#   example): find_package() still decides whether a dependency is missing. It checks that the
#   packages are there, not their versions.

function(huira_check_conda_environment)
    # conda-build makes its environments from the recipe, not from environment.yml
    if(NOT CMAKE_TOOLCHAIN_FILE MATCHES "conda-toolchain" OR DEFINED ENV{CONDA_BUILD})
        return()
    endif()

    set(_environment_file "${CMAKE_CURRENT_SOURCE_DIR}/packaging/environment.yml")
    file(TO_CMAKE_PATH "$ENV{CONDA_PREFIX}" _prefix)
    if(NOT EXISTS "${_environment_file}" OR NOT IS_DIRECTORY "${_prefix}/conda-meta")
        return()
    endif()

    # The packages are the "- name" lines after "dependencies:"
    set(_missing "")
    set(_in_dependencies FALSE)
    file(STRINGS "${_environment_file}" _lines REGEX "^([a-z]+:| *- )")
    foreach(_line IN LISTS _lines)
        if(_line MATCHES "^[a-z]+:")
            string(FIND "${_line}" "dependencies:" _position)
            if(_position EQUAL 0)
                set(_in_dependencies TRUE)
            else()
                set(_in_dependencies FALSE)
            endif()
        elseif(_in_dependencies AND _line MATCHES "^ *- ([A-Za-z0-9_.-]+)")
            # conda records each package it installs in conda-meta/<name>-<version>-<build>.json
            set(_package "${CMAKE_MATCH_1}")
            file(GLOB _records "${_prefix}/conda-meta/${_package}-[0-9]*.json")
            if(NOT _records)
                list(APPEND _missing "${_package}")
            endif()
        endif()
    endforeach()

    if(_missing)
        string(REPLACE ";" ", " _missing "${_missing}")
        message(WARNING
            "The conda environment ${_prefix} lacks packages that Huira's environment.yml lists: "
            "${_missing}.\n"
            "Huira's dependencies may have changed since it was created. If the build can't find "
            "a dependency, update the environment and configure again in an empty build directory:\n"
            "  conda env update -n huira_env -f \"${_environment_file}\"\n"
            "  conda activate huira_env")
    endif()
endfunction()
