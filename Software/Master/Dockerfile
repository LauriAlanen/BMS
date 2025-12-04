FROM python:3.10-slim

WORKDIR /app

RUN apt-get update && apt-get install -y iputils-ping

RUN pip install streamlit pymodbus influxdb-client pyserial

COPY dashboard.py .
COPY bms_driver.py .

EXPOSE 8501

HEALTHCHECK CMD curl --fail http://gitlab.:8501/_stcore/health || exit 1

CMD ["streamlit", "run", "dashboard.py", "--server.port=8501", "--server.address=0.0.0.0"]