import time

def test_uart_echo(ser):
    """
    Tests the firmware's echo functionality.
    It sends a string and verifies that the device
    echos it back with the correct prefix.
    """
    test_string = "hello"
    expected_response = f"STM32 Received: {test_string}"

    ser.flushInput() 

    print(f"\nSending: '{test_string}\\n'")
    ser.write(f"{test_string}\n".encode('ascii'))

    print(f"Waiting for echo...")
    response_bytes = ser.readline()
    response_str = response_bytes.decode('ascii')
    print(f"Received: '{response_str}'")

    assert response_str == expected_response