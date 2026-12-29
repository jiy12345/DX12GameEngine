add_subdirectory(Dx12Core)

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
    PRIVATE d3dcompiler
)

get_target_property(engine_sources Engine SOURCES)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${engine_sources})
set_target_properties(Engine PROPERTIES FOLDER "Engine")
