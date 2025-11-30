FROM python:3.10-slim

WORKDIR /app

RUN pip install pymodbus[serial] pyserial influxdb-client

COPY modbus.py .
COPY modbus_mock_client.py .