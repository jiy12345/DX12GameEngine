# LoggerDesc와 실행 파일별 로그 정책

## 목차

[경계](#경계) · [설정과 출력](#설정과-출력) · [호출 예시](#호출-예시) · [검증](#검증)

## 경계

[E02 #92](https://github.com/jiy12345/DX12GameEngine/issues/92) 선행 설계 · [작업 기록](../Structure/Project/Dx12Core/2026-12-30-E02-로그정책.md)

```text
Engine → BuildConfig → LoggerDesc ─┐
외부 앱 → 기본값 또는 지정한 설정 ───┴→ Initialize → Log → Shutdown
```

[Logger.cpp](../../Source/Utils/Logger.cpp)는 초기화 때 콘솔을 만들지 결정하고, 메시지를 쓸 때도 빌드 설정으로 출력 대상을 다시 선택한다. Debug의 외부 앱이 파일과 콘솔을 모두 끄려면 두 판단에 같은 설정을 적용해야 한다. [Engine.cpp](../../Source/Core/Engine.cpp)가 기존 [BuildConfig](../../Source/Core/BuildConfig.h)를 읽고, Logger는 전달받은 값을 보관한다. 싱글턴은 유지한다.

## 설정과 출력

| 호출자 | minLevel | logToConsole | logToFile | logDirectory와 filePrefix |
|---|---|---|---|---|
| Engine Debug | Trace | 켬 | 켬 | 기존 빌드 루트 Logs, Engine |
| Engine Release | Warning | 끔 | 켬 | 동일 |
| Engine Profile | Info | 끔 | 켬 | 동일 |
| 외부 기본값 제안 | Warning | 끔 | 끔 | 경로 접근 없음 |

- Initialize에서 설정을 복사한다. logToFile이 켜진 경우에만 지정된 디렉터리와 파일을 만든다. 경로가 유효하지 않으면 파일 출력 실패를 진단하고 다른 출력은 유지한다. 임의의 작업 폴더에 대체 파일을 만들지 않는다.
- Log는 minLevel을 먼저 검사한다. 콘솔을 끈 경우 기존 디버거 출력 경로를 사용할 수 있다. 디버거 출력은 새 콘솔을 할당하지 않는다. 파일 출력은 콘솔과 독립적으로 적용한다.
- 앱이 렌더링 시작 전에 초기화하고 마지막 작업자 종료 후 Shutdown을 호출한다. 파일을 닫고 상태를 초기화한다. 부모가 제공한 콘솔을 임의로 해제하지 않는다.

## 호출 예시

다음은 구현 예정인 [Logger.h](../../Source/Utils/Logger.h)의 사용 예다. 기존 Engine의 위치 인자 호출도 같은 변경에서 이관한다.

```cpp
DX12GameEngine::LoggerDesc settings{};
settings.minLevel = DX12GameEngine::LogLevel::Warning;
settings.logToConsole = false;
settings.logToFile = false;
auto& logger = DX12GameEngine::Logger::Get();
logger.Initialize(settings);
// 이 구간에서 공용 렌더링 객체를 생성하고 정리한다.
logger.Shutdown();
```

## 검증

Debug와 Release에서 같은 외부 앱을 부모 콘솔 없이 실행한다. 초기화 전·후와 Warning 메시지 출력 후에 콘솔 연결 및 파일 생성 여부를 확인한다. 파일만 켠 별도 실행으로 지정 경로에 메시지가 남는지 확인해야 출력 자체가 고장 난 경우를 구분할 수 있다. 마지막으로 같은 프로세스에서 종료 후 기본 설정으로 다시 시작해 이전 파일에 새 메시지가 추가되지 않는지 검사한다. 기존 앱에서는 Trace와 Warning 메시지를 구분해 수준 필터와 출력 경로를 비교한다.
