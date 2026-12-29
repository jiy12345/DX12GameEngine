# Dx12Core의 CMake 타깃과 의존성 전파

## 목차

[개요](#개요) · [소스 소유권](#소스-소유권) · [전파 범위](#전파-범위) · [외부 소비 예시](#외부-소비-예시) · [검증](#검증) · [참고 자료](#참고-자료)

## 개요

[E01](../Structure/Project/Dx12Core/2026-12-29-E01-타깃분리.md) 타깃 분리 · [#89](https://github.com/jiy12345/DX12GameEngine/issues/89) · [엔진 측 검증 결과와 사용법](../Usage/Dx12Core.md)

```text
BasicSample ───────┐
                   ├─ Engine ─┬─ d3dcompiler
EngineBenchmark ───┘          │
                              └─ Dx12Core ─┬─ Dx12Common
외부 앱 ──────────────────────────┘         └─ d3d12, dxgi, dxguid
```

왼쪽에서 오른쪽으로 빌드에 필요한 타깃을 따라간다. 외부 앱에서 Device를 생성하려면 장치 구현과 DX12 라이브러리가 필요하다. 게임 루프와 삼각형 셰이더 컴파일은 Engine 경로에만 둔다. SwapChain을 포함해도 외부 앱이 직접 초기화하기 전에는 창이 필요 없다.

## 소스 소유권

CMake 타깃은 소스 파일과 그 파일의 컴파일 조건을 묶는다. 같은 cpp를 두 정적 라이브러리에 등록하면 두 번 컴파일될 수 있다. 최종 링크에서 필요한 오브젝트만 선택되면 이 실수가 빌드 성공에 가려진다.

기준 f3eb253의 [Engine 소스 수집](../../Source/CMakeLists.txt)은 Graphics와 Utils 전체를 포함한다. E01에서는 Logger.cpp를 Dx12Common에, 장치·큐·목록 관리자·힙·힙 관리자·스왑체인을 Dx12Core에, Engine·Window·Renderer를 Engine에만 명시한다. 별칭은 기존 타깃의 다른 이름이므로 같은 구현을 다시 컴파일하지 않는다.

## 전파 범위

| 타깃 | 소비자에게 공개할 내용 | 내부에 둘 내용 |
|---|---|---|
| DX12GameEngine::Common | Source 경로, C++20, UNICODE, _UNICODE, WIN32_LEAN_AND_MEAN, NOMINMAX, MSVC /utf-8 | Logger.cpp |
| DX12GameEngine::Dx12Core | Common, d3d12, dxgi, dxguid | Graphics 구현 6개 |
| DX12GameEngine::Engine | Dx12Core | 엔진 구현 3개, d3dcompiler 링크 의존성 |

PUBLIC 요구사항은 타깃 자신과 그 타깃을 링크하는 소비자에 적용된다. 예를 들어 외부 앱은 Dx12Core만 지정해도 Common의 헤더 경로를 받는다. MSVC /W4와 /MP는 PRIVATE으로 적용해 외부 앱의 경고 및 병렬 컴파일 정책을 유지한다.

정적 라이브러리의 PRIVATE 링크 의존성도 그 구현을 사용하는 최종 실행 파일의 링크에 필요할 수 있다. BasicSample에서는 Renderer가 D3DCompileFromFile을 호출한다. 외부 앱에서는 Engine으로 가는 의존 관계가 없어 d3dcompiler를 요구하지 않는다.

## 외부 소비 예시

아래는 독립 소비자의 핵심 설정이다. ENGINE_ROOT는 엔진 checkout의 절대 경로다.

```cmake
if(NOT TARGET DX12GameEngine::Dx12Core)
    add_subdirectory("${ENGINE_ROOT}/Source/Dx12Core"
                     "${CMAKE_CURRENT_BINARY_DIR}/deps/dx12core"
                     EXCLUDE_FROM_ALL)
endif()
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE DX12GameEngine::Dx12Core)
```

EXCLUDE_FROM_ALL을 사용해도 consumer에 필요한 두 라이브러리는 의존 관계에 따라 빌드된다. 엔진 루트를 추가하지 않으므로 소비자가 구성과 출력 위치를 정한다. 같은 빌드에서 도구 집합과 런타임 라이브러리를 맞춘다.

소비자의 main.cpp 예시다. 실제 테스트에서는 CommandQueue까지 생성한다. Device의 생성자와 소멸자는 Device.cpp에서 정의되므로 GPU를 초기화하지 않고도 링크를 검사할 수 있다.

```cpp
#include <Graphics/Device.h>

int main()
{
    DX12GameEngine::Device device;
    return 0;
}
```

## 검증

1. 외부 앱에서 Graphics/Device.h를 포함하고 Device 객체를 생성해 생성자와 소멸자를 링크한다. 빈 main만으로는 라이브러리 심볼을 검사할 수 없다.
2. 생성된 프로젝트에서 Source의 cpp별 소유 타깃을 확인한다. Logger.cpp가 두 곳에 나타나면 링크가 성공해도 실패다.
3. 두 구성에서 외부 프로젝트 목록과 링크 입력을 검사한다. Engine, 샘플, 벤치마크가 생성되거나 d3dcompiler가 유입되면 의존 방향을 확인한다.

Source 전체를 공개하므로 상위 헤더도 검색 경로에는 남는다. 외부 소비자는 Core/Engine.h, Core/BuildConfig.h, Platform/Window.h, Graphics/Renderer.h를 직접 포함하지 않는다. Logger 내부의 BuildConfig 사용은 E02에서 다룬다.

## 참고 자료

- [CMake 타깃과 사용 요구사항](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html)
- [CMake target_link_libraries](https://cmake.org/cmake/help/latest/command/target_link_libraries.html)
- [CMake add_subdirectory](https://cmake.org/cmake/help/latest/command/add_subdirectory.html)
