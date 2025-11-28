FROM python:3.9-slim

WORKDIR /app

# Install dependencies
RUN pip install -r ../../requirements.txt

# Copy your script
COPY modbus.py .

# Run the script
CMD ["python", "-u", "modbus.py"]