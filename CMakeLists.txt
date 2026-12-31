cmake_minimum_required(VERSION 3.20)
project(DX12GameEngine VERSION 0.1.0 LANGUAGES CXX)

# C++ 표준 설정
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 출력 디렉토리 설정
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Lib)

# Configuration별 출력 디렉토리
foreach(CONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${CONFIG} CONFIG_UPPER)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} ${CMAKE_BINARY_DIR}/Bin/${CONFIG})
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CONFIG_UPPER} ${CMAKE_BINARY_DIR}/Lib/${CONFIG})
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CONFIG_UPPER} ${CMAKE_BINARY_DIR}/Lib/${CONFIG})
endforeach()

# Windows 플랫폼 확인
if(NOT WIN32)
    message(FATAL_ERROR "This project requires Windows (DirectX 12)")
endif()

# Visual Studio 설정
if(MSVC)
    # Configuration별 설정
    # Debug
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /MDd /Zi /Od")
    add_compile_definitions("$<$<CONFIG:Debug>:_DEBUG;DX12_DEBUG>")

    # Release
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /MD /O2 /Ob2")
    add_compile_definitions($<$<CONFIG:Release>:NDEBUG>)

    # Profile (Release 기반)
    set(CMAKE_CXX_FLAGS_PROFILE "${CMAKE_CXX_FLAGS_RELEASE}")
    set(CMAKE_EXE_LINKER_FLAGS_PROFILE "${CMAKE_EXE_LINKER_FLAGS_RELEASE}")
    set(CMAKE_SHARED_LINKER_FLAGS_PROFILE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE}")
    add_compile_definitions("$<$<CONFIG:Profile>:NDEBUG;PROFILE_BUILD>")

    # Configuration 타입에 Profile 추가
    if(NOT "Profile" IN_LIST CMAKE_CONFIGURATION_TYPES)
        list(APPEND CMAKE_CONFIGURATION_TYPES Profile)
        set(CMAKE_CONFIGURATION_TYPES "${CMAKE_CONFIGURATION_TYPES}" CACHE STRING
            "Available build configurations"
            FORCE)
    endif()
endif()

# 서브 프로젝트
add_subdirectory(Source)
add_subdirectory(Samples)
add_subdirectory(Benchmarks)

if(MSVC)
    foreach(target IN ITEMS EngineEcs Engine BasicSample EngineBenchmark)
        target_compile_options(${target} PRIVATE /W4 /MP)
    endforeach()
endif()

# IDE에서 폴더 구조 사용
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(DX12_ENGINE_TESTS "Build engine policy tests" OFF)
if(DX12_ENGINE_TESTS)
    enable_testing()
    add_executable(ecs_core Tests/EcsCore.cpp)
    target_link_libraries(ecs_core PRIVATE EngineEcs)
    if(MSVC)
        target_compile_options(ecs_core PRIVATE /W4)
    endif()
    add_test(NAME EcsCore COMMAND ecs_core)
    set_tests_properties(EcsCore PROPERTIES TIMEOUT 30)

    add_executable(engine_logging WIN32 Tests/Logging.cpp)
    target_compile_definitions(engine_logging PRIVATE TEST_ENGINE_POLICY)
    target_link_libraries(engine_logging PRIVATE DX12GameEngine::Engine)
    add_test(NAME EngineLogging COMMAND engine_logging)

    target_compile_definitions(Dx12Core PRIVATE DX12_FRAME_TESTS DX12_DESCRIPTOR_TESTS)
    target_include_directories(Dx12Core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Dx12CoreConsumer")
    add_executable(renderer_shutdown Tests/RendererShutdown.cpp)
    target_link_libraries(renderer_shutdown PRIVATE DX12GameEngine::Engine)
    add_test(NAME RendererShutdown COMMAND renderer_shutdown
             WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    set_tests_properties(RendererShutdown PROPERTIES TIMEOUT 30)
endif()
