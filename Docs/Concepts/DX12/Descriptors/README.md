# 디스크립터와 힙

## 목차

[읽는 순서](#읽는-순서) · [관련 문서](#관련-문서)

## 읽는 순서

    힙 → 슬롯 할당 → 핸들로 뷰 참조 → 마지막 사용 완료 확인 → 슬롯 반환

1. [디스크립터 힙의 소유권과 할당 세대](DescriptorOwnership.md)에서 같은 슬롯 번호가 서로 다른 할당을 가리키는 사례를 살펴본다. [E04 #99](https://github.com/jiy12345/DX12GameEngine/issues/99)
2. [명령 제출과 fence 대기](../Commands/FrameSubmission.md)에서 반환 시점을 판단하는 데 필요한 완료값과 실패 처리를 확인한다. [E03 #93](https://github.com/jiy12345/DX12GameEngine/issues/93)

## 관련 문서

[기존 힙 관리자 #10](https://github.com/jiy12345/DX12GameEngine/issues/10) · [공용 모듈 계획](../../../Structure/Project/Dx12Core/README.md) · [E04 기록](../../../Structure/Project/Dx12Core/2026-12-30-E04-디스크립터소유권.md)
