# 에이전트 분업 계획 (Agent Division Plan)

`spec.md`에 정의된 과제(PoC 4종 + 본 프로젝트)를 Claude Code의 서브에이전트(Task/Agent) 및
Workflow 오케스트레이션으로 나누어 효율적으로 진행하기 위한 계획이다. 개인과제이므로 "협업 인력 분담"이
아니라 "AI 에이전트 병렬/순차 실행을 통한 개발 효율화"가 목적이다.

설치된 플러그인(`code-review`, `superpowers`)이 제공하는 스킬을 각 에이전트의 작업 방식에 명시적으로
연결하여, 에이전트가 어떤 스킬을 어느 시점에 사용해야 하는지 정의한다.

## 0. 사용 가능한 스킬 목록

| 스킬 | 출처 | 용도 |
|---|---|---|
| `brainstorming` | superpowers | 구현 전 요구사항/설계를 대화로 구체화, 사용자 승인 후 진행 |
| `writing-plans` | superpowers | spec 기반 상세 구현 계획(작업 단위, 파일 경로, 테스트 방법) 작성 |
| `subagent-driven-development` | superpowers | 계획의 작업을 태스크별 신규 서브에이전트에 위임 + 태스크 리뷰 |
| `dispatching-parallel-agents` | superpowers | 독립적인 2개 이상 작업을 병렬 에이전트로 fan-out |
| `test-driven-development` | superpowers | 구현 코드 작성 전 테스트 먼저 작성 (Red → Green) |
| `systematic-debugging` | superpowers | 버그/예상치 못한 동작 발생 시 근본 원인 파악 후 수정 |
| `verification-before-completion` | superpowers | 완료 보고 전 실제 실행 결과로 검증 |
| `requesting-code-review` | superpowers | 작업 완료 후 리뷰어 서브에이전트에 리뷰 요청 |
| `receiving-code-review` | superpowers | 리뷰 피드백을 맹목적으로 수용하지 않고 기술적으로 검증 후 반영 |
| `finishing-a-development-branch` | superpowers | 구현 완료 후 merge/PR/정리 방식 결정 |
| `using-git-worktrees` | superpowers | 병렬 작업 시 워크스페이스 격리 |
| `/code-review` | code-review | PR 단위로 5개 관점 병렬 리뷰 + 확신도 필터링 후 코멘트 |

## 1. 전체 진행 순서

```
[Phase 0] 문서/설계 정리 (CLAUDE.md, PRD.md, spec.md)
   |
[Phase 1] PoC 4종 개발 — 완료 (아래 4절 참고)
   |  ConsoleMVC / DataPersistence / DataMonitor / DummyDataGenerator
   v
[Phase 2] 본 프로젝트(SampleOrderSystem) 개발
   |  2-1 스켈레톤 통합 (PoC 결과물을 기반으로 MVC 뼈대 구성)
   |  2-2 도메인 기능 구현 (시료/주문/생산/모니터링/출고) - 병렬 가능
   |  2-3 통합 및 상태 전이 검증
   v
[Phase 3] 품질 검증 (Test, Clean Code, Code Review)
   v
[Phase 4] 문서화 및 제출 준비 (README, Commit 정리, Repo Public 전환)
```

각 Phase는 순차적으로 진행하되, Phase 내부의 독립적인 작업은 병렬 에이전트로 fan-out한다.

## 2. Phase별 에이전트 구성

### Phase 0. 문서/설계 에이전트 (단일, 선행)

| 에이전트 | 역할 | 연결 Skill |
|---|---|---|
| `docs-architect` | `spec.md`를 기반으로 `PRD.md`(요구사항), `CLAUDE.md`(작업 규칙/컨벤션), 상태 다이어그램·데이터 모델 초안 작성 | `brainstorming`(요구사항 재확인·모호점 질의) → `writing-plans`(PRD/CLAUDE.md 초안 구조화) |

- 이 단계는 이후 모든 에이전트의 컨텍스트 기준이 되므로 반드시 먼저 완료하고 사람이 리뷰 후 확정한다.

### Phase 1. PoC 개발 — 완료 (참고 자료로 전환)

4개 PoC는 이미 개별 Repository로 구현이 끝났으므로 별도 에이전트를 두지 않는다. 대신 Phase 2 각
에이전트가 구현 시 아래 Repo를 구조·인터페이스 참고 자료로 사용한다.

| Repository | 내용 | Phase 2에서 참고하는 에이전트 |
|---|---|---|
| [ConsoleMVC-jyp-5383](https://github.com/jin5383/ConsoleMVC-jyp-5383) | Model/Controller/View 패키지 구조, 콘솔 입출력 루프 | `project-bootstrap` |
| [DataPersistence-jyp-5383](https://github.com/jin5383/DataPersistence-jyp-5383) | 저장 방식(파일/JSON/DB) 및 CRUD 인터페이스 | `project-bootstrap`, `feat-sample-mgmt`, `feat-order-intake` |
| [DataMonitor-jyp-5383](https://github.com/jin5383/DataMonitor-jyp-5383) | 콘솔 실시간 데이터 조회 도구 | `feat-monitoring` |
| [DummyDataGenerator-jyp-5383](https://github.com/jin5383/DummyDataGenerator-jyp-5383) | 테스트용 더미 데이터 생성/적재 | `integration-verifier`, `edge-case-hunter` (동작 검증용 데이터 소스) |

### Phase 2. 본 프로젝트 개발 에이전트

PoC에서 검증된 구조를 SampleOrderSystem 본 repo에 통합한 뒤, 도메인 기능을 기능 단위로 분업한다.

#### 2-1. 통합 스켈레톤 에이전트 (단일, 선행)

| 에이전트 | 역할 | 참고 PoC | 연결 Skill |
|---|---|---|---|
| `project-bootstrap` | PoC의 MVC 구조 + 영속성 계층을 SampleOrderSystem에 통합, 공통 도메인 모델(시료, 주문, 상태 Enum) 정의 | ConsoleMVC, DataPersistence | `writing-plans`(통합 계획 수립) → `using-git-worktrees`(격리 작업) → `test-driven-development`(공용 모델 테스트 우선) |

#### 2-2. 도메인 기능 에이전트 (병렬 가능, `project-bootstrap` 완료 후 착수)

| 에이전트 | 담당 기능 (spec.md 기준) | 핵심 로직 | 참고 PoC | 연결 Skill |
|---|---|---|---|---|
| `feat-sample-mgmt` | 4.1 시료 관리 | 시료 등록/조회/검색, 수율 계산 | DataPersistence | `test-driven-development`, 막히면 `systematic-debugging` |
| `feat-order-intake` | 4.2 시료 주문(예약) | 주문 생성, `RESERVED` 상태 처리 | DataPersistence | `test-driven-development`, 막히면 `systematic-debugging` |
| `feat-order-approval` | 4.3 주문 승인/거절 | 재고 확인 분기(`CONFIRMED`/`PRODUCING`), `REJECTED` 처리 | DummyDataGenerator(재고 시나리오 검증) | `test-driven-development`, 막히면 `systematic-debugging` |
| `feat-monitoring` | 4.4 모니터링 | 상태별 주문 집계, 재고 상태(여유/부족/고갈) 판정 | DataMonitor | `test-driven-development`, 막히면 `systematic-debugging` |
| `feat-production-line` | 4.5 생산 라인 | FIFO 생산 큐, 실 생산량/생산 시간 계산, `PRODUCING`→`CONFIRMED` 전이 | DummyDataGenerator(대량 큐 테스트) | `test-driven-development`, 막히면 `systematic-debugging` |
| `feat-shipping` | 4.6 출고 처리 | `CONFIRMED`→`RELEASE` 전이 | - | `test-driven-development`, 막히면 `systematic-debugging` |

- 이 6개는 각기 다른 파일/모듈을 다루도록 사전에 경계를 정의하면 병렬 실행이 가능 (`dispatching-parallel-agents` 원칙 적용, `parallel()` + `isolation: worktree` 고려).
- 단, 모두 동일한 주문 상태(Enum)와 공용 모델을 참조하므로, `project-bootstrap`이 정의한 인터페이스가 먼저 확정되어야 충돌이 없다.
- `feat-order-approval`과 `feat-production-line`은 상태 전이 경계(PRODUCING 진입/이탈)를 공유하므로 인터페이스 계약(누가 큐에 넣고 누가 완료 처리하는지)을 문서로 먼저 합의 후 병렬 진행 권장.
- 6개 에이전트를 오케스트레이션하는 상위 흐름은 `subagent-driven-development` 스킬(태스크별 신규 서브에이전트 + 태스크 리뷰)을 따른다.

#### 2-3. 통합 검증 에이전트 (단일, 후행)

| 에이전트 | 역할 | 참고 PoC | 연결 Skill |
|---|---|---|---|
| `integration-verifier` | 전체 상태 흐름(RESERVED→REJECTED/CONFIRMED/PRODUCING→CONFIRMED→RELEASE) End-to-End 시나리오 실행, 모듈 간 인터페이스 불일치 수정 | DummyDataGenerator(E2E 테스트 데이터) | `systematic-debugging`(불일치 원인 분석) → `verification-before-completion`(실제 실행 결과로 검증 후 완료 보고) |

### Phase 3. 품질 검증 에이전트 (병렬)

| 에이전트 | 역할 | 연결 Skill |
|---|---|---|
| `test-writer` | 도메인 로직(수율 계산, 실생산량 ceil, FIFO 큐, 상태 전이) 단위 테스트 작성 | `test-driven-development` |
| `code-reviewer` | Clean Code 관점 리뷰 (네이밍, 책임 분리, 중복 제거) — 항상 리뷰 후에 사용자의 확인을 받는다 | `requesting-code-review`(리뷰 요청 흐름), 로컬 diff는 이 스킬로, GitHub PR 단위 리뷰가 필요하면 `/code-review` 커맨드 활용; 피드백 반영 시 `receiving-code-review`(맹목적 수용 금지, 기술적 검증 후 반영) |
| `edge-case-hunter` | 재고 0, 수량 0 주문, 동시 승인 등 경계 조건 점검 | `systematic-debugging` |

- 세 에이전트는 서로 독립적이므로 병렬 실행 후 결과를 취합하여 수정 사항 반영 (`dispatching-parallel-agents`).

### Phase 4. 문서화/제출 에이전트 (단일, 최종)

| 에이전트 | 역할 | 연결 Skill |
|---|---|---|
| `release-prep` | README, Commit 이력 정리, `CLAUDE.md`/`PRD.md` 최신화, Repo 이름 규칙(`SampleOrderSystem-영문이름-사번`) 및 Public 전환 확인 | `finishing-a-development-branch`(merge/PR/정리 방식 결정 및 실행) |

## 3. 병렬/순차 실행 전략 요약

| 구간 | 실행 방식 | 이유 |
|---|---|---|
| Phase 0 | 단일 | 이후 전체 작업의 컨텍스트 기준 |
| Phase 1 (PoC 4종) | 완료 — 참고 자료로만 사용 | 4개 Repo 모두 개발 완료됨 |
| Phase 2-1 (bootstrap) | 단일 | 공용 모델/인터페이스 확정 필요 |
| Phase 2-2 (도메인 6종) | 병렬 (인터페이스 계약 사전 확정 시) | 기능별 파일 경계가 분리되어 충돌 적음 |
| Phase 2-3 (통합 검증) | 단일 | 병렬 결과물 간 정합성 확인 필요 |
| Phase 3 (품질 검증) | 병렬 | 테스트/리뷰/엣지케이스는 서로 독립 |
| Phase 4 (제출 준비) | 단일 | 최종 산출물 일관성 확인 |

## 4. 체크리스트 (Definition of Done)

- [ ] PRD.md / CLAUDE.md 작성 및 확정
- [x] PoC 4종 개별 Repo 생성 및 Public 전환 (ConsoleMVC / DataPersistence / DataMonitor / DummyDataGenerator)
- [ ] SampleOrderSystem에 MVC + 영속성 계층 통합
- [ ] 시료 관리 / 주문 / 승인·거절 / 모니터링 / 생산라인 / 출고 처리 기능 구현
- [ ] 상태 전이(RESERVED → REJECTED / CONFIRMED / PRODUCING → CONFIRMED → RELEASE) End-to-End 검증
- [ ] 단위 테스트 작성 및 통과
- [ ] Clean Code 리뷰 반영
- [ ] Commit 이력 정리 (의미 단위 커밋)
- [ ] SampleOrderSystem Repo 명명 규칙 준수 및 Public 확인
