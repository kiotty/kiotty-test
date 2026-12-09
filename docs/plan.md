# Kiotty-Test 구현 계획

- 근거 문서: [requirement.md](requirement.md)
- 개발 절차: `ks` (kiotty-spec) 12단계. 사양 DB는 `.kiotty/spec.kisp`
- 작성일: 2026-12-07 (4차 개정: 접두사 치환 방식과 배포 스크립트 확정, exp04 반영)
- 상태: 0.1.0 릴리스 (2026-12-08, tag `v0.1.0`). Step 1~9 확정, Step 10~12는 하지 않는다 (사용자 결정). 사양의 원본은 `ks` DB이고, 이 문서는 계획 당시의 기록이다.

이 문서의 item은 `ks`의 Kind(CR, REQ, RULE/PRULE, UI, DSN, UT, MS, ST, E2E)에 맞춰 쪼갰다.
ID는 문서 안에서 서로 가리키기 위한 임시 번호다. `ks item add`에 `--id`로 넘기거나 발급받은 ID로 바꿔 쓴다.

---

## 1. 확정된 결정

| 항목 | 결정 | 출처 |
|:--|:--|:--|
| 개발 절차 | `ks` 12단계. 단계마다 사용자가 `ks checkpoint complete --actor user`로 확정한다. | 사용자 |
| 최소 C++ 표준 | C++17 (공통 수칙 RULE-002와 같다) | 사용자 |
| GUI 스택 | Tauri. 위치는 `app/viewer` | 사용자 |
| 테스트 정보 수집 | 링커 섹션의 정적 메타데이터. 테스트를 실행하지 않고 수집한다. | exp01 |
| Test ID | 문자열이 아니라 C++ 식별자. 환경 타입은 TEST 정의에서 선언한다. | 사용자 Q7, exp02 |
| 실행 순서 | 정적 참조 그래프로 실행 전에 정한다. 재귀 호출이 없다. | 사용자 Q8, exp02 |
| 매크로 이름 | `CRITERIA_*`로 통일, `_THAN` 표기, `CRITERIA_TRUE`/`CRITERIA_FALSE` 추가 | 사용자 Q1, Q2, Q4 |
| 이벤트 파일 | 길이 머리가 붙은 가변 길이 레코드를 append한다. | 사용자 Q11 |
| 이벤트 파일·AI 리포트 | 별도 산출물이 아니라 헤더 안에 구현한다. | 사용자 |
| 스레드 | 테스트 본문을 실행하는 단일 스레드만 지원한다. | 사용자 Q18 |
| Android | JNI는 헤더에 `#ifdef`로 넣고, Kotlin 러너는 Android 모듈로 제공한다. 천천히 진행한다. | 사용자 Q17, exp03 |
| single header 위치 | `include/`의 헤더 하나에 전부 넣고 그 파일을 직접 개발한다. 생성물이 아니다. | 사용자 N1 |
| 매크로 접두사 | 기본값 `KT_`. 스크립트가 사용자 지정 접두사로 기계적으로 바꾼 헤더를 내준다. 접두사는 대소문자를 가리지 않고 받아 `KT_`·`kt_`·`kt` 세 꼴을 모두 바꾼다. Organization·project 인자는 두지 않는다. | 사용자 5.2, N1, N2, M1, M2 |
| 배포 스크립트 | `.sh`와 `.ps1` 두 개. 같은 입력에서 바이트 단위로 같은 결과를 낸다. | 사용자 M1, exp04 |
| 후행 조건 | 참조 테스트의 성패와 무관하게 항상 마지막에 실행한다. 대상 TEST가 실패했으면 실행하지 않고 실패 처리한다. | 사용자 N3 |
| ID 표시 | 식별자 그대로 보여 준다. `-`가 든 ID는 `_`로 바꿔 쓴다. | 사용자 N4 |
| Suite 태그 필터 | 고른 Suite 중 하나라도 속하면 보여 준다. | 사용자 N5 |
| 이번 범위 | 라이브러리(CR-001·002·003·005)만 시스템 테스트(Step 9)까지 진행한다. | 사용자 (Step 4 검토) |
| 뷰어 | 이번 릴리스 범위에서 뺐다 (CR-007, CR-004 거부). REQ-025~029와 UI-500~504는 지웠고 요약은 [viewer_backlog.md](viewer_backlog.md)에 있다. 다시 시작할 때 새 CR로 반응형 HTML 시안부터 논의한다. | 사용자 (CP-0009) |
| macOS·Linux | 지원한다. 이 PC에서 빌드할 수 없으므로 GitHub Actions(`.github/workflows/checks.yml`)에서 확인한다 (CR-008). | 사용자 (CP-0009) |
| 설계 뷰 | 설계는 논리 뷰(모듈, 의존 방향 관계), 프로세스 뷰(DSN-18~22, 동작 흐름 5단계), 개발 뷰(DSN-01, 17), 배치 뷰(DSN-23~26, 형태마다 하나)로 나눈다. 개요 항목은 두지 않는다. | 사용자 (CP-0009) |
| 테스트 구분 | 유닛(`tests/unit/`)은 같은 프로세스에서 논리·프로세스 뷰 설계를 확인한다. 시스템(`tests/system/`)은 배치 뷰 형태를 밖에서 보고(종료 코드, 출력, 이벤트 파일, JUnit 결과) 요구사항 인수 조건을 확인한다. | 사용자 (CP-0009) |

## 2. 산출물과 디렉토리

| 산출물 | 내용 | 위치(안) |
|:--|:--|:--|
| A. 테스트 라이브러리 | C++17 single header. 이벤트 파일 기록, AI 리포트, JNI 브리지를 모두 포함한다. | `include/kiotty_test.hpp` |
| D. Android 모듈 | Kotlin JUnit 러너 | `android/` |
| F. 배포 도구 | `KT_` 접두사를 사용자 지정 접두사로 바꾼 헤더를 내주는 스크립트 | `tools/export_header.sh`, `tools/export_header.ps1` |
| G. 빌드 스킬 | 저장소 `build` 스킬 | `.claude/skills/build/` |

헤더는 `include/`에 있는 파일 하나가 원본이다. 공통 수칙 RULE-069(여러 파일로 개발하고 `single_header/`는 스크립트로 생성)와 RULE-033(파일 400줄)은 전용 수칙 PRULE-008로 대체한다.

F는 원본 헤더의 접두사만 기계적으로 바꾼다. 서로 다른 접두사의 헤더 두 개가 한 프로그램에 들어가도 충돌하지 않으려면 매크로뿐 아니라 namespace와 링커 섹션 이름도 함께 바뀌어야 한다. 그래서 헤더 안의 모든 이름을 `KT_`(매크로), `kt`(namespace), `kt_`(내부 식별자와 섹션) 세 가지 꼴로만 짓는다 (PRULE-005).

스크립트는 접두사를 대소문자 구분 없이 받는다. 끝의 `_`는 있어도 없어도 된다.

| 입력 | 매크로 | namespace | 내부 이름·섹션 |
|:--|:--|:--|:--|
| `acme`, `ACME`, `Acme_`, `ACME_` | `ACME_STEP` | `acme` | `acme_meta` |
| `AcmeNet_` | `ACMENET_STEP` | `acmenet` | `acmenet_meta` |
| `9abc`, `ac-me` | 거부 (종료 코드 2) | | |

사용법:

```sh
tools/export_header.sh  <접두사> <출력 경로> [입력 헤더]
tools/export_header.ps1 -Prefix <접두사> -Output <출력 경로> [-InputHeader <입력 헤더>]
```

입력 헤더의 기본값은 `include/kiotty_test.hpp`다. 스크립트는 다음 경우 아무것도 쓰지 않고 종료 코드 1로 멈춘다.

1. HEAD가 git tag 위가 아니다.
2. tag가 버전 꼴(`v1.2.3` 또는 `1.2.3`)이 아니다.
3. 입력 헤더가 git에 없거나 tag 이후 수정됐다.
4. 바꾼 뒤에도 `KT_`, `kt_`, `kt` 꼴이 남아 있다.

## 3. 실험 결과

실험 소스는 `temp/`에 있다. 빌드 산출물은 지웠다.

### 3.1 exp01 — 정적 메타데이터 수집 (`temp/exp01_static_meta`)

`TEST`, `STEP`, `CRITERIA`가 `constexpr` 메타데이터와 그 포인터를 전용 링커 섹션에 둔다. 프로그램은 섹션을 훑어 테스트를 실행하지 않고 전체 목록을 얻는다.

| 확인 항목 | MinGW g++ 12 `-O2` | NDK 28 clang, SM-X710 (arm64, API 36) 실기 | MSVC 18 `/O2 /OPT:REF` |
|:--|:--|:--|:--|
| `STEP(1,1,"...") { }` 블록, 깊이 1~4 | 동작 | 동작 | 동작 |
| CRITERIA 실패 시 즉시 return | 동작 | 동작 | 동작 |
| 실행되지 않은 분기까지 수집 | 12개 중 12개 | 12개 중 12개 (`--gc-sections` 포함) | **12개 중 9개** |

1. 수집은 엄밀한 compile time이 아니라 link time 정적 테이블이다. 실행 시작 시점에 테스트를 돌리지 않고 전부 읽으므로 GUI 요구는 충족한다.
2. ELF에서 `--gc-sections`를 쓰려면 `retain` 속성이 필요하다.
3. MSVC는 슬롯을 `volatile` 포인터로 두고 참조해야 남는다.
4. **해결 (exp06)**: MSVC `/O2`는 도달 불가로 증명한 분기의 지역 static 슬롯을 버리고(6/12), clang은 상수 조건 분기를 `-O0`에서도 코드로 만들지 않는다(8/12). 본문 안 슬롯을 GCC는 지역 static, clang·MSVC는 템플릿 `static inline` 멤버로 두면 링크 후 12/12가 남는다 (MinGW `--gc-sections`, MSVC `/OPT:REF /OPT:ICF`, NDK 실기). 매크로는 슬롯을 거쳐 정의를 읽어야 한다. 슬롯이 참조되지 않으면 `/Od`에서도 사라진다.
5. macOS(Mach-O)와 Linux 데스크톱은 확인하지 못했다.

### 3.2 exp02 — 식별자 ID, 타입 있는 선행 조건, 후행 조건, Suite (`temp/exp02_typed_precondition`)

MinGW, MSVC, Android 실기 모두 같은 결과다. 정적 항목 24개 중 24개를 수집했다.
공통 수칙의 빌드 옵션(RULE-023) `-Wall -Wextra -Werror -Wconversion -Wsign-compare -Wshadow -Wswitch -fno-exceptions -fno-rtti`에서 경고 없이 빌드된다. MSVC는 `/W4 /WX /GR-`.

```cpp
KT_TEST_DECLARE(UNIT_CTX_01, Context);          // 뒤에 정의될 TEST를 미리 알린다

KT_TEST(UNIT_FILE_01, "파일을 연다.", File)      // 세 번째 인자가 환경 타입
{
    auto context = KT_PRE_CONDITION(UNIT_CTX_01);
    KT_CHECK_PRECONDITION(1, context);          // 1. Context가 성공적으로 초기화되었다. (UNIT_CTX_01)

    File file{0};
    KT_STEP(1, "Context로 파일을 연다.") {
        file.descriptor = context.value().id + 3;   // value()가 Context& 를 돌려준다
        KT_CRITERIA_EQUAL(1, 1, "파일 기술자는 Context ID + 3 이어야 한다.", file.descriptor, 10);
        KT_CRITERIA_TRUE(1, 2, "파일이 열려 있어야 한다.", file.descriptor != 0);
    }
    KT_SUCCESS(file);
}

KT_POST_CONDITION(UNIT_CTX_01, "Context를 성공적으로 해제하였다.")
{
    auto context = KT_PRE_CONDITION(UNIT_CTX_01);
    KT_CHECK_PRECONDITION(1, context);
    KT_STEP(1, "Context를 해제한다.") { releaseContext(context.value()); }
}

KT_SUITE(FILE_SUITE, "UNIT_FILE_*", "UNIT_CTX_01");
```

확인한 것:

| 항목 | 결과 |
|:--|:--|
| 환경 타입 (Q7) | `KT_PRE_CONDITION(ID)`가 타입을 지정하지 않아도 `Env<T>`를 돌려준다. ID 오타와 타입 불일치는 컴파일 오류다. |
| 제약 | ID는 C++ 식별자여야 한다 (`UNIT-CTX-01` → `UNIT_CTX_01`). `KT_TEST_DECLARE`는 같은 파일에서 그 `KT_TEST`가 이미 위에 있으면 필요 없다. 아래에 정의된 TEST나 다른 파일의 TEST를 참조할 때만 쓴다 (함수 전방 선언과 같다). 예제는 이를 보이려고 일부러 순서를 뒤집었다. |
| 실행 순서 (Q8) | `KT_CHECK_PRECONDITION`이 섹션에 남긴 참조로 실행 전에 순서를 정한다. 정의 순서와 무관하게 선행 TEST가 한 번, 먼저 실행된다. 순환 참조는 실행 전에 오류다. 재귀가 없어 RULE-011을 지킨다. |
| 후행 조건 (Q9) | 대상 TEST를 직접·간접으로 쓰는 모든 TEST가 끝난 뒤 실행된다. 대상 TEST가 실패했으면 실행하지 않고 실패로 기록한다. |
| Suite (Q10) | Suite를 고르면 패턴에 맞는 TEST와 그 선행 TEST, 해당 후행 조건만 실행된다. |
| 환경 수명 | 모든 테스트가 끝난 뒤 생성 역순으로 소멸한다. |

한계: 실행되지 않는 분기 안의 `KT_CHECK_PRECONDITION`도 정적 참조로 잡혀, 그 선행 TEST가 실행된다. 감수한다 (사용자 확인).

**실행 순서가 정해지는 방법**

1. `KT_TEST(UNIT_CTX_01, …, Context)`는 전역 상수 `kt_meta_UNIT_CTX_01`(이 TEST의 메타데이터)을 만든다.
2. `KT_PRE_CONDITION(UNIT_CTX_01)`이 돌려주는 값의 타입은 `Env<Context, &kt_meta_UNIT_CTX_01>`이다. 어느 TEST의 환경인지가 값이 아니라 **타입**에 들어 있다.
3. `KT_CHECK_PRECONDITION(1, context)`는 `context`의 타입에서 대상 TEST를 컴파일 시점에 꺼내, `{소유 TEST = 지금 이 TEST, 대상 TEST = UNIT_CTX_01, 번호 = 1}`이라는 정적 기록을 STEP·CRITERIA와 같은 링커 섹션에 남긴다. 이 줄이 실행되지 않아도 기록은 실행 파일 안에 있다.
4. 실행기는 시작할 때 섹션을 훑어 이 기록들을 모은다. "A가 B를 필요로 한다"는 화살표의 목록이 된다.
5. 화살표가 모두 채워진 TEST부터 고르는 일을 반복해 순서를 정한다(위상 정렬). 더 고를 것이 없는데 남은 TEST가 있으면 순환이다.
6. 그 순서대로 실행한다. `KT_PRE_CONDITION`은 실행 시점에는 이미 끝난 선행 TEST의 결과와 환경을 조회만 한다.

즉 순서를 정하는 것은 실행 중의 호출이 아니라, 컴파일러가 실행 파일에 심어 둔 참조 기록이다.

### 3.3 exp03 — Android JUnit 계측 테스트 (`temp/exp03_android_junit`)

Gradle 라이브러리 모듈 하나에 CMake 네이티브 라이브러리(exp02의 테스트 + JNI 함수 3개)와 Kotlin 러너를 넣고, SM-X710에서 `connectedDebugAndroidTest`로 실행했다.

```
testsuite dev.kiotty.exp03.NativeTests  tests=7 failures=3
- UNIT_CTX_01 Context가 성공적으로 초기화되었다.
- UNIT_BAD_01 실패하는 선행 조건이다.
    java.lang.AssertionError: 통과조건 1 실패: 항상 참인 값은 거짓이어야 한다.
    과정 1: 일부러 실패한다.
    at kiotty.UNIT_BAD_01(tests.cpp:50)
- UNIT_BAD_02 실패한 선행 조건을 쓴다.
    java.lang.AssertionError: 선행조건 1 실패: 실패하는 선행 조건이다. (UNIT_BAD_01)
    at kiotty.UNIT_BAD_02(tests.cpp:58)
- UNIT_BAD_01 (후행) 실패한 선행 조건을 정리한다.
    java.lang.AssertionError: 선행 테스트가 실패하여 실행하지 않았다.
- UNIT_FILE_01 파일을 연다.
- UNIT_FILE_02 파일을 읽는다.
- UNIT_CTX_01 (후행) Context를 성공적으로 해제하였다.
```

실패 3건은 실험이 일부러 넣은 것이다. kiotty TEST 하나가 JUnit 테스트 하나로 보고되고, 실패에 과정·통과조건·C++ `파일:줄`이 실린다.
확인하지 못한 것: Android Studio 화면에서 `tests.cpp:50`이 클릭되는지, 로컬 JVM Unit Test, 기대 값·실제 값 표시(프로토타입이 값을 문자열로 남기지 않는다).

### 3.4 exp04 — 접두사 치환과 배포 스크립트 (`temp/exp04_prefix`)

exp02의 헤더(섹션 이름을 `kt_meta`로 바꾼 것)에 `.sh`와 `.ps1`을 돌려 확인했다.

| 확인 항목 | 결과 |
|:--|:--|
| 실패 경우 4가지 (tag 없음, 버전 아닌 tag, 헤더 수정됨, 잘못된 접두사) | `.sh`, `.ps1` 모두 정해진 종료 코드와 이유를 낸다. |
| `acme`, `ACME_`, `AcmeNet_` 입력 | `.sh`와 `.ps1`의 출력이 바이트 단위로 같다. `acme`와 `ACME_`의 출력도 같다. |
| 원본 `KT_` 헤더와 `ACMENET_` 헤더를 한 프로그램에 링크 (같은 Test ID `UNIT_CTX_01`을 양쪽에 정의) | MinGW, MSVC, Android 실기 모두 충돌 없이 각자 자기 테스트만 실행한다. |

알게 된 것:

1. Git Bash의 `sed`는 CRLF를 LF로 바꾸고 PowerShell은 그대로 둔다. 두 스크립트 모두 LF로 출력하도록 맞췄다. 저장소의 헤더와 스크립트는 `.gitattributes`로 LF를 고정한다.
2. Windows PowerShell 5.1은 BOM 없는 UTF-8 스크립트의 한글을 깨뜨린다. `.ps1`은 ASCII만 쓴다.
3. MSVC는 실행 파일 안의 섹션 이름을 8자로 자른다 (`acmenet_meta` → `acmenet_`). 그래도 섹션은 합쳐지지 않는다. 앞 8자가 같은 `ACMENETWORK_`와 `ACMENETWORKS_` 헤더를 원본 `KT_` 헤더와 함께 링크하면, 실행 파일에 `acmenetw` 섹션이 두 개 따로 생기고 세 실행기가 각자 자기 테스트만 실행한다 (MinGW, MSVC). 섹션을 묶는 일은 잘리기 전의 전체 이름으로 끝나고, 8자 잘림은 표시 이름에만 적용된다.
4. 섹션 이름은 `<접두사>_meta` 전체를 쓴다. 접두사 앞 몇 글자만 따서 짧게 만들면 `acme`와 `acmenet`처럼 앞부분이 같은 접두사가 모든 플랫폼에서 같은 섹션을 쓰게 되고, 한 실행기가 다른 namespace의 메타데이터를 읽는다.

### 3.5 exp07 — 링커 GC와 전체 프로그램 최적화에서 슬롯 보존 (`temp/exp07_gc_anchor`, MS-01)

MS-01의 자체 검증(`tests/platform_check`)이 MinGW `--gc-sections`에서 참조 없는 파일 범위 슬롯을 찾지 못해 실패했다. `KT_SUITE`와 TEST 슬롯이 바로 이런 슬롯이다.

| 조건 | 결과 |
|:--|:--|
| MinGW `-O2 --gc-sections`, 참조 없는 슬롯만 있는 번역 단위 | 슬롯이 사라진다. GCC는 한 번역 단위의 `kt_meta$m`을 입력 섹션 하나로 내므로, 그 안의 무엇 하나라도 참조되면 모두 남는다. |
| MSVC `/O2 /Gw /OPT:REF` | 남는다. |
| MSVC `/GL /LTCG` (Visual Studio Release 기본) | 다른 번역 단위의 슬롯이 사라진다. exp06의 본문 슬롯도 10/12만 남는다. |
| 해결: 루트 슬롯마다 `static const bool ..._kept = isSlotKept(slot)`, clang·MSVC 본문 슬롯은 `SlotOf::keep()`이 `is_kept`를 인스턴스화 | MinGW(`-flto` 포함), NDK arm64(`-flto` 포함, 실기), MSVC(`/GL`, `/O2`, `/Od`) 모두 12/12. |

초기화는 `volatile` 슬롯을 읽어 지워지지 않는다. 힙을 쓰지 않고 다른 정적 객체에 기대지 않으므로 초기화 순서 문제가 없다. DSN-02에 반영했다. UT-01은 `/GL`과 `-flto` 빌드를 함께 확인해야 한다 (MS-02).

### 3.6 exp08 — clang이 죽은 분기의 정의를 0으로 남김 (`temp/exp08_clang_dead_node`, MS-02)

UT-01을 실기에서 돌리자 NDK clang에서만 TEST가 5개로 나왔다. 상수 조건(`const int value{2}; if (value < 0)`)으로 죽은 분기 안의 STEP·CRITERIA 정의 2개가 모든 필드 0으로 남아 TEST(종류 0)로 읽힌 것이다. `-O0`에서도 같다. clang은 상수로 접히는 if의 죽은 가지를 코드로 만들지 않고, 함수 안 static은 그 선언문을 만들 때 초기값을 채우므로, 템플릿 슬롯이 주소만 참조한 노드는 빈 저장소가 된다. exp06은 슬롯이 null이 아닌지만 세어 이것을 놓쳤다.

| 시도 | 결과 |
|:--|:--|
| 노드에 `__attribute__((used))` | 그대로 0 |
| 노드 앞에 고유 레이블, 실행되지 않는 매크로 가지에서 그 레이블로 `goto` | clang은 레이블이 든 가지를 만든다. `-O0`, `-O2`, `-flto` 모두 12/12, 빈 정의 0 (실기) |

레이블 방식을 DSN-02와 헤더에 반영했고, MinGW·MSVC·NDK arm64·armv7에서 UT-01이 내용까지 통과한다. `if constexpr`로 버려진 문장 안의 정의는 여전히 남지 않는다 (제약). UT-01 검사는 이제 개수뿐 아니라 정의의 ID·설명·줄·번호가 비어 있지 않은지도 본다.

## 4. Android 연동 use-case

exp03에서 실제로 돈 구성을 사용자 프로젝트 관점으로 옮긴 것이다. 사용자가 쓰는 코드는 아래 네 조각이 전부다.

**1) Gradle** — kiotty의 Android 모듈을 테스트 의존성으로 넣는다.

```kotlin
// mylib/build.gradle.kts
android {
    defaultConfig { testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner" }
    externalNativeBuild { cmake { path = file("src/androidTest/cpp/CMakeLists.txt") } }
}
dependencies {
    androidTestImplementation("<organization>:kiotty-test-android:<version>")
}
```

**2) CMake** — 테스트 소스를 공유 라이브러리로 묶는다.

```cmake
add_library(mylib_tests SHARED context_tests.cpp file_tests.cpp kiotty_entry.cpp)
target_link_libraries(mylib_tests PRIVATE mylib)
```

**3) C++** — 파일 하나에서만 JNI 구현을 켠다. JNI 함수를 직접 쓰지 않는다.

```cpp
// kiotty_entry.cpp
#define KT_ENABLE_JNI
#include "kiotty_test.hpp"
```

**4) Kotlin** — 세 줄짜리 클래스가 네이티브 TEST 전체를 JUnit에 올린다.

```kotlin
@RunWith(KiottyTestRunner::class)
@KiottyLibrary("mylib_tests", suite = "FILE_SUITE")   // suite는 생략 가능
class MylibNativeTests
```

실행하면 Android Studio 테스트 창에 TEST마다 한 줄이 생기고, 실패한 줄에 3.3절과 같은 메시지가 나온다.
로컬 JVM Unit Test는 같은 Kotlin 클래스를 `src/test`에 두고, 호스트용으로 빌드한 `mylib_tests` 공유 라이브러리를 `java.library.path`에 넣는 방식으로 계획한다 (미검증, R6).

**Android 모듈을 배포하는 방법**

| 방법 | 비용 | 특징 |
|:--|:--|:--|
| 소스 포함 (`includeBuild` 또는 git submodule) | 무료, 설정 없음 | 지금 바로 된다. 버전은 git tag로 고정한다. |
| JitPack | 공개 GitHub 저장소는 무료 | git tag에서 바로 빌드해 준다. "버전 = git tag" 정책과 맞는다. |
| Maven Central | 무료, 네임스페이스 인증과 서명 필요 | 가장 표준적이다. 초기 설정이 번거롭다. |
| GitHub Packages | 무료 | 받는 쪽도 토큰이 필요해 불편하다. |

권장: 소스 포함으로 시작하고, 버전을 처음 낼 때 JitPack을 붙인다. AAR에 헤더를 넣어 CMake `find_package`로 받게 하는 방법(Prefab)은 MS-06에서 따로 실험한다.

## 5. 결정 기록과 남은 질문

### 5.1 답이 끝난 항목

| # | 결정 |
|:-:|:--|
| Q1 | `CRITERIA_*`로 통일한다. |
| Q2 | `_THAN`으로 쓴다. |
| Q3 | `CRITERIA_STRICTLY_NEAR(…, actual, expected, delta)`. |
| Q4 | `CRITERIA_TRUE`, `CRITERIA_FALSE`를 둔다. 값 자체가 boolean일 때만 쓰도록 작성 요령에 적는다. |
| Q5 | CRITERIA 번호는 통과조건 자체의 번호다. |
| Q6 | STEP 블록 밖에서 쓸 값은 블록 밖에서 선언한다. |
| Q7 | ID를 식별자로 쓰고 환경 타입을 TEST 정의에서 선언한다 (3.2절). |
| Q8 | 실행 전에 정적 그래프로 순서를 정한다 (3.2절). |
| Q10 | `KT_SUITE(이름, 패턴…)` (3.2절). enum, `TEST_SUITE_NAME_n`, `ASSEMBLE`을 대체한다. Suite는 최대 63개이고 시작 시 검사한다. |
| Q11 | 길이 머리가 붙은 가변 길이 레코드 (DSN-06). |
| Q12 | Criteria 초기 상태는 `PENDING`. |
| Q13 | 실행기가 TEST 종료를 안다. `SUCCESS`는 환경을 돌려줄 때만 필요하다. |
| Q14 | Use-case 12번은 번호 오류다. |
| Q15 | 릴리스 직전까지 소스 주석을 넣지 않는다 (RULE-041과 같다). |
| Q16 | Unit Test용 호스트 빌드를 제공한다. |
| Q17 | JNI는 헤더에 `#ifdef`, Kotlin은 Android 모듈 (4장). |
| Q18 | 단일 스레드. |
| Q19 | 예외를 켠 빌드에서만 잡아서 실패 처리한다. |

### 5.2 Q20 — 매크로 이름

함수나 클래스로 바꿀 수 없는 이유는 세 가지다. C++17에는 호출 위치를 얻는 `std::source_location`이 없다. 호출 위치마다 정적 메타데이터를 선언해야 실행 전 수집이 된다. CRITERIA 실패 시 호출한 함수에서 return해야 한다. 그래서 매크로는 얇은 껍데기로만 두고 판정·기록·문자열화는 전부 namespace 안의 함수로 둔다 (exp02가 이 구조다).

공통 수칙 RULE-055는 매크로 접두사를 `<ORGANIZATION>_<PROJECT>_`로 정한다. 조직이 `kiotty`, 프로젝트가 `test`면 `KIOTTY_TEST_CRITERIA_IN_HALF_OPEN_RANGE`가 된다.

| 안 | 예 | 평가 |
|:--|:--|:--|
| 접두사 없음 | `TEST`, `STEP` | GoogleTest 등과 바로 충돌한다. |
| 수칙 그대로 | `KIOTTY_TEST_STEP` | 충돌이 없지만 테스트 코드가 길어진다. |
| **`KT_` (권장)** | `KT_STEP` | 짧다. 충돌 가능성은 낮지만 0은 아니다. |

결정: 기본값은 `KT_`다. export 스크립트가 사용자 지정 접두사로 기계적으로 바꾼 헤더를 내준다 (2장). RULE-055의 매크로 항목은 전용 수칙 PRULE-005로 대체한다.

### 5.3 2차 질문의 답

| # | 결정 |
|:-:|:--|
| N1 | `include/`의 single header 하나에 전부 넣는다. 스크립트는 접두사만 바꾼다. |
| N2 | Organization·project 이름을 따로 두지 않는다. 접두사 하나로 구분한다. |
| N3 | 후행 조건은 참조 테스트의 성패와 무관하게 항상 마지막에 실행한다. 대상 TEST가 실패했으면 자원이 할당되지 않은 것이므로 실행하지 않고 실패 처리한다. |
| N4 | ID는 식별자 그대로 보여 준다. |
| N5 | Suite 다중 태그 필터는 "하나라도 속함"이다. |
| N6 | 매크로·파일 포맷·명령행의 인터페이스 종류는 `C 함수`로 넣는다. |
| N7 | 공통 수칙과 어긋나는 부분은 전용 수칙으로 처리한다. |

### 5.4 3차 질문의 답

| # | 결정 |
|:-:|:--|
| M1 | 배포 스크립트는 `.sh`와 `.ps1` 두 개를 만든다. |
| M2 | namespace와 섹션 이름도 함께 바꾼다. 접두사는 대소문자 구분 없이 받아 세 꼴로 바꾼다 (2장). |

남은 질문은 없다.

## 6. 변경 요청 (CR) — Step 1

출처 태그는 `초기 요구`, 진입 단계는 `Step 2`다.

| ID | 제목 | 범위 | 영향 항목 |
|:--|:--|:--|:--|
| CR-001 | 테스트 라이브러리 코어를 만든다 | TEST, STEP, CRITERIA, SUCCESS, 선행·후행 조건, Suite, 실행기 | REQ-001~016, 030~034, 038 |
| CR-002 | 테스트 진행 상황을 파일과 리포트로 내보낸다 | 정적 메타데이터 수집, 이벤트 파일, AI 리포트 (모두 헤더 안) | REQ-017~021 |
| CR-003 | Android 테스트 프레임워크에 연동한다 | JNI 브리지, Kotlin 러너 모듈, 호스트 빌드 | REQ-022~024 |
| CR-004 | GUI 테스트 어플리케이션을 만든다 | `app/viewer` | REQ-025~029 |
| CR-005 | 배포 도구와 문서를 갖춘다 | 접두사 치환 스크립트(`.sh`, `.ps1`), README 버전 명세, 테스트 작성 요령, build 스킬 | REQ-035~037, 041, PRULE |

공통 수칙 편입(`ks remote accept`)은 `ks`가 별도의 변경 요청을 자동으로 만든다.

## 7. 요구사항 (REQ)와 개발 수칙 — Step 2

종류: 기능 = 기능 요구사항, 품질 = 품질 요구사항, 환경 = 환경 요구사항.
기능 요구사항은 인수 조건이 1개 이상 필요하다. "인수 조건 요지"를 `전제 조건 / 행동 / 기대 결과`로 풀어 본문에 쓴다.

### 7.1 라이브러리 코어 (CR-001)

| ID | 종류 | 진술 | 인수 조건 요지 | 근거 |
|:--|:-:|:--|:--|:--|
| REQ-001 | 기능 | 사용자는 식별자인 Test ID와 요약을 명시해 테스트를 정의한다. | TEST 두 개를 정의하고 실행하면 둘 다 ID·요약과 함께 실행된다. | UC 1, Q7 |
| REQ-002 | 기능 | 같은 Test ID가 두 번 정의되면 빌드가 실패한다. | 같은 ID의 TEST 두 개 → 컴파일 또는 링크 오류. | UC 1 |
| REQ-003 | 기능 | STEP은 1~4단계 깊이의 번호와 설명으로 테스트 과정을 표시한다. | `KT_STEP(2,1,2,3,"…")`이 `2.1.2.3`으로 기록된다. 5단계는 컴파일 오류다. | UC 2 |
| REQ-004 | 기능 | STEP은 호출 시 DOING이 되고, 다음 STEP으로 넘어가거나 테스트가 끝나면 SUCCESS가 된다. | STEP 1, 2를 차례로 실행 → STEP 2 진입 시 STEP 1이 SUCCESS. | UC 16 |
| REQ-005 | 기능 | STEP 이후 실행된 CRITERIA가 실패하면 그 STEP은 FAIL이 된다. | STEP 1 안의 CRITERIA 실패 → STEP 1 FAIL, STEP 2는 TO_DO로 남는다. | UC 16 |
| REQ-006 | 기능 | CRITERIA는 1~4단계 깊이의 자체 번호와 설명을 갖고, 실패하면 테스트를 즉시 끝낸다. | 실패한 CRITERIA 뒤의 코드는 실행되지 않는다. | UC 3, Q5 |
| REQ-007 | 기능 | CRITERIA는 EQUAL, NOT_EQUAL, LARGER_THAN, SMALLER_THAN, NO_LESS_THAN, NO_MORE_THAN 비교를 제공한다. | 6종 각각 경계값에서 통과·실패가 맞다. | UC 3, Q2 |
| REQ-008 | 기능 | CRITERIA는 열린·닫힌·반열린·반닫힌 범위 비교를 제공한다. | 4종 각각 양 끝 경계값에서 통과·실패가 맞다. | UC 3 |
| REQ-009 | 기능 | CRITERIA는 delta 이하(NEAR)와 delta 미만(STRICTLY_NEAR) 근접 비교를 제공한다. | 차이가 정확히 delta일 때 NEAR는 통과, STRICTLY_NEAR는 실패한다. | UC 3, Q3 |
| REQ-038 | 기능 | CRITERIA는 boolean 값 하나를 판정하는 TRUE, FALSE를 제공한다. | `KT_CRITERIA_FALSE(…, true)`가 실패한다. | Q4 |
| REQ-010 | 기능 | CRITERIA는 실패 시 종류, actual, expected, expected2, delta를 문자열로 기록한다. | `KT_CRITERIA_EQUAL(…, 3, 4)` 실패 → actual "3", expected "4". | UC 14, 15 |
| REQ-011 | 기능 | TEST는 정의에서 선언한 타입의 환경 객체를 SUCCESS로 돌려주고, 환경은 모든 테스트가 끝날 때까지 유지된다. | `KT_SUCCESS(obj)` 후 다른 TEST가 같은 객체를 얻는다. 소멸은 전체 종료 시점, 생성 역순이다. | UC 4 |
| REQ-012 | 기능 | 환경이 없는 TEST는 SUCCESS() 또는 아무 구문 없이 끝나도 성공이다. 환경을 선언한 TEST가 환경 없이 끝나면 실패다. | 본문이 그냥 끝난 TEST가 SUCCESS다. | UC 4, 16 |
| REQ-013 | 기능 | TEST는 PRE_CONDITION으로 다른 TEST의 환경을 타입 지정 없이 얻고, 그 TEST는 정의 순서와 무관하게 먼저 한 번 실행된다. | 뒤에 정의된 선행 TEST가 먼저 한 번 실행된다. ID 오타는 컴파일 오류다. | UC 5, Q7, Q8 |
| REQ-014 | 기능 | CHECK_PRECONDITION은 선행 조건이 실패했으면 현재 테스트를 실패로 끝내고, 1~4단계 번호로 선행 조건을 표시한다. | 선행 TEST 실패 → 현재 TEST 실패, 선행 조건 항목에 선행 TEST의 요약이 표시된다. | UC 6 |
| REQ-015 | 기능 | POST_CONDITION은 대상 TEST를 직접·간접으로 참조하는 모든 테스트가 끝난 뒤 실행되고, 대상 TEST가 실패했으면 실행되지 않고 실패로 기록된다. | 간접 참조 TEST까지 끝난 뒤 한 번 실행된다. | UC 7, Q9 |
| REQ-016 | 기능 | 사용자는 최대 63개의 이름 있는 Suite에 ID와 wildcard 패턴으로 테스트를 묶고, Suite를 골라 실행한다. | `"UNIT_FILE_*"` Suite만 실행하면 해당 TEST와 그 선행 TEST만 실행된다. | UC 8, Q10 |
| REQ-039 | 기능 | 선행 조건이 순환하면 실행기는 아무 테스트도 실행하지 않고 오류로 알린다. | A→B→A 참조 → 실행 전 오류와 0이 아닌 종료 코드. | Q8 |
| REQ-030 | 환경 | 라이브러리는 C++17 single header 하나다. | `include/`의 헤더 하나만 include해 빌드된다. | 목표 1, N1 |
| REQ-031 | 환경 | 라이브러리는 Windows, Linux, macOS, Android에서 실행된다. | 4개 플랫폼에서 같은 테스트 소스가 빌드·실행된다. | 목표 2 |
| REQ-032 | 품질 | 여러 번역 단위가 헤더를 include해도 링크 오류가 없다. | 번역 단위 2개 이상인 프로젝트가 링크된다. | 목표 1 |
| REQ-033 | 품질 | 라이브러리는 C++ 표준 라이브러리 외의 의존성이 없고, 예외와 RTTI를 끈 빌드에서 동작한다. | `-fno-exceptions -fno-rtti`로 빌드·실행된다. | 비기능 4, RULE-023 |
| REQ-034 | 기능 | Test의 자료구조는 Test, PreCondition, Step, Criteria의 트리 구조를 유지한다. | 실행 결과를 Use-case 15의 구조 그대로 조회할 수 있다. | UC 15 |

### 7.2 파일과 리포트 (CR-002)

| ID | 종류 | 진술 | 인수 조건 요지 | 근거 |
|:--|:-:|:--|:--|:--|
| REQ-017 | 기능 | 테스트 프로그램은 테스트를 실행하지 않고 모든 TEST의 ID, 요약, 선행 조건, 과정, 통과조건, Suite를 수집한다. | 실행되지 않는 분기의 STEP·CRITERIA도 목록에 나온다. | 고민 1, UC 9 |
| REQ-018 | 기능 | 테스트 프로그램은 TEST, STEP, CRITERIA, 선행·후행 조건을 수행할 때마다 테스트 파일에 event를 덧붙인다. | STEP 진입 직후 파일을 읽으면 그 STEP이 DOING이다. | UC 9 |
| REQ-019 | 기능 | 테스트 파일은 길이 머리가 붙은 레코드의 연속이며, 읽는 쪽은 마지막으로 읽은 offset 뒤만 읽는다. 끝이 잘린 파일도 마지막 완전한 레코드까지 읽힌다. | 실행 중 강제 종료한 파일이 오류 없이 읽힌다. | UC 13, Q11 |
| REQ-020 | 기능 | 테스트 프로그램은 종료 시 전체·성공·실패 수와 실패 항목을 짧은 텍스트로 출력한다. | 전부 성공이면 출력이 정해진 줄 수 이하다. | UC 14 |
| REQ-021 | 기능 | 실패 리포트는 Test ID, 실패한 STEP, 실패한 CRITERIA, 기대 값, 실제 값, 소스 위치를 포함한다. | 실패 1건 → 위 6개 항목이 한 블록에 나온다. | UC 14 |

### 7.3 Android 연동 (CR-003)

| ID | 종류 | 진술 | 인수 조건 요지 | 근거 |
|:--|:-:|:--|:--|:--|
| REQ-022 | 기능 | Android Instrumented Test는 JNI로 kiotty TEST를 개별 JUnit 테스트로 실행한다. | Android Studio 결과 창에 TEST마다 한 줄이 나온다. | 목표 3, exp03 |
| REQ-023 | 기능 | 실패한 CRITERIA는 STEP, 설명, 기대 값, 실제 값, C++ 소스 위치를 담은 JUnit 실패로 보고된다. | 실패 메시지에 `파일:줄`과 expected·actual이 나온다. | 목표 3 |
| REQ-024 | 기능 | Android Unit Test(로컬 JVM)는 호스트용 공유 라이브러리로 같은 테스트를 실행한다. | `testDebugUnitTest`에서 같은 TEST 목록이 실행된다. | 목표 3, Q16 |
| REQ-040 | 기능 | 사용자는 JNI 코드를 쓰지 않고 매크로 정의 하나와 Kotlin 클래스 하나로 연동한다. | 4장의 네 조각만으로 테스트가 실행된다. | Q17 |

### 7.4 GUI 테스트 어플리케이션 (CR-004)

| ID | 종류 | 진술 | 인수 조건 요지 | 근거 |
|:--|:-:|:--|:--|:--|
| REQ-025 | 기능 | 사용자는 디렉토리를 열어 깊이 1의 테스트 파일 목록을 본다. | 하위 디렉토리의 파일은 목록에 없다. | UC 10 |
| REQ-026 | 기능 | 테스트 파일을 열면 탭이 생기고, 활성 탭의 파일만 감시된다. | 비활성 탭의 파일이 바뀌어도 읽지 않고, 활성화하면 최신 내용이 보인다. | UC 10 |
| REQ-027 | 기능 | 탭은 테스트를 ID, 요약, 선행조건, 과정, 통과조건 열의 표로 보여준다. | Use-case 11의 예시 표와 같은 내용이 보인다. | UC 11 |
| REQ-028 | 기능 | 사용자는 ID 또는 요약에 대한 wildcard 검색과 Suite 다중 태그로 표를 추린다. | 태그 2개를 고르면 두 Suite 중 하나라도 속한 TEST가 남는다. | UC 11, N5 |
| REQ-029 | 기능 | 표는 상태를 색으로 표시한다: 미도달 회색, 진행 중 검정, 실패 빨강, 성공 파랑. | 파일이 갱신되면 색이 바뀐다. | UC 17 |

### 7.5 배포와 문서 (CR-005)

| ID | 종류 | 진술 | 인수 조건 요지 | 근거 |
|:--|:-:|:--|:--|:--|
| REQ-035 | 기능 | export 스크립트는 대소문자 구분 없는 접두사 하나를 받아 매크로·namespace·내부 이름의 `kt`를 그 접두사로 바꾼 single header를 내준다. | 접두사가 다른 헤더 두 개를 한 프로그램에 include해도 충돌이 없다. `acme`와 `ACME_`의 결과가 같다. | 비기능 4, Q20, N1, N2, M2 |
| REQ-041 | 환경 | export 스크립트는 POSIX sh용 `.sh`와 Windows PowerShell 5.1용 `.ps1`로 제공되고, 같은 입력에서 같은 결과를 낸다. | 두 스크립트의 출력이 바이트 단위로 같다. | M1 |
| REQ-036 | 기능 | export 스크립트는 HEAD가 버전 git tag 위가 아니거나 입력 헤더가 tag 이후 수정됐으면 실패한다. | tag 없는 커밋, 버전이 아닌 tag, 수정된 헤더에서 각각 0이 아닌 종료 코드와 이유를 낸다. | 비기능 4 |
| REQ-037 | 품질 | 헤더는 AI가 읽을 테스트 작성 요령을 담는다. | 헤더 머리에 비기능 2의 요령과 "TRUE/FALSE는 boolean 값에만"이 있다. | 비기능 2, Q4 |

### 7.6 개발 수칙

**공통 수칙 (RULE)** — `ks remote open https://github.com/bn3monkey/developer_rule`로 75개를 받아 두었다 (commit `b4cfd83`). 알려 주신 주소의 `developer-rule`은 없는 저장소였고, 실제 이름은 `developer_rule`이다.
편입은 사용자만 할 수 있다: `ks remote accept rule --actor user`. 편입하면 Step 1 체크포인트와 변경 요청이 생긴다.

이 프로젝트에 직접 영향을 주는 수칙:

| 수칙 | 내용 | 이 프로젝트에서 |
|:--|:--|:--|
| RULE-002 | C++17 | 일치한다. |
| RULE-011 | 재귀 금지 | 실행 순서를 정적 그래프로 정해 지킨다 (exp02). |
| RULE-023 | 빌드 옵션 (`-Werror -Wconversion -Wshadow -fno-exceptions -fno-rtti` 등) | exp02가 이 옵션에서 빌드된다. |
| RULE-033 | 함수 30줄, 파일 400줄 등 | 함수 길이는 지킨다. 파일 길이는 PRULE-008로 대체한다. |
| RULE-037 | 이름 규칙, 파일명 `<organization>_*.h`, namespace `<organization>::<project>::implementation` | 함수·변수·타입 이름 규칙은 따른다. 파일명과 namespace는 PRULE-005로 대체한다. |
| RULE-041 | 릴리스 전 주석 금지 | 요구사항 문서의 비기능 1과 같다. 전용 수칙이 따로 필요 없다. |
| RULE-067 | 외부 문자열은 UTF-8 | 이벤트 파일과 리포트에 적용한다. |
| RULE-069 | 라이브러리 디렉토리 구조, `single_header/`는 스크립트로만 생성 | PRULE-008로 대체한다. |
| RULE-070 | GUI 디렉토리 구조 (presentation/domain/datalayer/infra) | `app/viewer`에 적용한다. Tauri의 Rust·웹 구조로 옮기는 방법은 설계에서 정한다. |

**전용 수칙 (PRULE)** — 테스트 프레임워크라는 성격 때문에 공통 수칙과 어긋나는 부분이다.

| ID | 종류 | 수칙 | 대체하는 공통 수칙 | 이유 |
|:--|:-:|:--|:--|:--|
| PRULE-001 | 코딩 제약 | 테스트 작성 매크로(`KT_*`)를 허용한다. 매크로는 선언과 호출만 하고 로직은 함수에 둔다. | RULE-046 매크로 금지 | 호출 위치별 정적 메타데이터, 소스 위치, 조기 return은 C++17에서 매크로로만 된다. |
| PRULE-002 | 코딩 제약 | 비교·문자열화·환경 저장에 템플릿을 허용한다. | RULE-047 템플릿은 core/에만 | 임의 타입의 값을 비교하고 환경 타입을 추론해야 한다. |
| PRULE-003 | 코딩 제약 | 정적 메타데이터와 섹션 슬롯에 raw pointer를 허용한다. | RULE-013 raw pointer 금지 | 링커 섹션에는 포인터만 둘 수 있다. |
| PRULE-004 | 코딩 제약 | 예외를 켠 빌드에서만 TEST 본문의 예외를 잡아 실패로 바꾼다. 라이브러리 자신은 예외를 던지지 않는다. | RULE-053 예외 금지 | 사용자 코드가 던진 예외로 테스트 프로그램이 죽으면 결과를 잃는다. |
| PRULE-005 | 컨벤션 | 헤더 안의 이름은 `KT_`(매크로), `kt`(namespace), `kt_`(내부 식별자·섹션)로만 시작한다. | RULE-055의 매크로 항목, RULE-037의 파일명·namespace 항목 | 접두사를 기계적으로 치환할 수 있어야 한다 (5.2절, N2). |
| PRULE-008 | 아키텍처 | 라이브러리는 `include/`의 헤더 하나로 개발한다. 파일 길이 제한을 두지 않는다. | RULE-069, RULE-033의 파일 길이 항목 | 사용자 결정 N1. 헤더가 원본이고 생성물이 아니다. |
| PRULE-009 | 컨벤션 | 헤더와 `.sh`는 LF, `.ps1`은 ASCII만 쓴다. | 없음 (추가) | exp04. 두 스크립트가 같은 결과를 내고, PowerShell 5.1이 스크립트를 깨뜨리지 않게 한다. |
| PRULE-010 | 아키텍처 | 정적 메타데이터 섹션, 실행기 하나, 테스트 환경 저장소만 전역에 둔다. | RULE-061 | TEST는 파일 범위 선언이라 등록처가 전역이어야 한다. 실행기가 사용자 타입 환경을 소유하려면 RULE-004가 금지한 placement new가 필요하다. |
| PRULE-011 | 아키텍처 | C++ 전용 수칙은 C++ 코드에만 적용하고, 뷰어·Kotlin 러너·스크립트에는 언어 무관 수칙만 적용한다. | 없음 (적용 범위) | 공통 수칙은 C++ 라이브러리를 대상으로 쓰였다. |
| PRULE-012 | 아키텍처 | 이 프로젝트의 C interface는 JNI 브리지뿐이고, 이름과 타입은 JNI 규칙을 따른다. | RULE-055, 065, 075, 076 | JNI는 함수 이름과 마샬링을 JVM이 정한다. |
| PRULE-013 | 컨벤션 | 헤더가 내는 고정 문장은 영어 한 벌만 두고, 뷰어는 RULE-073대로 i18n을 둔다. | RULE-073 | 헤더의 고정 문장은 주로 AI와 로그가 읽어 짧은 영어가 토큰이 가장 적다. |
| PRULE-006 | 컨벤션 | 버전은 최상위 `README.md`에만 명세한다. | 없음 (추가) | 비기능 3. |
| PRULE-007 | 테스트 | 테스트 문장은 주체·객체·동사가 분명한 간결한 한 문장으로 쓴다. 길어지면 두 문장으로 나눈다. `CRITERIA_TRUE/FALSE`는 값 자체가 boolean일 때만 쓴다. | 없음 (추가) | 비기능 2, Q4. |

RULE-004(초기화 이후 힙 할당 금지)와 RULE-009(고정 크기 컨테이너)는 설계로 지킨다. 정적 등록 객체를 없애고 TEST 본문 함수 포인터를 메타데이터에 넣으며, 실행 시작 때 섹션 개수만큼 한 번에 확보한다. 실패 값 문자열화는 고정 크기 버퍼로 한다 (Step 4 설계에 반영).

`ks` 등록 시 대체 관계(`대체 개발 수칙`)는 위 표의 "대체하는 공통 수칙" 열대로 잇는다. 공통 수칙의 일부만 대체하는 전용 수칙은 본문에 남는 부분을 다시 적어, 코드 검사가 전용 수칙만 보고도 빠짐없이 되게 한다.

## 8. 외부 인터페이스 (UI) — Step 3

`ks`에 등록된 본문(시그니처·사전조건·사후조건·에러 코드·소유권)이 원본이다. 헤더 선언은 `include/kiotty_test.hpp`에 있다.

상위 없는 항목이 묶음이고, 묶음마다 E2E 테스트가 하나씩 필요하다.

| ID | 묶음 / 항목 | 종류 | 관련 요구사항 |
|:--|:--|:-:|:--|
| UI-100 | **테스트 작성 매크로** | 묶음 | |
| UI-101 | `KT_TEST(ID, summary[, EnvType])`, `KT_TEST_DECLARE(ID[, EnvType])`, `KT_POST_CONDITION(ID, summary)` | C 함수 | REQ-001, 002, 011, 015 |
| UI-102 | `KT_STEP(n…, desc)` | C 함수 | REQ-003~005 |
| UI-103 | `KT_CRITERIA_TRUE/FALSE(n…, desc, value)`, `KT_CRITERIA_EQUAL` 등 비교 6종 `(n…, desc, actual, expected)` | C 함수 | REQ-006, 007, 010, 038 |
| UI-104 | `KT_CRITERIA_IN_*_RANGE` 4종 `(n…, desc, value, low, high)`, `KT_CRITERIA_NEAR`, `KT_CRITERIA_STRICTLY_NEAR` `(n…, desc, actual, expected, delta)` | C 함수 | REQ-008~010 |
| UI-105 | `KT_SUCCESS([env])`, `KT_PRE_CONDITION(ID)` → `Env<T>` (`value()`), `KT_CHECK_PRECONDITION(n…, env)` | C 함수 | REQ-011~014 |
| UI-106 | `KT_SUITE(NAME, pattern…)` | C 함수 | REQ-016 |
| UI-200 | **실행기** | 묶음 | |
| UI-201 | `kt::run(argc, argv)`, 명령행 옵션(`--list`, `--suite`, `--filter`, `--output`), 종료 코드 | C 함수 | REQ-016, 017, 020, 039 |
| UI-202 | `kt::runTests`, `kt::listTests`, `RunOptions`, `RunSummary`, `ErrorCode` | C 함수 | REQ-016, 017, 039 |
| UI-203 | 결과 조회 타입 `Results`와 `kt::viewResults` | C 타입 | REQ-034 |
| UI-204 | AI 리포트 출력 형식 | C 함수 | REQ-020, 021 |
| UI-300 | **테스트 파일 포맷** | 묶음 | |
| UI-301 | 파일 머리와 레코드 머리 (길이, 종류) | C 타입 | REQ-018, 019 |
| UI-302 | 레코드 종류와 필드 | C 타입 | REQ-018 |
| UI-400 | **Android 연동** | 묶음 | |
| UI-401 | `KT_ENABLE_JNI`와 JNI 함수 3개: 목록, 1개 실행, 마무리 | C 함수 | REQ-022~024, 040 |
| UI-402 | Kotlin `KiottyTestRunner`, `@KiottyLibrary(name, suite)` | C 타입 | REQ-022, 023, 040 |
| UI-500 | **GUI 테스트 어플리케이션** | 묶음 | |
| UI-501 | 디렉토리 열기와 파일 목록 뷰 | GUI 뷰 | REQ-025 |
| UI-502 | 탭 뷰 | GUI 뷰 | REQ-026 |
| UI-503 | 테스트 표 뷰와 상태 색 | GUI 뷰 | REQ-027, 029 |
| UI-504 | wildcard 검색창과 Suite 태그 필터 | GUI 뷰 | REQ-028 |
| UI-600 | **배포 도구** | 묶음 | |
| UI-601 | `export_header.sh <접두사> <출력 경로> [입력 헤더]` | C 함수 | REQ-035, 036, 041 |
| UI-602 | `export_header.ps1 -Prefix <접두사> -Output <출력 경로> [-InputHeader <입력 헤더>]` | C 함수 | REQ-035, 036, 041 |

## 9. 설계 사항 (DSN) — Step 4

`ks`에 17개를 등록했다 (CP-0005). 본문(역할·구성·의존·이유)은 `ks item body DSN-xx`가 원본이고, 아래 표는 처음 계획이다. 바뀐 점: DSN-02에 컴파일러별 슬롯 방식, DSN-03에 같은 ID의 링크 오류(exp05)와 작성 요령, DSN-07은 `std::optional` 전역 저장소, 정적 등록 객체 없음, DSN-17(자체 검증과 빌드) 추가.

| ID | 종류 | 이름 | 내용 | 관련 | 의존 |
|:--|:-:|:--|:--|:--|:--|
| DSN-01 | 디렉토리 | 저장소 구조 | `include/`(single header 원본), `tests/`, `android/`, `app/viewer/`, `tools/`, `docs/`. 빌드는 CMake. | REQ-030 | |
| DSN-02 | 모듈 | 정적 메타데이터 | `constexpr Meta`(종류, 깊이, 번호 4개, ID, 설명, 소유 TEST, 참조 TEST, 파일, 줄)와 섹션 슬롯. ELF는 `used, retain`과 `__start_/__stop_`, PE는 `$a/$m/$z` 정렬, Mach-O는 `section$start`. | REQ-017, UI-101~106 | |
| DSN-03 | 모듈 | 매크로 계층 | `if (선언; false) {} else` 연쇄로 STEP 블록과 조기 return을 구현한다. 번호 깊이는 `constexpr` 오버로드로 1~4만 허용한다. 인자 개수로 깊이를 고른다. 식별자는 `__COUNTER__`로 고유하게 만든다. | REQ-003, 006, UI-102~104 | DSN-02 |
| DSN-04 | 모듈 | 비교와 문자열화 | 비교 종류별 함수 템플릿. 실패한 값만 문자열로 만든다. | REQ-007~010, 038 | DSN-03 |
| DSN-05 | 동작 흐름 | 실행기 | 섹션 수집 → 참조 그래프 → Suite·wildcard 선택과 선행 TEST 포함 → 순서 결정·순환 검사 → 정의 레코드 기록 → 차례로 실행 → 환경 정리 → 리포트. STEP 상태 전이와 TEST 종료 확정을 여기서 한다. | REQ-001, 004, 005, 012, 039, UI-201 | DSN-02 |
| DSN-06 | 모듈 | 이벤트 파일 기록기 | 레코드 = 머리 8바이트(전체 길이 u32, 종류 u16, 예약 u16) + 본문, 8바이트 정렬. 레코드 하나를 `write` 한 번으로 덧붙인다. 정의 레코드(TEST, STEP, CRITERIA, 선행 조건, Suite)가 문자열을 한 번만 싣고, 상태 레코드는 정의 번호만 가리켜 16바이트 안팎이다. 읽는 쪽은 마지막 offset을 기억하고, 남은 바이트가 머리나 길이보다 짧으면 기다린다. 파일 머리에 magic, 포맷 버전을 둔다. | REQ-018, 019, UI-300 | DSN-05 |
| DSN-07 | 메모리 정책 | 테스트 환경 저장소 | TEST별 타입 있는 저장소. 실행기가 수명을 쥐고 생성 역순으로 소멸시킨다. `std::any`와 RTTI를 쓰지 않는다. | REQ-011, UI-105 | DSN-05 |
| DSN-08 | 동작 흐름 | 선행·후행 조건 | `KT_PRE_CONDITION`은 저장소 조회만 한다. 후행 조건은 대상 TEST의 직접·간접 사용자 전부에 의존하는 노드로 그래프에 넣는다. | REQ-013~015 | DSN-05, 07 |
| DSN-09 | 모듈 | Suite | 이름과 패턴 목록을 정적 메타데이터로 둔다. wildcard(`*`, `?`) 매칭, 63개 상한 검사. | REQ-016, UI-106 | DSN-02 |
| DSN-10 | 모듈 | 결과 모델과 리포트 | Use-case 15의 트리 구조와 AI용 텍스트 출력. 성공은 한 줄 요약, 실패만 상세. | REQ-020, 021, 034, UI-202, 203 | DSN-05 |
| DSN-11 | 모듈 | 플랫폼 계층 | 섹션 순회, 파일 append, Android logcat 출력의 플랫폼별 구현 (RULE-066 방식). | REQ-031 | DSN-02, 06 |
| DSN-12 | 모듈 | JNI 브리지 | `KT_ENABLE_JNI`로 켜는 JNI 함수: 실행 순서 목록, TEST 1개 실행과 실패 상세, 마무리. | REQ-022~024, 040, UI-401 | DSN-05, 10 |
| DSN-13 | 모듈 | JUnit 러너 (Kotlin) | `Runner`를 상속해 JNI 목록으로 `Description`을 만들고, 실패를 C++ `파일:줄`이 든 스택 트레이스의 `AssertionError`로 알린다. | REQ-022, 023, UI-402 | DSN-12 |
| DSN-14 | 모듈 | 뷰어 백엔드 (Rust) | 디렉토리 나열, 이벤트 파일 증분 읽기, 활성 탭 파일만 감시, 프런트엔드로 변경 통지. | REQ-025, 026, UI-501, 502 | DSN-06 |
| DSN-15 | 모듈 | 뷰어 프런트엔드 | 탭, 표, 상태 색, wildcard 검색, Suite 태그 필터. | REQ-027~029, UI-503, 504 | DSN-14 |
| DSN-16 | 모듈 | export 스크립트 | 접두사 정규화(끝 `_` 제거, 영숫자 검사, 대·소문자 두 꼴) → git tag·버전·헤더 수정 검사 → 영숫자가 아닌 문자 뒤의 `KT_`, `kt_`, `kt`를 치환 → CR 제거 → 남은 `kt` 꼴 검사 → 출력. `.sh`는 POSIX `sed -E`·`tr`, `.ps1`은 `-creplace`와 BOM 없는 UTF-8 쓰기. exp04의 두 스크립트가 원형이다. | REQ-035, 036, 041, UI-601, 602 | DSN-01 |

## 10. 유닛 테스트 계획 (UT) — Step 5

`ks`에 UT-01~35를 등록했다 (CP-0006). 번호를 새로 매겼으므로 아래 표의 번호와 다르다. 원본은 `ks item list --kind unit_test_plan`이다. 뷰어용(옛 UT-23~25)은 빠졌고, 값 문자열화·UTF-8 자르기·`parseArguments` 경계 입력(RULE-024)·실행 전 오류·섹션 순회 분리·한글 경로·Kotlin 러너가 더해졌다.

라이브러리 자신의 테스트는 kiotty-test로 쓰지 않고 별도의 최소 검증 프로그램으로 쓴다 (검증 대상과 검증 도구를 분리).

| ID | 검증 설계 | 검증할 동작 |
|:--|:--|:--|
| UT-01 | DSN-02 | 실행되지 않는 분기의 STEP·CRITERIA가 정적 목록에 나온다. |
| UT-02 | DSN-02 | 번역 단위 2개의 TEST가 모두 목록에 나온다. |
| UT-03 | DSN-03 | 깊이 1~4 STEP 번호가 그대로 기록된다. |
| UT-04 | DSN-03 | `if/else` 안의 STEP이 올바른 분기에만 실행된다. |
| UT-05 | DSN-04 | 비교 6종이 경계값에서 맞게 판정한다. |
| UT-06 | DSN-04 | 범위 4종이 양 끝 경계값에서 맞게 판정한다. |
| UT-07 | DSN-04 | NEAR와 STRICTLY_NEAR가 차이 = delta에서 다르게 판정한다. |
| UT-08 | DSN-04 | 실패 시 actual·expected 문자열이 값과 같다. |
| UT-27 | DSN-04 | TRUE와 FALSE가 맞게 판정한다. |
| UT-09 | DSN-05 | STEP이 TO_DO → DOING → SUCCESS/FAIL로 전이한다. |
| UT-10 | DSN-05 | 구문 없이 끝난 TEST가 SUCCESS다. |
| UT-11 | DSN-05 | 환경을 선언한 TEST가 환경 없이 끝나면 FAIL이다. |
| UT-12 | DSN-06 | 기록한 파일을 다시 읽으면 같은 결과 모델이 나온다. |
| UT-13 | DSN-06 | 임의 위치에서 잘린 파일이 마지막 완전한 레코드까지 읽힌다. |
| UT-14 | DSN-06 | offset 뒤만 읽어도 전체를 다시 읽은 것과 같은 모델이 나온다. |
| UT-15 | DSN-07 | 환경 객체가 전체 종료 시점에 생성 역순으로 한 번 소멸한다. |
| UT-16 | DSN-08 | 뒤에 정의된 선행 TEST가 한 번만, 먼저 실행된다. |
| UT-17 | DSN-08 | 선행 TEST 실패가 CHECK_PRECONDITION에서 현재 TEST 실패가 된다. |
| UT-18 | DSN-08 | POST_CONDITION이 간접 참조 TEST까지 끝난 뒤 실행된다. |
| UT-28 | DSN-08 | 대상 TEST가 실패하면 POST_CONDITION이 실행되지 않고 실패로 기록된다. |
| UT-19 | DSN-05 | 순환 참조가 실행 전 오류다. |
| UT-20 | DSN-09 | Suite를 고르면 패턴에 맞는 TEST와 선행 TEST만 실행된다. |
| UT-21 | DSN-10 | 실패 리포트에 6개 항목이 모두 있다. |
| UT-22 | DSN-12 | JNI 목록과 실행 결과가 C++ 실행기와 같다. |
| UT-23 | DSN-14 | Rust 파서가 C++ 기록기의 파일을 같은 모델로 읽는다. |
| UT-24 | DSN-14 | 비활성 탭의 파일은 감시하지 않는다. |
| UT-25 | DSN-15 | 태그 필터(하나라도 속함)와 wildcard 검색이 표를 맞게 추린다. |
| UT-26 | DSN-16 | tag 없음·버전 아닌 tag·헤더 수정·잘못된 접두사에서 실패하고, tag 위에서는 치환된 헤더와 원본 헤더가 한 프로그램에서 함께 컴파일·링크된다. |
| UT-29 | DSN-16 | 같은 접두사를 대소문자만 바꿔 넣으면 같은 출력이 나오고, `.sh`와 `.ps1`의 출력이 바이트 단위로 같다. |

DSN-01, DSN-11, DSN-13은 단독 유닛 테스트 대신 시스템·E2E 테스트로 검증한다.

## 11. 개발 계획 (MS) — Step 6

`ks` 확정 조건: 모든 설계 사항과 유닛 테스트가 어떤 마일스톤에 들어가야 한다.

CP-0007에 아래 7개를 등록했다. 뷰어는 CR-004를 다시 시작할 때 마일스톤을 새로 만든다 (MS-08 이후).

| ID | 목표 | 포함 설계 | 포함 유닛 테스트 | 관련 CR | 끝났다는 기준 |
|:--|:--|:--|:--|:--|:--|
| MS-01 | 뼈대와 빌드 | DSN-01, 11, 17 | - | CR-005 | MinGW, MSVC, NDK arm64에서 빈 자체 검증 프로그램이 RULE-023 옵션으로 빌드·실행된다. build 스킬이 있다. macOS는 빌드 경로만 둔다. |
| MS-02 | 정적 메타데이터와 매크로 | DSN-02, 03 | UT-01~05, 30 | CR-001, 002 | 세 툴체인 최적화 빌드에서 통과. 빌드 실패 경우 확인. |
| MS-03 | 판정, 실행기, AI 리포트 | DSN-04, 05, 10 | UT-06~15, 29 | CR-001, 002 | 예제 프로그램이 성공 한 줄 또는 실패 블록을 출력한다. |
| MS-04 | 선행·후행 조건과 Suite | DSN-07, 08, 09 | UT-21~28 | CR-001 | 3.2절 예제가 기대한 순서와 결과로 실행된다. |
| MS-05 | 테스트 파일 | DSN-06 | UT-16~20, 31 | CR-002 | 실행 중 파일을 나눠 읽어 진행 상태를 복원한다. |
| MS-06 | Android 연동 | DSN-12, 13 | UT-32, 33 | CR-003 | R6 실험 후, 4장의 네 조각만으로 Android Studio에 TEST별 결과와 C++ 실패 위치가 보인다. |
| MS-07 | 배포 | DSN-16 | UT-34, 35 | CR-005 | 버전 tag에서 만든 헤더가 원본과 함께 링크된다. README 버전, 작성 요령, 주석(RULE-041 해제). |

순서의 이유: MS-02가 전체의 기술 위험이므로 MS-01 바로 뒤에 닫는다. 파일 포맷(MS-05)은 뷰어의 입력이므로 뷰어보다 앞선다. MS-06과 MS-07은 서로 독립이다.

흐름·배치 설계 DSN-18~26은 만든 마일스톤에 뒤늦게 넣었다 (CP-0023): DSN-18·19 → MS-02, 20 → MS-04, 21 → MS-03, 22 → MS-05, 23 → MS-01, 24 → MS-07, 25·26 → MS-06.

### 11.1 뷰어 (CR-004, CP-0023)

| ID | 목표 | 포함 설계 | 포함 유닛 테스트 | 끝났다는 기준 |
|:--|:--|:--|:--|:--|
| MS-08 | 뷰어 뼈대와 빌드 | DSN-01, 50, 65, 66, 67 | UT-66 | build 스킬로 Windows exe·설치 파일과 APK가 나오고 SM-X710에서 빈 화면이 뜬다. |
| MS-09 | 테스트 파일 해석기와 실행 모델 | DSN-51, 52 | UT-40~47 | 표본 4개를 끝까지 읽어 AI 리포트와 같은 상태가 된다. |
| MS-10 | 파일 원천, SAF, 설정, 감시 | DSN-53, 54, 55, 56 | UT-48~52 | Windows·Android 같은 trait로 목록·이어 읽기·지우기. R16 결과 기록. |
| MS-11 | 앱 상태, 흐름, IPC | DSN-57, 58, 61~64 | UT-53~56, 63~65 | 흐름 V1~V4가 mock으로 통과하고 IPC 계약 파일이 있다. |
| MS-12 | 화면과 i18n | DSN-59, 60 | UT-56~62 | 두 플랫폼에서 시안의 동작이 실제 파일로 된다. |

순서의 이유: 빌드 경로(MS-08)를 먼저 세워 Android 빌드 문제를 일찍 본다. 해석기(MS-09)는 다른 모든 것의 입력이다. MS-10은 MS-09와 독립이지만 MS-11이 둘 다 쓴다. 화면(MS-12)은 IPC 계약(MS-11) 뒤에 붙인다.

## 12. 검증 계획 개요 — Step 8~12

| 단계 | 내용 |
|:--|:--|
| Step 8~9 시스템 테스트 | 기능 요구사항마다 ST 하나 (1:1). 7장의 "인수 조건 요지"가 시나리오의 뼈대다. REQ-031은 플랫폼 4종에서 반복한다. |
| Step 10 코드 검사 | 대체되지 않은 공통 수칙과 전용 수칙마다 CIR 하나. 공통 수칙이 75개이므로 양이 많다. |
| Step 11~12 E2E | 묶음마다 하나: E2E-1 테스트 작성부터 실행까지(UI-100, 200), E2E-2 실행 중 파일 생성과 복원(UI-300), E2E-3 Android Studio에서 실행(UI-400), E2E-4 뷰어로 실시간 관찰(UI-500), E2E-5 tag에서 헤더 추출 후 다른 프로젝트에서 사용(UI-600). |

## 13. 위험과 추가 실험

| # | 위험 | 대응 | 시점 |
|:-:|:--|:--|:--|
| R1 | (해소) 도달 불가 분기의 메타데이터 누락. | exp06: 컴파일러별 슬롯 방식으로 세 컴파일러 모두 12/12 (3.1절 4번). | - |
| R2 | macOS는 지원하지만 이 PC에 검증 환경이 없다. Linux 데스크톱 GCC 실행도 아직 확인하지 못했다. | GitHub Actions에서 Linux(GCC, clang)와 macOS(clang)를 빌드·실행한다 (CR-008). | CP-0014 |
| R3 | 공유 라이브러리 여러 개에 테스트가 나뉘면 섹션이 모듈마다 따로 생긴다. | 모듈마다 등록 함수가 자기 섹션을 실행기에 넘기게 한다. | MS-02 |
| R4 | 실행되지 않는 분기의 `KT_CHECK_PRECONDITION`도 선행 TEST를 실행시킨다. | 문서에 적는다. 문제가 되면 실행 시점 참조로 바꾼다. | MS-04 |
| R5 | Android에서 테스트 파일을 쓸 경로와 PC로 가져오는 방법. | 앱 전용 디렉토리에 쓰고 `adb pull`로 가져온다. 뷰어의 원격 감시는 범위 밖이다. | MS-06 |
| R6 | (해소) Android Unit Test용 호스트 JNI 빌드. | 같은 CMakeLists를 호스트 컴파일러와 JDK `include`로 빌드하고 `java.library.path`로 넘긴다 (`android/check`, build 스킬 `android-gradle`). | MS-06 |
| R7 | 한 프로세스에 테스트 라이브러리 두 개를 올리면 JNI 함수 이름이 겹친다. | 러너가 라이브러리별로 `RegisterNatives`를 쓰게 하거나, 프로세스당 하나로 제한한다. | MS-06 |
| R8 | Tauri의 파일 감시가 append 중인 파일에서 이벤트를 놓친다. Android 공유 저장소는 알림이 없다. | 활성 파일은 250 ms, 디렉토리는 2 s 주기 확인을 늘 하고, Windows는 알림으로 앞당긴다 (DSN-56). | CR-004 |
| R15 | (해소) clang이 상수로 죽은 분기의 정의를 0으로 남긴다. `if constexpr`로 버려진 문장 안의 정의는 남지 않는다. | 레이블 + goto (3.6절). `if constexpr` 제약은 작성 요령에 적는다 (MS-07). | MS-02 |
| R14 | (해소) 링커 GC·LTCG가 참조 없는 슬롯을 지운다. | 보존 초기화 (3.5절). | MS-01 |
| R13 | (해소) Step 8은 기능 요구사항마다 시스템 테스트를 요구한다. 뷰어의 REQ-025~029가 걸렸다. | 사본 DB로 확인한 뒤 CR-007로 뷰어 요구사항을 지웠다. REQ-031은 환경 요구사항이라 ST가 필요 없고, Linux·macOS는 CI로 확인한다. | CP-0010 |
| R9 | 이 PC의 PATH에 CMake와 Ninja가 없다 (Android SDK 안에는 있다). | build 스킬에서 도구 경로를 정한다. | MS-01 |
| R10 | (해소) 공통 수칙 75개와의 추가 충돌. | 본문을 전부 읽고 PRULE-010~013을 더했다. | - |
| R11 | 접두사의 기계적 치환이 `kt`가 든 무관한 단어나 문자열까지 바꿀 수 있다. | 이름을 세 꼴로만 짓고(PRULE-005), 영숫자가 아닌 문자 뒤에서만 치환하고, UT-34, 35로 확인한다. | MS-07 |
| R12 | (해소) MSVC의 섹션 이름 8자 잘림. | exp04에서 앞 8자가 같은 접두사 두 개가 섹션을 합치지 않음을 확인했다 (3.4절). | - |
| R16 | Android 테스트 프로그램이 API 30 이상에서 공유 저장소(`Documents/`)에 테스트 파일을 쓸 수 있는지 확인하지 않았다. 뷰어는 다른 앱의 전용 디렉토리를 열 수 없다 (UI-712). | 구현 때 샘플 앱으로 `Documents/<앱>/`에 쓰고 뷰어 APK로 읽어 본다. 안 되면 MediaStore로 쓰는 방법을 Kotlin 러너에 더한다. | CR-004 |

## 14. 다음 행동

1. CP-0008 (Step 7 구현)
   - MS-01 끝: 디렉토리, CMake, build 스킬, 플랫폼 계층. 3.5절의 슬롯 보존.
   - MS-02 끝: 정의·매크로(DSN-02, 03). UT-01~05, 30이 네 툴체인에서 통과 (UTR-001~006). 3.6절의 clang 문제를 고쳤다.
   - MS-02의 UT가 실행과 링크를 요구해서, 실행기 핵심(수집·링크·Suite·선택·순서·환경·판정·STEP 상태, DSN-04·05·07·08·09의 실행 부분)을 함께 구현했다. 해당 UT(UT-06~13, 21~28)는 MS-03·MS-04에서 작성하고, 그때 설계를 구현 완료로 바꾼다.
   - MS-03 끝: `kt::run`, `parseArguments`, 실행 전 검사, AI 리포트, `--list`(DSN-05·10)와 판정·문자열화(DSN-04). UT-06~11, 13~15, 29가 네 툴체인에서 통과 (UTR-007~016). UT-12는 STEP 상태 부분이 통과했고, 테스트 파일 레코드 순서는 MS-05에서 확인한 뒤 UTR을 등록한다.
   - MS-04 끝: 환경 저장소, 선행·후행 조건 순서, Suite(DSN-07·08·09). UT-21~28이 네 툴체인에서 통과 (UTR-017~024).
   - MS-05 끝: 테스트 파일 기록기(DSN-06)와 검증용 읽기 함수(`tests/event_reader.hpp`). UT-12, 16~20, 31이 네 툴체인에서 통과 (UTR-025~031).
   - MS-06 끝: JNI 브리지(DSN-12)와 `android/`(`:kiotty`, `:check`, Gradle wrapper). UT-32·33이 실기(SM-X710 arm64)와 로컬 JVM(호스트 DLL)에서 통과 (UTR-032, 033). R6 해소: 같은 CMakeLists를 MinGW와 JDK `include`로 빌드한 DLL을 `java.library.path`로 넘긴다. 실기에서 러너 위치 어긋남 결함을 찾아 고쳤다 (DSN-13).
   - MS-07 끝: `tools/export_header.sh`·`.ps1`(DSN-16)과 자체 검증 `tests/export_check.ps1`. UT-34·35 통과, UT-30을 실제 스크립트 출력으로 다시 확인 (UTR-034~036). README에 버전 0.1.0과 사용법·제약, 헤더 머리에 작성 요령(REQ-037)과 "왜" 주석(RULE-041 해제)을 넣었다. 작성 요령 예제는 `tests/guide_example_check.cpp`가 컴파일·실행하며, 이 예제로 익명 namespace 환경 타입의 clang 경고를 찾아 고쳤다 (DSN-03).
   - 모든 설계(15)와 유닛 테스트(35)가 구현 완료, UTR 36개 모두 PASS.
2. CP-0008 확정.
3. CP-0009~0013 (CR-007, CR-008): 뷰어 범위 제외(REQ-025~029, UI-500~504 삭제), 설계를 네 가지 뷰로 정리(DSN-18~26 추가, 의존 방향 정리), 기존 UT를 프로세스 뷰에 연결.
4. CP-0014 (Step 7): 자체 검증을 `tests/unit/`으로 옮기고 GitHub Actions(Linux GCC·clang, macOS clang)를 더했다. macOS에서 두 문제를 찾아 고쳤다: Apple clang의 `_FORTIFY_SOURCE` 재정의, Mach-O ASan이 슬롯 섹션에 넣는 redzone(헤더에서 `no_sanitize("address")`). 설계 24개와 UT 35개 구현 완료 (UTR-037).
5. CP-0015 (Step 8): 기능 요구사항 30개마다 ST 하나 (ST-01~30). 배치 뷰(DSN-23~26) 형태로 빌드한 샘플을 밖에서 판정한다.
6. CP-0016 (Step 9): `tests/system/`(샘플 5개, `run_case.cmake`, `event_dump`, 케이스 35개)과 `android/sample` + `tests/system/android/judge.ps1`. CTest 69(유닛 34 + 시스템 35)가 MinGW·MSVC·Linux GCC·Linux clang·macOS clang에서 통과, Android는 기기(SM-X710)와 로컬 JVM에서 통과. ST 30개 모두 PASS (STR-001~031). CR-009로 REQ-010 인수 조건의 값 표기(`%.17g`)를 실제 기록에 맞췄다.
7. 릴리스: tag `v0.1.0` (커밋 f351e1c). CP-0017에서 반영이 끝난 CR-001~003, 005~009를 완료로 닫았다. CR-004(뷰어)는 거부이고, 다시 시작할 때 `docs/viewer_backlog.md`에서 새 CR로 받는다.
8. 하지 않는 것: Step 10 코드 검사, Step 11~12 E2E (사용자 결정).
