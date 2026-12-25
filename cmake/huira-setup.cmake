include(GNUInstallDirs)

add_library(huira INTERFACE)
add_library(huira::huira ALIAS huira)

target_include_directories(huira
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(huira INTERFACE cxx_std_20)

# A translation unit that includes Huira instantiates most of the renderer, which with MSVC can
# exceed the default number of sections an object file may hold (C1128), in Debug builds above
# all. /bigobj lifts the limit. As a usage requirement of the target, it reaches every program
# built against Huira: the tests and examples here, and anyone's through find_package(huira).
# clang-cl needs no flag: it switches to the larger format by itself when it needs to.
target_compile_options(huira INTERFACE $<$<CXX_COMPILER_ID:MSVC>:/bigobj>)


set(HUIRA_DATA_DIR_BUILD "${CMAKE_CURRENT_SOURCE_DIR}/data")
set(HUIRA_DATA_DIR_INSTALL "${CMAKE_INSTALL_FULL_DATADIR}/huira/data")

target_compile_definitions(huira INTERFACE
    $<BUILD_INTERFACE:HUIRA_DEFAULT_DATA_DIR="${HUIRA_DATA_DIR_BUILD}">
)

include(CustomCondaCheck)
huira_check_conda_environment()

# Find dependencies (in order):
find_package(assimp CONFIG REQUIRED)

find_package(CFITSIO REQUIRED)

find_package(CSPICE REQUIRED)

find_package(embree CONFIG REQUIRED)

find_package(FFTW3 REQUIRED)
find_package(FFTW3f REQUIRED)
include(CustomSanitizeTargets)
huira_strip_unix_libm(FFTW3::fftw3)  # fftw has shipped '-lm' on Windows before (fftw-feedstock#74)
huira_strip_unix_libm(FFTW3::fftw3f)

find_package(glm CONFIG QUIET)
if(NOT glm_FOUND)
    find_path(GLM_INCLUDE_DIR glm/glm.hpp REQUIRED)
    add_library(glm::glm INTERFACE IMPORTED)
    target_include_directories(glm::glm INTERFACE ${GLM_INCLUDE_DIR})
endif()

find_package(libjpeg-turbo CONFIG REQUIRED)
if(TARGET libjpeg-turbo::turbojpeg)
    set(TURBOJPEG_TARGET libjpeg-turbo::turbojpeg)
else()
    set(TURBOJPEG_TARGET libjpeg-turbo::turbojpeg-static)
endif()

find_package(nlohmann_json CONFIG REQUIRED)

find_package(PNG REQUIRED)

find_package(TBB CONFIG REQUIRED)

find_package(TIFF REQUIRED)

target_link_libraries(huira INTERFACE
    assimp::assimp
    CFITSIO::CFITSIO
    CSPICE::cspice
    embree
    FFTW3::fftw3
    FFTW3::fftw3f
    glm::glm
    ${TURBOJPEG_TARGET}
    nlohmann_json::nlohmann_json
    PNG::PNG
    TBB::tbb
    TBB::tbbmalloc
    TIFF::TIFF
)
