# Project Roadmap

## 목차

[현재 상태](#현재-상태) · [Phase 1](#phase-1) · [Phase 1.5](#phase-15) · [Phase 2](#phase-2) · [Phase 3](#phase-3) · [Phase 4](#phase-4) · [Phase 5](#phase-5) · [Phase 6](#phase-6) · [Phase 7](#phase-7)

## 현재 상태

2026-12-30 · [#38](https://github.com/jiy12345/DX12GameEngine/issues/38) 문서 정리. 기본 삼각형 표시와 [Dx12Core 공유 모듈](Structure/Project/Dx12Core/README.md) 검증을 마쳤다. 다음 마일스톤은 같은 삼각형을 ECS 엔티티로 표시하는 것이다. 기존 기간은 초기 추정치다. 우선순위에 따라 순서를 조정하고 작업과 함께 문서를 갱신한다. 진행률은 완료 조건으로 판단한다.

    Phase 1 완료 → Phase 1.5 설계 → 코어 → 스케줄러 → 삼각형 이관
        └─ Dx12Core 독립 소비 유지                  ↓
                                      Phase 2 버퍼·카메라·메시

| 범위 | 상태와 근거 |
|---|---|
| 공유 모듈 | [#89](https://github.com/jiy12345/DX12GameEngine/issues/89) 타깃 분리, [#92](https://github.com/jiy12345/DX12GameEngine/issues/92) 로그, [#93](https://github.com/jiy12345/DX12GameEngine/issues/93) 제출, [#99](https://github.com/jiy12345/DX12GameEngine/issues/99) 힙, [#102](https://github.com/jiy12345/DX12GameEngine/issues/102) 창 회귀 완료. Studio X01~X04 통과 |
| Phase 1.5 | [#16](https://github.com/jiy12345/DX12GameEngine/issues/16) 설계 완료. 자체 Sparse Set을 선택했다. [#17](https://github.com/jiy12345/DX12GameEngine/issues/17) [코어 검증 통과](Usage/EcsCore.md). [#18](https://github.com/jiy12345/DX12GameEngine/issues/18) 스케줄러와 [#19](https://github.com/jiy12345/DX12GameEngine/issues/19) 렌더링 이관이 남았다. |
| Phase 2 | [#21](https://github.com/jiy12345/DX12GameEngine/issues/21) 완료. [#20](https://github.com/jiy12345/DX12GameEngine/issues/20) 버퍼 관리와 [#22](https://github.com/jiy12345/DX12GameEngine/issues/22) 텍스처 로더는 열려 있다. |
| 공통 작업 | [#27](https://github.com/jiy12345/DX12GameEngine/issues/27) 문서화 체계와 [#38](https://github.com/jiy12345/DX12GameEngine/issues/38) 문서 유지보수는 진행 중이다. [#61](https://github.com/jiy12345/DX12GameEngine/issues/61) 검증 자동화는 백로그다. |

## Phase 1

### 프로젝트 설정과 기본 렌더링

- [x] [#1](https://github.com/jiy12345/DX12GameEngine/issues/1) CMake 빌드 시스템과 [#5](https://github.com/jiy12345/DX12GameEngine/issues/5) Visual Studio 솔루션 구성
- [x] [#6](https://github.com/jiy12345/DX12GameEngine/issues/6) Window 및 입력 시스템
- [x] [#7](https://github.com/jiy12345/DX12GameEngine/issues/7) 디바이스 초기화
- [x] [#8](https://github.com/jiy12345/DX12GameEngine/issues/8) 커맨드 큐와 리스트 관리
- [x] [#9](https://github.com/jiy12345/DX12GameEngine/issues/9) 스왑체인
- [x] [#10](https://github.com/jiy12345/DX12GameEngine/issues/10) 디스크립터 힙 관리자
- [x] [#11](https://github.com/jiy12345/DX12GameEngine/issues/11) 렌더 타깃 뷰
- [x] [#12](https://github.com/jiy12345/DX12GameEngine/issues/12) Fence 동기화
- [x] [#13](https://github.com/jiy12345/DX12GameEngine/issues/13) 기본 렌더링 루프
- [x] [#14](https://github.com/jiy12345/DX12GameEngine/issues/14) 단일 삼각형 렌더링
- [x] [#15](https://github.com/jiy12345/DX12GameEngine/issues/15) 로깅 시스템

**완료 근거**  [BasicSample 표시와 복원 검증](Structure/Project/Dx12Core/2026-12-30-E05-창회귀.md)에서 Debug와 Release 모두 배경과 삼각형 색을 확인했다.

## Phase 1.5

**ECS 아키텍처 구축 (2-3주)**

**목표**: Phase 1의 기본 렌더링을 확장 가능한 ECS 아키텍처로 전환

**전략**: 하이브리드 접근 - 성능 중요 부분(렌더링, 물리)만 ECS 사용

### ECS 코어 구현
- [x] ECS 아키텍처 설계 - **[#16](https://github.com/jiy12345/DX12GameEngine/issues/16)**
  - Entity ID 관리 전략
  - Component 메모리 레이아웃 (Archetype vs Sparse Set)
  - System 스케줄링 설계
  - 문서화: [ECS 아키텍처 설계](Structure/ECS_Architecture.md)
- [x] Entity & Component 시스템 - **[#17](https://github.com/jiy12345/DX12GameEngine/issues/17)**
  - Entity Manager
  - Component Storage
  - Component Registry
  - Query System
- [ ] System 스케줄러 - **[#18](https://github.com/jiy12345/DX12GameEngine/issues/18)**
  - System 인터페이스
  - 실행 순서 관리
  - Before/After 의존성

### 렌더링 마이그레이션
- [ ] ECS 기반 렌더링으로 전환 - **[#19](https://github.com/jiy12345/DX12GameEngine/issues/19)**
  - Transform Component
  - MeshRenderer Component
  - RenderSystem 구현
  - 기존 삼각형을 Entity로 변환

**마일스톤**: 삼각형이 ECS Entity/Component로 렌더링됨

**참고 라이브러리**:
- EnTT (C++ 헤더 온리)
- Flecs (풍부한 기능)
- 자체 Sparse Set으로 구현하며 위 라이브러리는 비교 대상으로 둔다.

## Phase 2

**핵심 시스템 구축 (ECS 기반) (3-4주)**

### 리소스 관리
- [ ] [#20](https://github.com/jiy12345/DX12GameEngine/issues/20) 버퍼 관리 시스템 (Vertex, Index, Constant)
- [ ] [#22](https://github.com/jiy12345/DX12GameEngine/issues/22) 텍스처 로딩 및 관리
- [x] [#21](https://github.com/jiy12345/DX12GameEngine/issues/21) 리소스 상태 추적
- [ ] 메모리 풀링 시스템
- [ ] [#45](https://github.com/jiy12345/DX12GameEngine/issues/45) 프레임별 리소스 관리

### 셰이더 시스템
- [ ] 셰이더 컴파일 시스템
- [ ] [#50](https://github.com/jiy12345/DX12GameEngine/issues/50) PSO 관리·캐싱 및 [#52](https://github.com/jiy12345/DX12GameEngine/issues/52) 기본 파이프라인
- [ ] Root Signature 관리

### 기본 렌더링 기능
- [ ] [#39](https://github.com/jiy12345/DX12GameEngine/issues/39) 카메라 시스템 및 [#77](https://github.com/jiy12345/DX12GameEngine/issues/77) Quaternion 자세
- [ ] 메시 렌더링
- [ ] 기본 라이팅 (Blinn-Phong)
- [ ] 텍스처 매핑

**마일스톤**: 간단한 3D 모델 렌더링

## Phase 3

**고급 렌더링 (4-6주)**

### PBR (Physically Based Rendering)
- [ ] PBR 머티리얼 시스템
- [ ] Image-Based Lighting (IBL)
- [ ] BRDF LUT 생성

### 후처리
- [ ] HDR 렌더링
- [ ] Tone Mapping
- [ ] Bloom
- [ ] Anti-Aliasing (TAA)

### 최적화
- [ ] Frustum Culling
- [ ] Occlusion Culling
- [ ] LOD 시스템

**마일스톤**: PBR로 복잡한 씬 렌더링

## Phase 4

**최신 기술 통합 (6-8주)**

### DirectX Raytracing (DXR)
- [ ] 레이트레이싱 파이프라인 설정
- [ ] BLAS/TLAS 생성
- [ ] Reflection
- [ ] Ambient Occlusion
- [ ] Global Illumination

### Mesh Shaders
- [ ] 메시 셰이더 파이프라인
- [ ] 동적 LOD
- [ ] 지오메트리 생성

### Variable Rate Shading (VRS)
- [ ] VRS 구현
- [ ] 적응형 셰이딩

**마일스톤**: 레이트레이싱이 적용된 실시간 렌더링

## Phase 5

**멀티스레딩 & 최적화 (4-6주)**

### 멀티스레딩
- [ ] 멀티스레드 커맨드 리스트 기록
- [ ] Job System 구현
- [ ] Async Compute

### 최적화
- [ ] Bindless 렌더링
- [ ] GPU-Driven Rendering
- [ ] Indirect Drawing
- [ ] 메모리 최적화

### 프로파일링
- [ ] [#24](https://github.com/jiy12345/DX12GameEngine/issues/24) GPU 타이밍 측정
- [ ] PIX 통합
- [ ] 커스텀 프로파일러

**마일스톤**: 멀티스레딩으로 프레임률 2배 향상

## Phase 6

**벤치마킹 & 문서화 (2-3주)**

### 벤치마크
- [ ] [#23](https://github.com/jiy12345/DX12GameEngine/issues/23) 기본 벤치마크 프레임워크와 시나리오
- [ ] 성능 비교 분석
- [ ] 최적화 전/후 비교

### 문서화
- [ ] [#26](https://github.com/jiy12345/DX12GameEngine/issues/26) API 문서 생성
- [ ] 튜토리얼 작성
- [ ] 아키텍처 다이어그램

**마일스톤**: 완성된 벤치마크 리포트

## Phase 7

**고급 기능 (선택적)**

### DirectStorage
- [ ] DirectStorage 통합
- [ ] GPU 디컴프레션

### Sampler Feedback
- [ ] Sampler Feedback Streaming

### Machine Learning
- [ ] DirectML 통합
- [ ] DLSS/FSR
