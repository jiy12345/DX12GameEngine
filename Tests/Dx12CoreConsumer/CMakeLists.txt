cmake_minimum_required(VERSION 3.20)
project(Dx12CoreConsumer LANGUAGES CXX)

set(ENGINE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "DX12GameEngine checkout")
add_subdirectory("${ENGINE_ROOT}/Source/Dx12Core"
                 "${CMAKE_CURRENT_BINARY_DIR}/deps/dx12core" EXCLUDE_FROM_ALL)

foreach(unexpected IN ITEMS Engine DX12GameEngine::Engine BasicSample EngineBenchmark)
    if(TARGET ${unexpected})
        message(FATAL_ERROR "Unexpected engine target: ${unexpected}")
    endif()
endforeach()

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE DX12GameEngine::Dx12Core)

enable_testing()
add_test(NAME Consumer COMMAND consumer)
add_executable(external_logging WIN32 ../Logging.cpp)
target_link_libraries(external_logging PRIVATE DX12GameEngine::Dx12Core)
add_test(NAME ExternalLogging COMMAND external_logging)
