cmake_minimum_required(VERSION 3.13)
project( tschema_test C )
set( CMAKE_C_STANDARD 11 )

if( NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY )
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
endif()
message("!!! Image output directory: " ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

set( ENV{PATH} "${GNU_RM_INSTALL_DIR}/bin:$ENV{PATH}" )

# Test target 

add_executable( bin_c_test )
target_compile_options( bin_c_test PRIVATE -Wall --coverage -O0 )
target_compile_definitions( bin_c_test PRIVATE tsch_size_t=uint32_t )
target_link_options( bin_c_test PRIVATE --coverage )
target_link_libraries( bin_c_test PRIVATE m )

target_include_directories( bin_c_test PRIVATE . ../src )
target_sources( bin_c_test PRIVATE 
	../src/tschema_iterator.c
	../src/tschema_treeiter.c
	../src/tschema_flaterator.c
	test_buf.c test_flater.c test_allitems.c testmain.c
	tschema_device_info_schema.c tschema_allitems_schema.c
	)

enable_testing()
add_test( NAME bin_c_test COMMAND bin_c_test )

find_program( GCOVR_EXECUTABLE gcovr )
if( GCOVR_EXECUTABLE )
    get_filename_component( REPOSITORY_ROOT "${CMAKE_SOURCE_DIR}/../../.." REALPATH )
    get_filename_component( CODEC_SOURCE_DIR "${CMAKE_SOURCE_DIR}/../src" REALPATH )
    add_custom_target( coverage
        COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR} --output-on-failure -V
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_SOURCE_DIR}/reports/bin_c_test
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_SOURCE_DIR}/reports/bin_c_test
        COMMAND ${GCOVR_EXECUTABLE}
            --root ${REPOSITORY_ROOT}
            --object-directory ${CMAKE_BINARY_DIR}
            --filter ${CODEC_SOURCE_DIR}
            --html-details
            --html-title "SchemaTools C codec coverage"
            --delete
            --output ${CMAKE_SOURCE_DIR}/reports/bin_c_test/index.html
            ${CMAKE_BINARY_DIR}
        DEPENDS bin_c_test
        WORKING_DIRECTORY ${REPOSITORY_ROOT}
        COMMENT "Running C tests and generating the gcovr HTML coverage report"
        VERBATIM
        )
else()
    message( STATUS "gcovr not found: install it to enable the coverage target" )
endif()
