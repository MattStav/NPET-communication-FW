# NPET_comm_FW test suite

This is the test suite for the NPET communication firmware. 
The tests are designed to verify the functionality of the firmware and 
ensure that it behaves as expected under various conditions.

The tests are built using the Google Test framework and
can be run using the CMake build system.

### Coverage
The `generate_coverage.ps1` script in the repository root generates the coverage report.
It only collects the results: it does not build or run the tests.

1. Install gcovr: `python -m pipx install gcovr`
2. Configure the project in the `cmake-build-debug-w-coverage` directory
   with `-DENABLE_COVERAGE=ON`.
3. Build the project and run the tests.
4. Run the script from PowerShell: 
``` shell
.\generate_coverage.ps1
```

The report is written to `coverage_html/index.html`.
Set `-DBUILD_WORKFLOW_TESTS=ON` in the configuration to include the workflow tests in the coverage.

### Workflow Tests
The workflow tests are designed to test the end-to-end functionality of the FW.
For this purpose they require virtual COM port pairs, 
to which the FW can connect and communicate with Virtual Machine NPET.
Third party software such as com0com can be used to create virtual COM port pairs.
If virtual COM port pairs are not available, 
the workflow tests can be disabled in configuration via:
`-DBUILD_WORKFLOW_TESTS=OFF`.