# 외부 C++20 앱에서 Dx12Core 링크하기

## 목차

[연결](#연결) · [검증](#검증) · [제약](#제약)

## 연결

[E01 이슈 #89](https://github.com/jiy12345/DX12GameEngine/issues/89) · [타깃별 의존성](../Concepts/Dx12CoreTargets.md)

Windows에서 CMake 3.20 이상과 C++20을 지원하는 MSVC를 사용한다. 외부 프로젝트가 실행 파일 타깃을 만든 후 다음 설정을 추가한다. ENGINE_ROOT는 엔진 저장소 루트다. 아래의 consumer를 실제 타깃 이름으로 바꾼다.

```cmake
if(NOT TARGET DX12GameEngine::Dx12Core)
    add_subdirectory("${ENGINE_ROOT}/Source/Dx12Core"
                     "${CMAKE_CURRENT_BINARY_DIR}/deps/dx12core" EXCLUDE_FROM_ALL)
endif()
target_link_libraries(consumer PRIVATE DX12GameEngine::Dx12Core)
```

[최소 소비자](../../Tests/Dx12CoreConsumer/CMakeLists.txt)와 [main.cpp](../../Tests/Dx12CoreConsumer/main.cpp)는 엔진 루트 프로젝트 없이 구성할 수 있다. 공용 cpp를 앱 소스에 다시 추가하지 않는다. 빌드 구성, 출력 위치와 CRT는 최상위 앱에서 정한다.

## 검증

엔진 루트에서 아래 명령을 실행한다. 다른 checkout을 검사할 때는 첫 명령에 `-DENGINE_ROOT="D:/path/to/DX12GameEngine"`을 추가하고 새 빌드 폴더를 선택한다.

```powershell
cmake -S Tests/Dx12CoreConsumer -B Build/E01/final/consumer -G "Visual Studio 17 2022" -A x64
foreach ($cfg in 'Debug', 'Release') {
    cmake --build Build/E01/final/consumer --config $cfg --target consumer
    if ($LASTEXITCODE) { throw "Build failed ($cfg)" }
    & "./Build/E01/final/consumer/$cfg/consumer.exe"
    if ($LASTEXITCODE) { throw "Consumer failed ($cfg)" }
}
```

정상 실행하면 Device와 CommandQueue의 생성자·소멸자를 호출하고 출력 없이 0으로 종료한다. [E01 기록](../Structure/Project/Dx12Core/2026-12-29-E01-타깃분리.md)에 구성별 결과와 링크 입력 검사 방법이 있다.

## 제약

이 검사는 GPU나 창을 초기화하지 않는다. Studio X01은 별도로 확인한다. Source 전체가 include 경로이므로 외부 코드에서는 Core/Engine.h, Core/BuildConfig.h, Platform/Window.h, Graphics/Renderer.h를 직접 포함하지 않는다. E02부터 Logger::Get().Initialize(LoggerDesc{})는 콘솔과 파일을 만들지 않는다. [로그 정책](../Concepts/LoggerPolicy.md)을 참고한다.
