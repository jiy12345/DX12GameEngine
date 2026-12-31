add_subdirectory(Dx12Core)

add_library(EngineEcs STATIC ECS/World.cpp ECS/World.h)
target_compile_features(EngineEcs PUBLIC cxx_std_20)
target_include_directories(EngineEcs PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(EngineEcs PUBLIC /utf-8)
endif()
set_target_properties(EngineEcs PROPERTIES FOLDER "Engine")

add_library(Engine STATIC
    Core/Engine.cpp
    Core/Engine.h
    Core/EngineLogging.h
    Core/BuildConfig.h
    Platform/Window.cpp
    Platform/Window.h
    Graphics/Renderer.cpp
    Graphics/Renderer.h
)
add_library(DX12GameEngine::Engine ALIAS Engine)

target_link_libraries(Engine
    PUBLIC DX12GameEngine::Dx12Core
    PRIVATE EngineEcs d3dcompiler
)

get_target_property(engine_sources Engine SOURCES)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${engine_sources})
set_target_properties(Engine PROPERTIES FOLDER "Engine")
