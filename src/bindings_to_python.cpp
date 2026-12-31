#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "framework/NPET_comm.h"
#include "framework/helper_func.h"
#include "git_tag.h"
#include "manual_data.h"

namespace py = pybind11;

///
/// Python library with bindings for the NPET communication FW.
PYBIND11_MODULE(npet_comm_fw_lib, m) {
    m.doc() = "Python bindings for the NPET communication FW";
    m.attr("__version__") = GIT_TAG;
    m.attr("manual_text") = manual_text;

    // TODO: Add documentation to the function itself and all its input arguments
    py::class_<NPETComm>(m, "npet_comm")
            .def(py::init<>())
            .def("open",
                 [](NPETComm &self, const int COM_PORT, const int BAUD_RATE) {
                     self.ser.openCommunication(COM_PORT, BAUD_RATE);
                 },
                 py::arg("com_port"), py::arg("baud_rate") = DEFAULT_BAUD_RATE,
                 R"doc(Open serial communication with the NPET.

                Args:
                    com_port: COM port number (e.g. 8 for COM8).
                    baud_rate: Baud rate of the serial connection.
                )doc")
            .def_static("connect",
                        [](std::optional<int> com_port) {
                            if (!com_port) {
                                const std::vector<std::string> PORTS = getComPorts();
                                if (PORTS.size() != 1) {
                                    throw std::runtime_error("Cannot auto-detect the COM port, pass com_port");
                                }
                                com_port = extractComPortNumber(PORTS.front());
                            }
                            auto npet = std::make_unique<NPETComm>();
                            npet->ser.openCommunication(*com_port, DEFAULT_BAUD_RATE);
                            if (!npet->isResponsive()) {
                                throw std::runtime_error("NPET not responding!");
                            }
                            npet->detectFWVer();
                            return npet;
                        },
                        py::arg("com_port") = py::none(),
                        R"doc(Create an NPET connection, check that it responds and detect its firmware version.

                        Args:
                            com_port: COM port number (e.g. 8 for COM8). Auto-detected if there is only one port.

                        Returns:
                            A connected npet_comm instance.

                        Raises:
                            RuntimeError: If the port cannot be auto-detected or opened, or the NPET does not respond.
                        )doc")
            .def("close", &NPETComm::closeCommunication,
                 "Reset the baud rate to default if possible and close the serial communication.")
            .def("is_connected", &NPETComm::isResponsive)
            .def("set_fw_ver", &NPETComm::setFWVer)
            .def("set_frequency", &NPETComm::setFrequency)
            .def("set_baud_rate", &NPETComm::setBaudRate)
            .def("generate_pulses", &NPETComm::generatePulses)
            .def("set_measured_data_format", &NPETComm::setMeasuredDataFormat)
            .def("export_time_constant", &NPETComm::exportTimeConstantRaw)
            .def("clear_time_constant", &NPETComm::clearTimeConstant)
            .def("import_time_constant", &NPETComm::importTimeConstantRaw)
            .def("read_single_measurement", &NPETComm::readSingleMeasurementRaw)
            .def("read_measurements", &NPETComm::readBatchMeasurements);
}
