cmake_minimum_required(VERSION 3.20)
project(Dx12CoreConsumer LANGUAGES CXX)

set(ENGINE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "DX12GameEngine checkout")
add_subdirectory("${ENGINE_ROOT}/Source/Dx12Core"
                 "${CMAKE_CURRENT_BINARY_DIR}/deps/dx12core" EXCLUDE_FROM_ALL)

foreach(unexpected IN ITEMS EngineEcs Engine DX12GameEngine::Engine BasicSample EngineBenchmark)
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

# 실패 주입은 이 독립 테스트 빌드에서만 활성화한다.
target_compile_definitions(Dx12Core PRIVATE DX12_FRAME_TESTS DX12_DESCRIPTOR_TESTS)
target_include_directories(Dx12Core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(submissions Submissions.cpp)
target_link_libraries(submissions PRIVATE DX12GameEngine::Dx12Core)
add_test(NAME Submissions COMMAND submissions)
set_tests_properties(Submissions PROPERTIES TIMEOUT 30)

add_executable(descriptor_ownership DescriptorOwnership.cpp)
target_link_libraries(descriptor_ownership PRIVATE DX12GameEngine::Dx12Core)
add_test(NAME DescriptorOwnership COMMAND descriptor_ownership)
set_tests_properties(DescriptorOwnership PROPERTIES TIMEOUT 30)
