import pytest
import serial

def pytest_addoption(parser):
    """Adds a mandatory --device command-line option to pytest."""
    parser.addoption(
        "--device",
        action="store",
        required=True,
        help="The serial device to test (e.g., /dev/ttyAC0)"
    )

@pytest.fixture(scope="module")
def ser(request):
    """
    Pytest fixture to create and manage the serial port connection.
    This runs once per test file.
    """
    device_port = request.config.getoption("--device")
    
    try:
        connection = serial.Serial(
            port=device_port,
            baudrate=9600,
            timeout=2.0 
        )
    except serial.SerialException as e:
        pytest.fail(f"Failed to open serial port {device_port}: {e}")

    yield connection

    print(f"\nClosing serial port {device_port}...")
    connection.close()