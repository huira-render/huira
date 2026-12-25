find_package(Catch2 CONFIG REQUIRED)

###############################
### Test Configuration List ###
###############################
# Single source of truth for all unit tests
# Just add the source file path - test name is derived from filename
set(UNIT_TESTS
    huira/assets/test_model_loader.cpp
    huira/assets/test_sphere_light.cpp
    huira/assets/test_unresolved_asteroid.cpp
    huira/assets/test_unresolved_object.cpp
    huira/assets/test_unresolved_sphere.cpp

    huira/cameras/test_camera_api.cpp
    huira/cameras/test_camera_focus.cpp
    huira/cameras/test_camera_geometry.cpp
    huira/cameras/test_camera_precompute.cpp
    huira/cameras/test_camera_settings.cpp
    huira/cameras/test_distortion.cpp
    huira/cameras/test_psf_composite.cpp
    huira/cameras/test_psf_convolver.cpp
    huira/cameras/test_psf_tables.cpp
    huira/cameras/test_measured_psf.cpp
    huira/cameras/test_pixel_convention.cpp
    huira/cameras/test_sensor_readout.cpp

    huira/core/test_rotation.cpp
    huira/core/test_spectral_conversion.cpp
    huira/core/test_time.cpp
    huira/core/test_transform.cpp

    huira/ephemeris/test_element_set_catalog.cpp
    huira/ephemeris/test_satrec.cpp
    huira/ephemeris/test_satrec_omm.cpp

    huira/geometry/test_mesh.cpp

    huira/materials/test_bsdf_contract.cpp
    huira/materials/test_cook_torrance.cpp
    huira/materials/test_diffuse_bsdfs.cpp
    huira/materials/test_material_evaluate.cpp
    huira/materials/test_material_values.cpp
    huira/materials/test_planetary_bsdfs.cpp
    huira/materials/test_sampling_utils.cpp

    huira/render/test_bounce_limit.cpp
    huira/render/test_bright_bodies.cpp
    huira/render/test_emission.cpp
    huira/render/test_indirect_sources.cpp
    huira/render/test_measured_defocus.cpp
    huira/render/test_measured_unresolved.cpp
    huira/render/test_motion_blur.cpp
    huira/render/test_look_at.cpp
    huira/render/test_motion_poses.cpp
    huira/render/test_temporal_samples.cpp
    huira/render/test_transmission.cpp
    huira/render/test_dynamic_sampling.cpp
    huira/render/test_shading_utils.cpp
    huira/render/test_observation_modes.cpp
    huira/render/test_opaque_shadows.cpp
    huira/render/test_light_leaks.cpp
    huira/render/test_lights_in_media.cpp
    huira/render/test_non_finite_radiance.cpp
    huira/render/test_object_ids.cpp
    huira/render/test_psf_switch.cpp
    huira/render/test_region_culling.cpp
    huira/render/test_set_psf_scatter.cpp
    huira/render/test_set_psf_streaks.cpp
    huira/render/test_sky_convolution.cpp
    huira/render/test_unresolved_defocus.cpp
    huira/render/test_unresolved_memory.cpp
    huira/render/test_unresolved_position.cpp
    huira/render/test_unresolved_tables.cpp

    huira/scene/test_constellation.cpp
    huira/scene/test_direct_lit_radiance.cpp
    huira/scene/test_node_rates.cpp
    huira/scene/test_pose_sources.cpp
    huira/scene/test_root_frame.cpp
    huira/scene/test_resolve_hit.cpp
    huira/scene/test_scene_inputs.cpp
    huira/scene/test_scene_deletion.cpp
    huira/scene/test_tle_position.cpp
    huira/scene/test_teme_frame.cpp

    huira/images/test_bmp_io.cpp
    huira/images/test_color_map.cpp
    huira/images/test_convolution.cpp
    huira/images/test_fits_io.cpp
    huira/images/test_hdr_io.cpp
    huira/images/test_image.cpp
    huira/images/test_image_output.cpp
    huira/images/test_jpeg_io.cpp
    huira/images/test_pixel_conversion.cpp
    huira/images/test_png_io.cpp
    huira/images/test_read_image.cpp
    huira/images/test_tga_io.cpp
    huira/images/test_tiff_io.cpp
    huira/stars/test_star_catalog.cpp

    huira/units/test_units.cpp

    reference/test_airy_reference.cpp
    reference/test_photometry_reference.cpp
)

##############################
### Coverage Configuration ###
##############################
option(HUIRA_COVERAGE "Enable code coverage reporting" OFF)
if(HUIRA_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        # GCC coverage flags
        set(COVERAGE_FLAGS --coverage -fprofile-arcs -ftest-coverage -g)
        message(STATUS "Code coverage enabled (GCC)")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        if(WIN32)
            # Clang on Windows - use source-based coverage
            set(COVERAGE_FLAGS -fprofile-instr-generate -fcoverage-mapping -g)
            message(STATUS "Code coverage enabled (Clang/Windows)")
        else()
            # Clang on Unix - can use GCC-compatible flags or source-based
            set(COVERAGE_FLAGS --coverage -g)
            message(STATUS "Code coverage enabled (Clang/Unix)")
        endif()
    else()
        message(WARNING "Code coverage not supported for ${CMAKE_CXX_COMPILER_ID}")
        set(HUIRA_COVERAGE OFF)
    endif()
endif()


########################################
### Explicit Template Instantiations ###
########################################
# This library explicitly instantiates all template classes with test types.
# This ensures coverage tools can measure template code, which would otherwise
# only show coverage for the specific instantiations used in each test.
#
# To add coverage for a new template class:
# 1. Include its header in explicit_instantiations.cpp
# 2. Add an explicit instantiation line: template class ClassName<TestSpectral, TestFloat>;

add_library(huira_test_instantiations STATIC
    explicit_instantiations.cpp
)

target_link_libraries(huira_test_instantiations 
    PUBLIC huira::huira
)

# Add coverage flags to the instantiation library
if(HUIRA_COVERAGE)
    target_compile_options(huira_test_instantiations PRIVATE ${COVERAGE_FLAGS})
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR 
       (CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT WIN32))
        target_link_libraries(huira_test_instantiations PRIVATE --coverage)
    endif()
endif()


##############################
### Test Creation Function ###
##############################
# Any sources after the first are built into the test too.
function(add_unit_test test_name source_file)
    add_executable(${test_name} ${source_file} ${ARGN})

    # Tests include shared test code, such as the independent reference in reference/, from here
    target_include_directories(${test_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    
    target_link_libraries(${test_name} 
        PRIVATE 
        huira::huira
        huira_test_instantiations
        Catch2::Catch2
        Catch2::Catch2WithMain
    )
    
    # Add coverage flags if enabled, and run the test on one thread (see coverage_one_thread.cpp)
    if(HUIRA_COVERAGE)
        target_sources(${test_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/coverage_one_thread.cpp)
        target_compile_options(${test_name} PRIVATE ${COVERAGE_FLAGS})
        
        # Only add linker flags for non-Windows Clang or GCC
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR 
           (CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT WIN32))
            target_link_libraries(${test_name} PRIVATE --coverage)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND WIN32)
            # The runtime will be automatically linked
        endif()
        
    endif()
    
    if(MSVC)
        # /wd4868: left-to-right evaluation of braced initializer lists (Catch2 internals).
        # (/bigobj comes from the huira target.)
        target_compile_options(${test_name} PRIVATE /wd4868)
    endif()
    
    # Register with CTest and configure JUnit XML output
    set(CATCH2_OUTPUT_DIR "${CMAKE_BINARY_DIR}/test-results")
    add_test(NAME ${test_name} 
             COMMAND ${test_name} -r junit -o "${CATCH2_OUTPUT_DIR}/${test_name}.xml")
    
    # Set test labels for filtering
    set_tests_properties(${test_name} PROPERTIES LABELS "unit")
    
    # Add to a target group for convenience
    if(TARGET all_unit_tests)
        add_dependencies(all_unit_tests ${test_name})
    else()
        add_custom_target(all_unit_tests DEPENDS ${test_name})
    endif()
endfunction()


#############################
### Create All Unit Tests ###
#############################
# Create the test-results directory
set(CATCH2_OUTPUT_DIR "${CMAKE_BINARY_DIR}/test-results")
file(MAKE_DIRECTORY ${CATCH2_OUTPUT_DIR})

foreach(source_file ${UNIT_TESTS})
    # Extract test name from filename (without extension)
    get_filename_component(test_name ${source_file} NAME_WE)
    
    # Create the test
    add_unit_test(${test_name} ${source_file})
endforeach()

# test_cook_torrance checks that the generated albedo table is as up to date as the sources it is
# built from, which it reads from the source tree (see tools/build_cook_torrance_albedo):
target_compile_definitions(test_cook_torrance PRIVATE HUIRA_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_include_directories(test_cook_torrance PRIVATE ${PROJECT_SOURCE_DIR}/tools)

# Two source files that both include all of Huira, in one test: it doesn't link if a header
# defines anything that isn't a template, constexpr or inline (see test_translation_units.cpp).
add_unit_test(test_translation_units
    huira/test_translation_units.cpp
    huira/translation_units_other.cpp
)

# Vallado's reference SGP4, vendored in include/huira_impl/third_party/sgp4/, against his own
# verification cases and output (third_party/sgp4/). Two source files, like
# test_translation_units: it doesn't link if the SGP4 wrapper leaves anything defined twice.
add_unit_test(test_sgp4
    third_party/test_sgp4.cpp
    third_party/sgp4_other.cpp
)
target_compile_definitions(test_sgp4 PRIVATE
    HUIRA_SGP4_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/third_party/sgp4"
)

# SatRec, against the same verification cases, read from TLEs, from OMMs made from them, and as a
# catalog
foreach(test_name test_satrec test_satrec_omm test_element_set_catalog)
    target_compile_definitions(${test_name} PRIVATE
        HUIRA_SGP4_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/third_party/sgp4"
    )
endforeach()

# These tests start threads of their own, which coverage_one_thread.cpp's limit on TBB doesn't
# reach. They count coverage atomically, so that no count is lost. The other tests don't, as atomic
# counters make the ones that render take 4 to 5 times as long. Add any test that uses std::thread.
if(HUIRA_COVERAGE AND (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR
   (CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT WIN32)))
    foreach(test_name test_satrec test_sensor_readout)
        target_compile_options(${test_name} PRIVATE -fprofile-update=atomic)
    endforeach()
endif()


#############################
### Coverage Target Setup ###
#############################
if(HUIRA_COVERAGE)
    set(COVERAGE_OUTPUT_DIR "${CMAKE_BINARY_DIR}/coverage")
    file(MAKE_DIRECTORY ${COVERAGE_OUTPUT_DIR})
    
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        find_program(LCOV_EXECUTABLE lcov)
        find_program(GENHTML_EXECUTABLE genhtml)
        
        if(LCOV_EXECUTABLE AND GENHTML_EXECUTABLE)
            # The tests run through CTest, each on one thread (see coverage_one_thread.cpp), as many
            # at once as there are cores. CTest writes each one's JUnit XML as add_unit_test()
            # registers it, prints how long each took, and stops any that runs past
            # HUIRA_COVERAGE_TEST_TIMEOUT, naming it, rather than leaving the job to hang silently
            # until CI's own limit ends it. USES_TERMINAL has Ninja print each line as it comes,
            # rather than all of them once the target is done.
            cmake_host_system_information(RESULT HUIRA_COVERAGE_JOBS QUERY NUMBER_OF_LOGICAL_CORES)
            set(HUIRA_COVERAGE_TEST_TIMEOUT 1800 CACHE STRING
                "Seconds any one test may run in the coverage target")
            add_custom_target(coverage
                COMMAND ${LCOV_EXECUTABLE} --directory . --zerocounters
                COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure -L unit
                        --parallel ${HUIRA_COVERAGE_JOBS} --timeout ${HUIRA_COVERAGE_TEST_TIMEOUT}
                COMMAND ${LCOV_EXECUTABLE} --directory . --capture
                        --include '${CMAKE_SOURCE_DIR}/include/*' --output-file coverage.info
                COMMAND ${LCOV_EXECUTABLE} --extract coverage.info
                    '${CMAKE_SOURCE_DIR}/include/*'
                    --output-file coverage_filtered.info
                COMMAND ${GENHTML_EXECUTABLE} coverage_filtered.info --output-directory ${COVERAGE_OUTPUT_DIR}
                WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
                COMMENT "Generating GCC code coverage report"
                DEPENDS all_unit_tests
                USES_TERMINAL
            )
            
            message(STATUS "GCC coverage target created. Run 'cmake --build . --target coverage'")
        else()
            message(WARNING "lcov and/or genhtml not found. Coverage target not available.")
        endif()
        
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        find_program(LLVM_PROFDATA_EXECUTABLE llvm-profdata)
        find_program(LLVM_COV_EXECUTABLE llvm-cov)
        
        if(LLVM_PROFDATA_EXECUTABLE AND LLVM_COV_EXECUTABLE)
            # Build list of all test executables from UNIT_TESTS
            set(TEST_EXECUTABLES "")
            foreach(source_file ${UNIT_TESTS})
                get_filename_component(test_name ${source_file} NAME_WE)
                list(APPEND TEST_EXECUTABLES $<TARGET_FILE:${test_name}>)
            endforeach()
            
            add_custom_target(coverage
                COMMAND ${CMAKE_COMMAND} -E env "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/coverage.profraw" ctest --output-on-failure
                COMMAND ${LLVM_PROFDATA_EXECUTABLE} merge -sparse ${CMAKE_BINARY_DIR}/coverage.profraw -o ${CMAKE_BINARY_DIR}/coverage.profdata
                COMMAND ${LLVM_COV_EXECUTABLE} show ${TEST_EXECUTABLES} --format=html --output-dir=${COVERAGE_OUTPUT_DIR} --instr-profile=${CMAKE_BINARY_DIR}/coverage.profdata
                WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
                COMMENT "Generating Clang code coverage report"
                DEPENDS all_unit_tests
            )
            
            message(STATUS "Clang coverage target created. Run 'cmake --build . --target coverage'")
        else()
            message(WARNING "llvm-profdata and/or llvm-cov not found. Coverage target not available.")
        endif()
    endif()
endif()


###########################
### Convenience Targets ###
###########################
# Run all unit tests
add_custom_target(run_unit_tests
    COMMAND ctest --output-on-failure -L unit
    DEPENDS all_unit_tests
    COMMENT "Running all unit tests"
)

# Test with verbose output
add_custom_target(test_verbose
    COMMAND ctest --output-on-failure --verbose -L unit
    DEPENDS all_unit_tests
    COMMENT "Running tests with verbose output"
)

# Quick test run for development
add_custom_target(test_quick
    COMMAND ctest --output-on-failure -L unit --parallel
    DEPENDS all_unit_tests
    COMMENT "Running tests in parallel (quick)"
)
