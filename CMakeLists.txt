cmake_minimum_required(VERSION 3.16)
project(otel_standalone_client LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_PREFIX_PATH)
  set(CMAKE_PREFIX_PATH "/home/shashi/otel-new/docker1/install")
endif()

find_package(opentelemetry-cpp CONFIG REQUIRED)

add_executable(otel_standalone_client 
	telemetry_counters.cpp
#	snx_telemetry_agg.cpp  
	main.cpp
)

target_link_libraries(otel_standalone_client PRIVATE
  opentelemetry-cpp::sdk
  opentelemetry-cpp::logs
  opentelemetry-cpp::metrics
  opentelemetry-cpp::resources
  opentelemetry-cpp::otlp_grpc_log_record_exporter
  opentelemetry-cpp::otlp_grpc_metrics_exporter
)

