import re
import subprocess
import time
from collections.abc import Generator
from pathlib import Path

import npet_comm_fw_lib as lib
import pytest

"""Tests for the wrapper layer of the npet_comm_fw_lib Python bindings.

Only what the bindings add is tested: names, arguments, defaults, docstrings, type conversion and
argument validation. Device behaviour is covered by the C++ tests, so no device is needed.
The connect tests use the com0com pair of the C++ workflow tests and are skipped without it.
"""

# Same pair as in tests_framework_workflow/test_workflow_fixture.h
VM_COM_PORT: int = 8
CLIENT_COM_PORT: int = 9

# Method name -> (argument name, default as shown in the signature, or None if required)
_SIGNATURES: dict[str, list[tuple[str, str | None]]] = {
    "open": [("com_port", None), ("baud_rate", "115200")],
    "connect": [("com_port", "None")],
    "close": [],
    "is_responsive": [("end_stream", "False")],
    "set_fw_ver": [("version", None)],
    "set_frequency": [("frequency", "100")],
    "set_baud_rate": [("baud_rate", "115200")],
    "generate_pulses": [("num_of_pulses", "0")],
    "set_measured_data_format": [("data_format", None)],
    "export_time_const": [("constant", "''")],
    "clear_time_const": [],
    "import_time_const": [],
    "read_single_measurement": [("channel", "1")],
    "read_measurements": [
        ("num_of_meas", "5"),
        ("channel", "1"),
        ("save_path", "None"),
    ],
}


@pytest.fixture
def npet() -> lib.npet_comm:
    """An instance with no open port."""
    return lib.npet_comm()


@pytest.fixture
def ensure_com_pair() -> None:
    """Skip the test if the virtual COM port pair cannot be opened."""
    ends: list[lib.npet_comm] = [lib.npet_comm(), lib.npet_comm()]
    try:
        for end, port in zip(ends, (VM_COM_PORT, CLIENT_COM_PORT)):
            end.open(port)
    except RuntimeError as error:
        pytest.skip(f"No COM{VM_COM_PORT}/COM{CLIENT_COM_PORT} pair: {error}")
    finally:
        for end in ends:
            end.close()


@pytest.fixture
def virtual_npet(ensure_com_pair: None) -> Generator:
    """Run the virtual machine of the CLI on the other end of the pair."""
    cli = Path(lib.__file__).parent / "NPET_comm_FW_CLI.exe"
    if not cli.is_file():
        pytest.skip("NPET_comm_FW_CLI is not built")
    process = subprocess.Popen(
        [cli, "virtual", "--com-port", str(VM_COM_PORT)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    yield
    process.kill()
    process.wait()


@pytest.mark.parametrize("name", ["__version__", "manual_text"])
def test_module_text_attributes(name) -> None:
    value: str = getattr(lib, name)
    assert isinstance(value, str) and value


def test_exposed_methods() -> None:
    public: set[str] = {name for name in dir(lib.npet_comm) if not name.startswith("_")}
    assert public == set(_SIGNATURES)


@pytest.mark.parametrize("name", _SIGNATURES)
def test_signature_and_docstring(name) -> None:
    signature, *text = getattr(lib.npet_comm, name).__doc__.strip().splitlines()
    assert any(line.strip() for line in text), "missing docstring"
    for argument, default in _SIGNATURES[name]:
        # The type annotation differs between pybind11 versions, so it isn't compared
        ending = "" if default is None else f" = {re.escape(default)}"
        assert re.search(rf"\b{argument}: [^,=]+?{ending}(, |\) ->)", signature), (
            signature
        )


def test_closed_instance(npet: lib.npet_comm) -> None:
    assert npet.is_responsive() is False
    assert npet.is_responsive(end_stream=True) is False
    assert npet.close() is True


def test_close_reports_failure_when_device_is_silent(ensure_com_pair: None) -> None:
    silent_device = lib.npet_comm()
    silent_device.open(VM_COM_PORT)
    npet = lib.npet_comm()
    npet.open(CLIENT_COM_PORT)
    assert npet.close() is False


def test_connect_to_missing_port() -> None:
    with pytest.raises(RuntimeError):
        lib.npet_comm.connect(com_port=9999)


def test_connect_cannot_auto_detect_port(ensure_com_pair: None) -> None:
    with pytest.raises(RuntimeError, match="auto-detect"):
        lib.npet_comm.connect()


def test_connect_to_silent_port(ensure_com_pair: None) -> None:
    silent_device = lib.npet_comm()
    silent_device.open(VM_COM_PORT)
    with pytest.raises(RuntimeError, match="did not respond"):
        lib.npet_comm.connect(CLIENT_COM_PORT)
    silent_device.close()


def test_connect(virtual_npet: lib.npet_comm) -> None:
    deadline = time.monotonic() + 10
    while True:
        try:
            npet = lib.npet_comm.connect(CLIENT_COM_PORT)
            break
        except RuntimeError:  # The virtual machine may still be starting
            if time.monotonic() > deadline:
                raise
    assert npet.is_responsive()
    npet.close()


@pytest.mark.parametrize("version", [1, 2, 3])
def test_fw_version_is_converted_from_int(npet: lib.npet_comm, version) -> None:
    assert npet.set_fw_ver(version=version) is None


@pytest.mark.parametrize("version", [0, 4])
def test_invalid_fw_version(npet: lib.npet_comm, version) -> None:
    with pytest.raises(ValueError):
        npet.set_fw_ver(version)


@pytest.mark.parametrize("channel", [0, 3, 257])
@pytest.mark.parametrize("method", ["read_single_measurement", "read_measurements"])
def test_invalid_channel(npet: lib.npet_comm, method, channel) -> None:
    with pytest.raises(ValueError, match="channel"):
        getattr(npet, method)(channel=channel)


@pytest.mark.parametrize("count", [0, -1])
def test_invalid_num_of_meas(npet: lib.npet_comm, count) -> None:
    with pytest.raises(ValueError, match="num_of_meas"):
        npet.read_measurements(num_of_meas=count)


@pytest.mark.parametrize(
    "path",
    [
        "",
        "folder/",
        "a<b.txt",
        "a>b.txt",
        "run:1.txt",
        'a"b.txt',
        "a|b.txt",
        "run?.txt",
        "*.txt",
    ],
)
def test_invalid_save_path(npet: lib.npet_comm, path) -> None:
    with pytest.raises(ValueError, match="save_path"):
        npet.read_measurements(save_path=path)


@pytest.mark.parametrize(
    "method, args",
    [
        ("open", ()),
        ("open", ("8",)),
        ("connect", ("8",)),
        ("set_fw_ver", ("1",)),
        ("set_frequency", ("100",)),
        ("set_measured_data_format", ()),
        ("export_time_const", (5,)),
        ("read_single_measurement", (1.5,)),
        ("read_measurements", (5, 1, 5)),
    ],
)
def test_wrong_argument_types(npet: lib.npet_comm, method, args) -> None:
    with pytest.raises(TypeError):
        getattr(npet, method)(*args)
