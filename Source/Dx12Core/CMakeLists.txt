# 외부 앱도 이 디렉터리만 add_subdirectory로 가져올 수 있다.
if(NOT WIN32)
    message(FATAL_ERROR "Dx12Core requires Windows")
endif()

get_filename_component(source_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

add_library(Dx12Common STATIC
    "${source_root}/Utils/Logger.cpp"
    "${source_root}/Utils/Logger.h"
)
add_library(DX12GameEngine::Common ALIAS Dx12Common)

target_include_directories(Dx12Common PUBLIC "${source_root}")
target_compile_features(Dx12Common PUBLIC cxx_std_20)
# Logger.cpp는 Windows.h 앞에서 두 매크로를 직접 정의한다.
target_compile_definitions(Dx12Common
    PUBLIC UNICODE _UNICODE
    INTERFACE WIN32_LEAN_AND_MEAN NOMINMAX
)
if(MSVC)
    target_compile_options(Dx12Common PUBLIC /utf-8)
endif()

add_library(Dx12Core STATIC
    "${source_root}/Graphics/Device.cpp"
    "${source_root}/Graphics/Device.h"
    "${source_root}/Graphics/CommandQueue.cpp"
    "${source_root}/Graphics/CommandQueue.h"
    "${source_root}/Graphics/CommandListManager.cpp"
    "${source_root}/Graphics/CommandListManager.h"
    "${source_root}/Graphics/DescriptorHeap.cpp"
    "${source_root}/Graphics/DescriptorHeap.h"
    "${source_root}/Graphics/DescriptorHeapManager.cpp"
    "${source_root}/Graphics/DescriptorHeapManager.h"
    "${source_root}/Graphics/SwapChain.cpp"
    "${source_root}/Graphics/SwapChain.h"
)
add_library(DX12GameEngine::Dx12Core ALIAS Dx12Core)

target_link_libraries(Dx12Core PUBLIC
    DX12GameEngine::Common d3d12 dxgi dxguid
)

foreach(target IN ITEMS Dx12Common Dx12Core)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /MP)
    endif()
    get_target_property(target_sources_list ${target} SOURCES)
    source_group(TREE "${source_root}" FILES ${target_sources_list})
    set_target_properties(${target} PROPERTIES FOLDER "Engine")
endforeach()
