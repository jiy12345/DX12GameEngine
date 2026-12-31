# Usage - 활용법

"어떻게 사용하는가?"

이 섹션에서는 DX12 게임 엔진의 실제 사용 방법을 다룹니다. 단계별 가이드와 코드 예제를 통해 구현 방법을 배울 수 있습니다.

## 📑 문서 목록

### 시작하기
- [ECS 코어 사용법과 검증](EcsCore.md) ([#17](https://github.com/jiy12345/DX12GameEngine/issues/17))
- [외부 C++20 앱에서 Dx12Core 링크하기](Dx12Core.md) ([#89](https://github.com/jiy12345/DX12GameEngine/issues/89))
- GettingStarted.md - 프로젝트 시작하기 **(미작성)**
- BuildSystem.md - 빌드 시스템 사용법 **(미작성)**
- Troubleshooting.md - 문제 해결 가이드 **(미작성)**

### BasicTasks/ - 기본 작업
- CreatingWindow.md - 윈도우 생성하기 **(미작성)**
- InitializingDevice.md - 디바이스 초기화하기 **(미작성)**
- CreatingSwapChain.md - 스왑체인 생성하기 **(미작성)**
- ManagingDescriptors.md - 디스크립터 관리하기 **(미작성)**
- RenderingTriangle.md - 첫 삼각형 렌더링하기 **(미작성)**
- [UsingConstantBuffer.md](./BasicTasks/UsingConstantBuffer.md) - Constant Buffer 사용하기 (DX12 구현 가이드) ([#20](https://github.com/jiy12345/DX12GameEngine/issues/20))

### AdvancedTasks/ - 고급 작업
- ResourceManagement.md - 리소스 관리 **(미작성)**
- MultithreadedRendering.md - 멀티스레드 렌더링 **(미작성)**
- OptimizingPSO.md - PSO 최적화 **(미작성)**

## 🔗 다른 카테고리와의 관계

- **[Concepts](../Concepts/)**: 사용하기 전에 이해해야 할 개념
- **[Structure](../Structure/)**: 전체 구조 속에서의 위치
- **[Analysis](../Analysis/)**: 구현 후 성능 분석 방법

## 📝 문서 작성 가이드

Usage 문서는 다음을 포함해야 합니다:
1. 목표 (이 가이드에서 배울 것)
2. 사전 요구사항 (필요한 지식/구성)
3. 단계별 가이드 (코드 포함)
4. 완성 코드
5. 실행 결과
6. 다음 단계 (다음에 배울 것)
7. 트러블슈팅 (흔한 문제와 해결책)

템플릿: [UsageTemplate.md](../Templates/UsageTemplate.md)
