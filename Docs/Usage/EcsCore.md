# ECS 코어 사용법

[#17](https://github.com/jiy12345/DX12GameEngine/issues/17) · [설계](../Structure/ECS_Architecture.md) · [수명 규칙](../Concepts/EcsCore.md) · [테스트](../../Tests/EcsCore.cpp)

## 목차

[사용 예](#사용-예) · [재현](#재현) · [검증 기록](#검증-기록)

## 사용 예

CPU 전용 C++20 타깃에서 EngineEcs를 직접 링크한다. World는 한 스레드에서 사용한다. 같은 World가 만든 ID만 넘긴다.

~~~cpp
#include "ECS/World.h"

struct Position { int x; };
struct Velocity { int x; };

bool Example()
{
    using namespace DX12GameEngine::ECS;
    World world;
    const Entity id = world.Create();
    if (!world.Add<Position>(id, 1) || !world.Add<Velocity>(id, 2))
        return false;

    world.Query<Position, Velocity>([](Entity, Position& p, const Velocity& v)
    {
        p.x += v.x;
    });
    const auto* result = world.TryGet<Position>(id);
    if (!result || result->x != 3) return false;
    return world.Remove<Velocity>(id) && world.Destroy(id) && !world.IsAlive(id);
}
~~~

Query 콜백의 참조는 콜백 안에서만 사용한다. 값 변경과 중첩 조회는 가능하다. 생성과 삭제를 포함한 구조 변경은 순회 후에 처리한다. 구조 변경 중 컴포넌트 생성자 등에서 재진입하면 TryGet은 nullptr, Query는 방문 없이 반환한다. 같은 슬롯을 다시 써도 이전 ID는 무효다. 서로 다른 World에서 같은 번호와 세대가 나올 수 있다.

## 재현

저장소 루트에서 VS 2022 x64로 실행한다. 기본 앱, 테스트 훅이 있는 엔진, 독립 소비자 빌드를 분리한다.

~~~powershell
cmake -S . -B Build/Ecs17/default -G "Visual Studio 17 2022" -A x64
cmake -S . -B Build/Ecs17/engine -G "Visual Studio 17 2022" -A x64 -DDX12_ENGINE_TESTS=ON
cmake -S Tests/Dx12CoreConsumer -B Build/Ecs17/consumer -G "Visual Studio 17 2022" -A x64
foreach ($cfg in 'Debug','Release') {
    cmake --build Build/Ecs17/default --config $cfg --target BasicSample EngineBenchmark
    foreach ($tree in 'engine','consumer') {
        cmake --build Build/Ecs17/$tree --config $cfg
        ctest --test-dir Build/Ecs17/$tree -C $cfg --output-on-failure --no-tests=error
    }
}
~~~

## 검증 기록

기준 main 9e1706f에서 분기한 feature/17, MSVC 19.38.33145, Windows SDK 10.0.26100.0.

- 결정 / 이유 / 결과 — ECS를 외부 렌더러와 분리하기 위해 Engine만 EngineEcs를 비공개로 링크했다. 독립 소비자 구성에서 EngineEcs가 존재하면 실패하도록 검사한다. 두 구성 모두 CPU 테스트의 프로젝트 라이브러리 입력은 EngineEcs.lib 하나다.
- 첫 빌드에서 한글 주석이 있는 ECS 파일에 C4819가 발생했다. EngineEcs의 MSVC 컴파일 옵션에 /utf-8을 지정하고 재진입 검사도 추가했다. 재빌드에서 해당 경고가 사라졌다. 기본 앱 빌드의 기존 C4189 한 건과 C4100 두 건은 구성마다 남아 있다.
- Debug·Release 각각 기본 앱 두 개 빌드 성공, EcsCore·EngineLogging·RendererShutdown 3/3, 독립 소비자 4/4 통과. 1,000개 중 세 타입을 모두 가진 167개만 수정되는지 확인했다. 세대 한계는 다음 세대를 계산하는 함수의 정적 검사로 확인했다.
- 실제 앱 화면, 성능, 병렬 실행은 검사하지 않았다. 스케줄러와 렌더링 이관은 #18·#19에서 진행한다.
