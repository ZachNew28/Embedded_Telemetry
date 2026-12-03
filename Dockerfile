FROM python:3.12-slim

WORKDIR /app

COPY tools/requirements.txt .

RUN python -m pip install --no-cache-dir -r requirements.txt

COPY tools/telemetry_receiver.py .

CMD ["python", "telemetry_receiver.py", "--self-test"]