#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl/filesystem.h>
#include "framework/NPET_comm.h"
#include "framework/helper_func.h"
#include "git_tag.h"
#include "manual_data.h"

namespace py = pybind11;

///
/// Convert a channel number from Python to the Channel enum.
static Channel toChannel(const int CHANNEL) {
    if (CHANNEL != 1 && CHANNEL != 2) {
        throw py::value_error("channel must be 1 or 2");
    }
    return static_cast<Channel>(CHANNEL);
}

///
/// Python library with bindings for the NPET communication FW.
PYBIND11_MODULE(npet_comm_fw_lib, m) {
    m.doc() = "Python bindings for the NPET communication FW";
    m.attr("__version__") = GIT_TAG;
    m.attr("manual_text") = manual_text;

    py::class_<NPETComm>(m, "NPETComm", R"doc(Serial connection to NPET device.)doc")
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
            .def("is_responsive", &NPETComm::isResponsive, py::arg("end_stream") = false,
                 "Return True if the NPET responds. Set end_stream to also accept the end of a measurement stream.")
            .def("set_fw_ver",
                 [](NPETComm &self, const int VERSION) { self.setFWVer(FWVersion(VERSION)); },
                 py::arg("version"),
                 "Set the firmware version: 1 = original, 2 = AD revision, 3 = virtual.")
            .def("set_frequency", &NPETComm::setFrequency, py::arg("frequency") = 100,
                 "Set the pulse generation frequency in Hz. Returns True on success.")
            .def("set_baud_rate", &NPETComm::setBaudRate, py::arg("baud_rate") = DEFAULT_BAUD_RATE,
                 "Set the baud rate. Do not disconnect the device during the change. Returns True on success.")
            .def("generate_pulses", &NPETComm::generatePulses, py::arg("num_of_pulses") = 0,
                 "Generate pulses: -1 for infinite, 0 to stop. Returns True on success.")
            .def("set_measured_data_format", &NPETComm::setMeasuredDataFormat, py::arg("data_format"),
                 "Set the measured data format: 0 = binary, 1 = ASCII. Returns True on success.")
            .def("export_time_const", &NPETComm::exportTimeConstantRaw, py::arg("constant") = "",
                 "Save a time constant string (max 28 characters) to the NPET. Returns True on success.")
            .def("clear_time_const", &NPETComm::clearTimeConstant,
                 "Clear the time constant saved in the NPET. Returns True on success.")
            .def("import_time_const", &NPETComm::importTimeConstantRaw,
                 "Return the time constant saved in the NPET as a string.")
            .def("read_single_measurement",
                 [](NPETComm &self, const int CHANNEL) {
                     return self.readSingleMeasurementRaw(toChannel(CHANNEL));
                 },
                 py::arg("channel") = 1,
                 "Return one measurement from channel 1 or 2 as a string, empty if none was read.")
            .def("read_measurements",
                 [](NPETComm &self, const int NUM_OF_MEAS, const int CHANNEL,
                    const std::optional<std::filesystem::path> &save_path) {
                     if (NUM_OF_MEAS <= 0) {
                         throw py::value_error("num_of_meas must be positive");
                     }
                     if (save_path) {
                         if (const std::string NAME = save_path->filename().string();
                             NAME.empty() || NAME.find_first_of(R"(<>:"|?*)") != std::string::npos) {
                             throw py::value_error("save_path is not a valid file path");
                         }
                     }
                     self.readBatchMeasurements(MeasContext{
                         .num_of_meas = NUM_OF_MEAS,
                         .save_path = save_path,
                         .channel = toChannel(CHANNEL),
                     });
                 },
                 py::arg("num_of_meas") = 5, py::arg("channel") = 1, py::arg("save_path") = py::none(),
                 "Read a batch of measurements from channel 1 or 2. They are kept only if save_path (a file) is given.");
}
