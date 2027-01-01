include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)


# Tests for the NPET comm FW framework
file(GLOB_RECURSE NPET_FRAMEWORK_TESTS_FILES "tests_framework/*.cpp")
add_executable(NPET_comm_FW_framework_tests
        ${NPET_FRAMEWORK_TESTS_FILES}
)
target_compile_definitions(NPET_comm_FW_framework_tests PRIVATE
        SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_OFF
)
target_link_libraries(NPET_comm_FW_framework_tests PRIVATE
        NPET_comm_FW_framework_silent
        GTest::gmock
        GTest::gtest_main
)
gtest_discover_tests(NPET_comm_FW_framework_tests)


# Tests for the NPET comm FW virtual machine module
file(GLOB_RECURSE NPET_VM_TESTS_FILES "tests_virtual_machine/*.cpp")
file(GLOB_RECURSE NPET_VM_MODULE_FILES "${CMAKE_SOURCE_DIR}/src/virtual_machine/*.cpp")
add_executable(NPET_comm_FW_vm_tests
        ${NPET_VM_TESTS_FILES}
        ${NPET_VM_MODULE_FILES}
)
target_include_directories(NPET_comm_FW_vm_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/src/virtual_machine
)
target_compile_definitions(NPET_comm_FW_vm_tests PRIVATE
        SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_OFF
)
target_link_libraries(NPET_comm_FW_vm_tests PRIVATE
        NPET_comm_FW_framework_silent
        GTest::gmock
        GTest::gtest_main
)
gtest_discover_tests(NPET_comm_FW_vm_tests)


# Workflow tests: framework + virtual machine module, talking to each other over a real
# com0com virtual null-modem COM port pair provisioned ahead of time.
# Requires com0com to be installed; disable with -DBUILD_WORKFLOW_TESTS=OFF on
# environments (e.g. CI) where that isn't available.
option(BUILD_WORKFLOW_TESTS "Build workflow tests requiring com0com virtual COM ports" ON)
if(BUILD_WORKFLOW_TESTS)
    file(GLOB_RECURSE NPET_WORKFLOW_TESTS_FILES "tests_framework_workflow/*.cpp")
    add_executable(NPET_comm_FW_workflow_tests
            ${NPET_WORKFLOW_TESTS_FILES}
            ${NPET_VM_MODULE_FILES}
    )
    target_include_directories(NPET_comm_FW_workflow_tests PRIVATE
            ${CMAKE_SOURCE_DIR}/src/virtual_machine
    )
    target_compile_definitions(NPET_comm_FW_workflow_tests PRIVATE
            SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_OFF
    )
    target_link_libraries(NPET_comm_FW_workflow_tests PRIVATE
            NPET_comm_FW_framework_silent
            GTest::gmock
            GTest::gtest_main
    )
    gtest_discover_tests(NPET_comm_FW_workflow_tests)
endif()


# Tests for the Python bindings, run by ctest along with the C++ tests
add_test(NAME NPET_comm_FW_python_tests
        COMMAND ${Python3_EXECUTABLE} -m pytest ${CMAKE_CURRENT_SOURCE_DIR}/tests_python -v
)
set_tests_properties(NPET_comm_FW_python_tests PROPERTIES
        ENVIRONMENT "PYTHONPATH=${CMAKE_BINARY_DIR}"
)


option(ENABLE_COVERAGE "Enable coverage reporting" OFF)
if(ENABLE_COVERAGE)
    function(enable_coverage target)
        target_compile_options(${target} PRIVATE
                -O0
                -g
                --coverage
        )
        target_link_options(${target} PRIVATE
                --coverage
        )
    endfunction()
    enable_coverage(NPET_comm_FW_framework_tests)
    enable_coverage(NPET_comm_FW_framework_silent)
    enable_coverage(NPET_comm_FW_vm_tests)
    enable_coverage(npet_comm_fw_lib)
    if(BUILD_WORKFLOW_TESTS)
        enable_coverage(NPET_comm_FW_workflow_tests)
    endif()
endif()