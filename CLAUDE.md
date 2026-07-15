# CLAUDE.md - SampleOrderSystem 작업 규칙

> 이 문서는 `C:\reviewer\Semi` 저장소에서 작업하는 모든 Claude Code 에이전트(Phase 2 이후
> `project-bootstrap`, `feat-*`, `integration-verifier`, `test-writer`, `code-reviewer`,
> `edge-case-hunter`, `release-prep` 등)가 지켜야 할 규칙과 컨벤션을 정의한다. 요구사항의 근거는
> `PRD.md`이며, 이 문서와 상충하는 임의 판단을 하지 않는다.

## 목차

- [1. 프로젝트 개요](#1-프로젝트-개요)
- [2. 언어/툴체인/빌드 구조](#2-언어툴체인빌드-구조)
- [3. 네임스페이스 및 디렉터리 컨벤션](#3-네임스페이스-및-디렉터리-컨벤션)
- [4. 영속성 계층 방침](#4-영속성-계층-방침)
- [5. 공용 도메인 모델 원칙](#5-공용-도메인-모델-원칙)
- [6. Phase/에이전트 구조 요약](#6-phase에이전트-구조-요약)
- [7. Clean Code 원칙](#7-clean-code-원칙)
- [8. PoC 4종 참고 자산](#8-poc-4종-참고-자산)
- [9. 커밋 컨벤션](#9-커밋-컨벤션)
- [10. 문서/의사결정 규칙](#10-문서의사결정-규칙)

---

## 1. 프로젝트 개요

`SampleOrderSystem`은 반도체 시료 생산주문관리 시스템(콘솔 CLI 기반)이다. 요구사항은 `PRD.md`,
화면 예시는 `ui-examples.md`, 전체 에이전트 분업 계획은 `agent-plan.md`를 참고한다. 이 저장소
(`C:\reviewer\Semi`)는 `Semi.slnx` / `Semi/Semi.vcxproj` 구조를 가진 C++ 프로젝트이며, 본 프로젝트
구현체가 이 안에 위치한다.

## 2. 언어/툴체인/빌드 구조

- **언어**: C++ (Visual Studio 프로젝트, `.vcxproj` / `.slnx` 사용)
- **빌드**: 기존 `Semi.slnx`, `Semi/Semi.vcxproj` 구조를 유지·확장한다. 신규 빌드 시스템(CMake 등)을
  임의로 도입하지 않는다.
- **외부 라이브러리 최소화**: PoC 4종은 모두 표준 라이브러리와 자체 구현 JSON 라이브러리만으로
  구성되어 있다. 본 프로젝트도 이 방침을 따르며, 외부 패키지 매니저(vcpkg 등) 도입이 필요하면 먼저
  `brainstorming` 스킬로 사용자 승인을 받는다.

## 3. 네임스페이스 및 디렉터리 컨벤션

- 최상위 네임스페이스는 `sos`(SampleOrderSystem 약자)를 사용한다. PoC `ConsoleMVC-jyp-5383`의
  `main.cpp`가 `sos::controller::AppController`를 생성해 `Run()`을 호출하는 구조를 그대로 따른다.
- 계층별 하위 네임스페이스 컨벤션(PoC 기준):
  - `sos::controller` — 컨트롤러 계층 (예: `AppController`)
  - `sos::model` — 도메인 모델/데이터 계층 (예: `Sample`, `Order`, `OrderStatus`, `DataStore`)
  - `sos::view` — 콘솔 입출력/화면 렌더링 계층
- 디렉터리 구조는 PoC `MVC_poc/Controller`, `MVC_poc/Model`, `MVC_poc/View`를 참고하여, 실제 프로젝트
  디렉터리(`Semi/`) 내에 역할별 디렉터리(`Semi/Controller/`, `Semi/Model/`, `Semi/View/`)로 분리한다.
  신규 기능 추가 시 반드시 역할에 맞는 디렉터리에 파일을 위치시키고, MVC 계층을 섞어 쓰지 않는다
  (예: View가 DataStore를 직접 조작하지 않고 Controller를 경유).
- 파일명은 PascalCase 클래스명과 1:1로 대응한다 (예: `Sample.h`, `Order.h`, `DataStore.h`,
  `Json.h`/`Json.cpp`). 여러 기능이 공유하는 순수 계산/포맷팅 로직처럼 클래스 상태가 필요 없는
  경우에는 예외적으로 PascalCase "Utils" 네임스페이스 파일(자유 함수 모음, 예: `StockUtils.h/cpp`,
  `DateTimeUtils.h/cpp`)로 둘 수 있다. 이는 7장 "중복 제거" 원칙에 따라 `feat-order-approval`/
  `feat-monitoring`/`feat-shipping`/`feat-production-line`이 공유하는 재고 예약 계산
  (`ComputeAvailableStock` 등) 및 날짜/시간 포맷팅을 단일 구현으로 유지하기 위해 실제로 사용된 패턴이다.

## 4. 영속성 계층 방침

- PoC `DataPersistence-jyp-5383`의 자체 구현 JSON 라이브러리(`Json.h`/`Json.cpp`, `json::Value` 타입,
  `MakeObject()` / `Set()` / `Get()` / `AsInt()` / `AsString()` / `AsNumber()`)를 그대로 재사용/확장한다.
  새로운 JSON 파싱 라이브러리를 도입하지 않는다.
- `DataStore` 클래스의 패턴(`Load(filePath)` / `Save(filePath) const` + Sample/Order CRUD)을 그대로
  계승한다.
  - Sample CRUD: `AddSample`, `GetAllSamples`, `FindSample`, `FindSamplesByName`, `UpdateSample`,
    `DeleteSample`
  - Order CRUD: `AddOrder`, `GetAllOrders`, `FindOrder`, `UpdateOrder`, `DeleteOrder`
  - ID 채번은 `nextSampleId_` / `nextOrderId_` 멤버로 자동 증가시킨다.
- 모니터링(`DataMonitor-jyp-5383`의 `DataRepository`/`Monitor`)이나 더미 데이터 생성
  (`DummyDataGenerator-jyp-5383`의 `DummyGenerator`)이 필요한 기능은 동일한 `DataStore`를 재사용하는
  방식으로 구현하며, 별도의 저장소 접근 경로를 새로 만들지 않는다.
- 데이터 파일 경로, 파일 포맷 버전 관리 등 세부 운영 정책은 `project-bootstrap` 에이전트가 확정한다.

## 5. 공용 도메인 모델 원칙

- 공용 도메인 모델(`Sample`, `Order`, `OrderStatus`)은 **`project-bootstrap` 에이전트가 가장 먼저
  확정**하며, `PRD.md` 5장에 정의된 필드/타입/의미를 그대로 구현한다.
  - `Sample`: `int id`, `std::string name`, `double avgProductionTime`, `double yield`(기본값 1.0),
    `int stock` + `ToJson()`/`FromJson()`
  - `Order`: `int id`, `int sampleId`, `std::string customerName`, `int quantity`,
    `OrderStatus status`(기본값 RESERVED) + `ToJson()`/`FromJson()`
  - `OrderStatus`: `enum class` (RESERVED/REJECTED/PRODUCING/CONFIRMED/RELEASE) +
    `ToString()`/`OrderStatusFromString()`
- 이후 착수하는 모든 `feat-*` 에이전트(`feat-sample-mgmt`, `feat-order-intake`,
  `feat-order-approval`, `feat-monitoring`, `feat-production-line`, `feat-shipping`)는 이 인터페이스를
  **변경 없이** 사용한다. 필드 추가/타입 변경이 필요하다고 판단되면 임의로 수정하지 말고, 먼저
  `project-bootstrap`이 정의한 모델의 재검토를 사용자 또는 상위 오케스트레이션에 요청한다.
- 필드/네이밍은 코드와 문서(PRD.md) 간에 완전히 일치해야 한다. 문서와 다른 이름을 코드에서 임의로
  사용하지 않는다.

## 6. Phase/에이전트 구조 요약

전체 계획은 `agent-plan.md`에 정의되어 있다. 이 저장소에서 작업하는 에이전트는 자신이 어느 Phase/역할에
해당하는지 인지하고 경계를 지킨다.

```
Phase 0  문서/설계 (본 문서, PRD.md) — 완료 대상, 사람 리뷰 후 확정
Phase 1  PoC 4종 개발 — 완료 (9장 참고 자산으로만 사용)
Phase 2  본 프로젝트 개발
  2-1  project-bootstrap   : MVC + 영속성 계층 통합, 공용 도메인 모델/Enum 확정 (선행, 단일)
  2-2  feat-*(병렬 가능, project-bootstrap 완료 후 착수)
       feat-sample-mgmt     : 4.1 시료 관리 (등록/조회/검색, 수율 계산)
       feat-order-intake    : 4.2 시료 주문(예약) 생성, RESERVED 처리
       feat-order-approval  : 4.3 승인/거절, 재고 확인 분기(CONFIRMED/PRODUCING), REJECTED 처리
       feat-monitoring      : 4.4 모니터링, 상태별 집계·재고 상태(여유/부족/고갈) 판정
       feat-production-line : 4.5 FIFO 생산 큐, 실생산량/생산시간 계산, PRODUCING→CONFIRMED 전이
       feat-shipping        : 4.6 출고 처리, CONFIRMED→RELEASE 전이
  2-3  integration-verifier : 상태 전이 End-to-End 검증, 모듈 간 인터페이스 불일치 수정 (후행, 단일)
Phase 3  test-writer / code-reviewer / edge-case-hunter (병렬)
Phase 4  release-prep (문서/커밋 정리, 최종 확인, 단일)
```

- `feat-order-approval`과 `feat-production-line`은 `PRODUCING` 상태 진입/이탈 경계를 공유하므로,
  "누가 생산 큐에 넣고 누가 완료 처리를 하는지"에 대한 인터페이스 계약을 문서(코드 인터페이스 주석
  또는 별도 계약 문서)로 먼저 합의한 뒤 병렬 진행한다.
- 각 `feat-*` 에이전트는 자신이 담당하는 기능 영역의 파일만 신규/수정하며, 공용 모델 파일
  (`Sample.h`, `Order.h`, `OrderStatus` 관련 파일, `DataStore.h/cpp`, `Json.h/cpp`)은
  `project-bootstrap`이 확정한 이후에는 구조적으로 변경하지 않는다 (버그 수정 등 예외 상황은
  `systematic-debugging` 스킬로 원인 분석 후 최소 변경).

## 7. Clean Code 원칙

- **네이밍**: PoC 컨벤션을 따라 클래스는 PascalCase, 멤버 변수는 camelCase(+ 트레일링 언더스코어,
  예: `nextSampleId_`), 함수는 PascalCase(`AddSample`, `GetAllSamples` 등 PoC 표기 준수).
- **책임 분리**: MVC 3계층(Model/View/Controller) 경계를 넘나드는 로직을 작성하지 않는다. 예를 들어
  View 계층에서 직접 파일 I/O나 상태 전이 로직을 수행하지 않는다.
- **중복 제거**: 상태 전이, 수율/실생산량 계산 등 여러 기능(예: `feat-order-approval`과
  `feat-production-line`)에서 공통으로 필요한 계산 로직은 공용 유틸/모델 계층에 단일 구현으로 둔다.
- 코드 작성 완료 후에는 `requesting-code-review` 스킬로 리뷰를 요청하고, 리뷰 피드백은
  `receiving-code-review` 스킬 원칙에 따라 맹목적으로 수용하지 않고 기술적으로 타당성을 검증한 뒤
  반영한다. 리뷰 결과는 항상 사용자 확인을 받는다.
- 막히는 문제(버그, 예상치 못한 동작)가 발생하면 임의로 우회하지 않고 `systematic-debugging` 스킬로
  근본 원인을 파악한 뒤 수정한다.
- 작업 완료를 보고하기 전에는 `verification-before-completion` 스킬에 따라 실제 빌드/실행 결과로
  검증한다.

## 8. PoC 4종 참고 자산

아래 4개 Repository는 이미 구현이 완료된 PoC이며, 본 프로젝트의 구조적 기반이 된다. 임의로 다른
아키텍처를 새로 창작하지 않고 아래 구조를 우선 재사용/확장한다.

| PoC | Repository | 재사용 대상 |
|---|---|---|
| MVC 스켈레톤 | [ConsoleMVC-jyp-5383](https://github.com/jin5383/ConsoleMVC-jyp-5383) | `MVC_poc/Controller`, `MVC_poc/Model`, `MVC_poc/View` 구조, `main.cpp`의 `sos::controller::AppController::Run()` 진입점 패턴 |
| 데이터 영속성 | [DataPersistence-jyp-5383](https://github.com/jin5383/DataPersistence-jyp-5383) | `Json.h/cpp`, `Sample.h`, `Order.h`, `DataStore.h` (CRUD + Load/Save) |
| 데이터 모니터링 | [DataMonitor-jyp-5383](https://github.com/jin5383/DataMonitor-jyp-5383) | `DataRepository.h/cpp`, `Monitor.h/cpp` (콘솔 조회 방식) |
| 더미 데이터 생성 | [DummyDataGenerator-jyp-5383](https://github.com/jin5383/DummyDataGenerator-jyp-5383) | `DataStore` + `DummyGenerator.h/cpp` (테스트 데이터 적재) |

## 9. 커밋 컨벤션

- 커밋은 기능/수정 단위로 의미 있게 나눈다 (한 커밋 = 한 가지 논리적 변경). 여러 기능을 하나의
  커밋에 뭉치지 않는다.
- 커밋 메시지 형식: `<type>: <설명>` (예: `feat: 시료 등록 기능 구현`, `fix: 재고 부족 판정 로직 수정`,
  `test: 실생산량 계산 단위 테스트 추가`, `docs: PRD.md 데이터 모델 갱신`, `refactor: DataStore CRUD
  중복 제거`).
- 작업 완료 후 병합/정리 방식은 `finishing-a-development-branch` 스킬을 따른다.

## 10. 문서/의사결정 규칙

- `PRD.md`, `CLAUDE.md`는 Phase 2 이후 모든 에이전트의 컨텍스트 기준이다. 두 문서와 상충하는 임의
  설계를 도입하지 않는다.
- spec.md/ui-examples.md/PoC 코드 어디에도 근거가 없는 사항(예: 재고 판정 임계값, 동시성 처리 방식
  등)은 `PRD.md` 10장 "미정 항목"에 이미 정리되어 있다. 이 항목에 해당하는 설계 결정이 필요할 때는
  임의로 창작하지 말고 `brainstorming` 스킬로 사용자에게 먼저 확인한다.
- 요구사항/설계에 변경이 발생하면 반드시 `PRD.md`를 함께 갱신하고, 변경 사항을 커밋 메시지에 명시한다.
