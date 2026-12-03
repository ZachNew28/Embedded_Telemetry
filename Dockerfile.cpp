FROM gcc:14

WORKDIR /app

COPY Core/Inc/telemetry_protocol.h Core/Inc/
COPY Core/Inc/mpu6050.h Core/Inc/
COPY Core/Src/telemetry_protocol.cpp Core/Src/

COPY tests/ tests/

RUN mkdir -p build

RUN g++ \
	-std=c++17 \
	-Wall \
	-Wextra \
	-Werror \
	-pedantic \
	-Itests/stubs \
	-ICore/Inc \
	Core/Src/telemetry_protocol.cpp \
	tests/test_telemetry_protocol.cpp \
	-o build/test_telemetry_protocol

CMD ["./build/test_telemetry_protocol"]
