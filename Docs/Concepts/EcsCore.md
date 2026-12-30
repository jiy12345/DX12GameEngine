# ECS 코어의 수명과 조회 규칙

[#17](https://github.com/jiy12345/DX12GameEngine/issues/17) · [아키텍처 결정](../Structure/ECS_Architecture.md) · 구현 전 검증 기준

## 목차

[수명](#수명) · [저장과 조회](#저장과-조회) · [검증](#검증)

## 수명

    Create → (index 4, generation 1) → Destroy → 풀에서 제거
                                                    ↓
    이전 ID 거부 ← (index 4, generation 2) ← 슬롯 재사용

World는 단일 스레드에서 엔티티 슬롯과 타입별 풀을 소유한다. ID는 생성한 World에서만 사용한다. generation 0은 무효이며 마지막 세대가 삭제되면 슬롯을 폐기한다. 삭제 시 모든 풀에서 해당 ID를 제거한 뒤에만 재사용을 허용한다. 이렇게 해야 재사용된 슬롯이 이전 객체의 데이터를 상속하지 않는다.

## 저장과 조회

Add는 유효한 Entity에 같은 타입이 없을 때만 삽입한다. 타입별 Sparse Set에서 sparse[index]가 가리키는 dense 행의 전체 ID를 비교한다. 마지막 행을 중간 빈칸으로 이동하면 이동한 ID의 역매핑도 고친다. 이동 생성과 이동 대입이 예외를 던지지 않는 컴포넌트만 허용한다. 생성이 실패하면 기존 행과 매핑을 보존한다. TryGet의 포인터는 다음 구조 변경 전에만 사용한다.

Query는 하나 이상의 서로 다른 타입을 받는다. 가장 작은 풀의 각 ID로 다른 풀을 조회하고 모두 존재하면 선언한 타입 순서로 참조를 전달한다. 조회만으로 풀을 생성하지 않는다. 중첩 조회와 값 변경은 허용하며 순회 중 Create·Destroy·Add·Remove는 참조 무효화를 막기 위해 거부한다. 예외가 발생해도 순회 보호를 해제한다. 구조 변경 큐와 실행 순서는 [#18](https://github.com/jiy12345/DX12GameEngine/issues/18)에서 다룬다.

## 검증

- Debug와 Release에서 CPU 테스트를 실행한다. 무효 ID, 중복 삭제, 세대 한계, 슬롯 재사용과 여러 풀 정리를 검사한다.
- 중간·마지막 삭제와 재삽입, 생성 실패, 빈 풀, 타입 교집합, 순회 중 변경 거부와 예외 후 복구를 확인한다.
- BasicSample과 EngineBenchmark를 빌드하고 기존 엔진·독립 소비자 테스트를 실행한다. EngineEcs는 Engine의 비공개 의존성이며 독립 Dx12Core 구성에 나타나지 않아야 한다.
