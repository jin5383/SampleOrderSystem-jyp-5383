# SampleOrderSystem

반도체 시료 생산주문관리 시스템. 가상의 반도체 회사 "S-Semi"의 시료(Sample) 등록, 고객 주문 접수,
승인/거절, 생산 라인 운영, 출고 처리를 콘솔(CLI)에서 관리하는 C++ 애플리케이션이다.

자세한 요구사항/설계 배경은 [`PRD.md`](PRD.md), 작업 컨벤션은 [`CLAUDE.md`](CLAUDE.md)를 참고한다.

## 프로젝트 구성

- 언어/툴체인: C++ (Visual Studio, MSBuild)
- 솔루션: `Semi.slnx`
  - `Semi/Semi.vcxproj` — 애플리케이션 본체 (`Semi.exe`): 이걸 실행해주세요!!
  - `SemiTests/SemiTests.vcxproj` — 도메인 로직 단위 테스트 (`SemiTests.exe`)
- 아키텍처: MVC 3계층 (`Controller/`, `Model/`, `View/`), 최상위 네임스페이스 `sos`
  - `sos::controller` — 메뉴 흐름 제어 (`AppController`, `SampleController`,
    `OrderController`, `ProductionLineController`, `MonitoringController`,
    `ShippingController`)
  - `sos::model` — 도메인 모델/영속성 (`Sample`, `Order`, `OrderStatus`,
    `ProductionQueueItem`, `DataStore`, `ProductionScheduler`, `StockUtils`,
    `DateTimeUtils`, 자체 구현 JSON 라이브러리 `Json.h/cpp`)
  - `sos::view` — 콘솔 입출력/화면 렌더링 (`ConsoleView`)
- 외부 라이브러리 없음 (표준 라이브러리 + 자체 구현 JSON 파서만 사용)

## 빌드 방법

Visual Studio (MSBuild) 기준으로 빌드한다.

## 주의 사항

종료 시에는 메인 메뉴에서 "0. 종료" 를 클릭해야지만 해당 세션의 정보가 저장된다.

### Visual Studio에서 빌드

1. `Semi.slnx`를 Visual Studio로 연다.
2. 구성(Configuration)/플랫폼(Platform)을 `Debug`/`x64` (또는 `Release`/`x64`)로 설정한다.
3. 빌드(F7 또는 `빌드 > 솔루션 빌드`)를 실행한다.
4. 결과 실행 파일은 `x64/Debug/Semi.exe` (또는 `Release`)에 생성된다.

### 명령줄(MSBuild)에서 빌드

```
"<Visual Studio 설치 경로>\MSBuild\Current\Bin\amd64\MSBuild.exe" Semi.slnx -p:Configuration=Debug -p:Platform=x64 -m
```

`Semi.slnx`는 `Semi.vcxproj`(본체)와 `SemiTests.vcxproj`(테스트)를 함께 빌드한다.

## 실행 방법

빌드 후 생성된 실행 파일을 저장소 루트(`C:\reviewer\Semi`)에서 실행한다. 데이터 파일 경로가
실행 위치를 기준으로 한 상대 경로(`data/samples_orders.json`)이기 때문에, 반드시 저장소 루트
디렉터리(또는 `data/` 폴더가 있는 위치)에서 실행해야 한다.

```
x64\Debug\Semi.exe
```

실행하면 콘솔 메인 메뉴가 표시된다. 메뉴 진입 시마다 현재 일시, 등록 시료 수, 총 재고, 전체 주문
수, 생산라인 대기 건수 요약이 함께 표시된다.

```
1. 시료 관리
2. 시료 주문
3. 주문 승인/거절
4. 모니터링
5. 생산라인 조회
6. 출고 처리
0. 종료
```

## 주요 기능

| 메뉴 | 기능 | 설명 |
|---|---|---|
| 1. 시료 관리 | 시료 등록/조회/검색 | 이름, 평균 생산시간, 수율을 입력해 시료를 등록한다. 재고는 등록 시 항상 0으로 시작하며, 등록된 시료 목록 조회 및 이름 검색을 지원한다. |
| 2. 시료 주문 | 주문(예약) 생성 | 시료 ID, 고객명, 수량을 입력받아 `RESERVED` 상태의 주문을 생성한다. 예약 단계에서는 재고를 차감하지 않는다. |
| 3. 주문 승인/거절 | 승인/거절 처리 | `RESERVED` 주문만 나열한다. 승인 시 가용 재고(물리 재고 − 기존 `CONFIRMED`/`PRODUCING` 주문 선점분)를 기준으로 충분하면 즉시 `CONFIRMED`, 부족하면 부족분만큼 생산 큐에 등록하고 `PRODUCING`으로 전환한다. 승인 전 예상 부족 수량/실생산량/예상 생산시간을 미리보기로 보여준다. 거절 시 `REJECTED`로 전환한다. |
| 4. 모니터링 | 상태별/재고별 현황 | `RESERVED`/`CONFIRMED`/`PRODUCING`/`RELEASE` 상태별 건수(`REJECTED`는 집계 제외)와, 시료별 재고 수량 및 여유/부족/고갈 상태(`CONFIRMED`+`PRODUCING` 수요 합계 기준)를 실시간으로 재계산해 보여준다. |
| 5. 생산라인 조회 | FIFO 생산 큐 조회 | 단일 생산 라인의 현재 진행 중(`IN_PROGRESS`) 항목의 진행률과 대기(`WAITING`) 중인 주문 목록을 FIFO 순서로 보여준다. 프로그램 재실행 시 저장된 절대 시각(`startTime`/`endTime`)과 현재 시각을 비교해 완료된 항목을 자동으로 `DONE` 처리하고 다음 항목을 이어서 진행시킨다. |
| 6. 출고 처리 | 출고 실행 | `CONFIRMED` 주문만 나열한다. 출고 실행 시 상태를 `RELEASE`로 전환하고, 그 시점에 해당 주문이 선점하고 있던 수량만큼 시료의 물리적 재고(`Sample.stock`)를 차감한다. |

### 주문 상태 전이

```
RESERVED --거절--> REJECTED (종료)
RESERVED --승인(재고 충분)--> CONFIRMED
RESERVED --승인(재고 부족)--> PRODUCING --생산 완료--> CONFIRMED
CONFIRMED --출고--> RELEASE (종료)
```

## 데이터 파일

- 위치: `data/samples_orders.json` (실행 파일의 현재 작업 디렉터리 기준 상대 경로,
  `sos::model::kDefaultDataFilePath`에 정의됨)
- 내용: 등록된 시료(Sample), 주문(Order), 생산 큐(ProductionQueueItem)를 자체 구현 JSON 포맷으로
  직렬화하여 저장한다. 프로그램을 재실행해도 데이터와 생산 큐 진행 상태가 유지된다.
- 이 파일은 실행 시 자동 생성/갱신되는 런타임 데이터이므로 `.gitignore`에 의해 버전 관리에서
  제외된다.

## 테스트

`SemiTests` 프로젝트는 도메인 모델/영속성/재고 계산/생산 큐 로직에 대한 단위 테스트를 포함한다
(자체 구현 경량 테스트 프레임워크, `SemiTests/TestFramework.h`).

빌드 후 다음과 같이 실행한다.

```
x64\Debug\SemiTests.exe
```

정상 실행 시 각 테스트의 `[PASS]`/`[FAIL]` 목록과 함께 마지막에 `N tests run, N passed, 0 failed.`
형태의 요약이 출력된다.
