# kiotty-test

C++17 single header 테스트 라이브러리: `include/kiotty_test.hpp`.

## Version

0.2.0

버전은 이 파일에만 적는다. 릴리스는 같은 이름의 git tag(`v0.2.0`)로 표시하고, export 스크립트는 그 tag 위에서만 헤더를 내준다.

## 특징

- 헤더 하나, 표준 라이브러리 외 의존성 없음. 예외와 RTTI를 끈 빌드(`-fno-exceptions -fno-rtti`, `/EHs-c- /GR-`)에서 동작한다.
- 테스트를 실행하지 않고도 모든 TEST·STEP·CRITERIA·선행 조건·Suite 정의를 링커 섹션에서 모은다 (`--list`).
- 실패 리포트는 AI가 읽기 쉬운 짧은 텍스트다. 첫 줄이 `RESULT total= passed= failed=`이고, 실패한 TEST만 블록 하나씩 나온다.
- 공유 시나리오(`KT_SCENARIO`/`KT_RUN_SCENARIO`)와 입력 표 시험(`KT_TEST_CASES`, 1~4축 조합, `KT_TEST_CASES_IF`)으로 본문 매크로 없이 같은 과정을 여러 입력에 돌린다. 케이스마다 TEST 하나(`ID[값1,값2]`)로 나오고, 뷰어는 묶음 행·상세 화면·격자로 보인다.
- `--output`으로 실행 과정을 이벤트 파일(길이 머리가 붙은 레코드)에 덧붙인다. 잘린 파일도 마지막 완전한 레코드까지 읽힌다.
- Android: JNI 브리지와 Kotlin JUnit 러너(`android/kiotty`)로 TEST마다 JUnit 결과를 낸다. 로컬 JVM Unit Test도 같은 러너로 돌린다.

## 테스트 작성

작성 요령은 헤더 머리의 주석에 있다. AI에게 테스트를 쓰게 할 때는 그 주석을 먼저 읽게 한다.

```cpp
#include "kiotty_test.hpp"

KT_TEST(UNIT_PARSER_01, "파서는 빈 파일을 항목 0개로 읽는다.")
{
    Parser parser{};
    KT_STEP(1, "파서가 빈 파일을 읽는다.") {
        parser.read("");
    }
    KT_STEP(2, "항목 수를 확인한다.") {
        KT_CRITERIA_EQUAL(1, "항목 수는 0이다.", parser.count(), 0u);
    }
}

int main(int argument_count, char** arguments) {
    return kt::run(argument_count, arguments);
}
```

```
<테스트 프로그램> [--list] [--suite NAME] [--filter PATTERN] [--output PATH]
```

종료 코드는 0(모두 통과), 1(실패 있음), 2(실행 안 함: 잘못된 옵션, 없는 Suite, Suite 64개 이상, 선행 조건 순환, 출력 파일 열기 실패)이다.

## Android

1. 테스트 공유 라이브러리의 `.cpp` 하나에서 `#define KT_ENABLE_JNI` 뒤에 헤더를 include한다.
2. 이 저장소의 `android/kiotty` 모듈을 프로젝트에 포함하고 의존성으로 건다.
3. 테스트 클래스를 만든다.

```kotlin
@RunWith(KiottyTestRunner::class)
@KiottyLibrary("mylib_tests", suite = "")
class MylibNativeTests
```

로컬 JVM Unit Test는 같은 테스트 소스를 호스트용 공유 라이브러리로 빌드하고 `java.library.path`로 넘긴다. `android/check/build.gradle.kts`가 예시다.

## 접두사 바꾸기

두 라이브러리가 각자 kiotty-test를 쓰면서 한 프로그램에 링크되려면 매크로와 namespace 이름이 달라야 한다. export 스크립트가 `KT_`·`kt_`·`kt`를 원하는 접두사로 바꾼 헤더를 만든다.

```sh
tools/export_header.sh acme acme_test.hpp
```

```powershell
tools/export_header.ps1 -Prefix acme -Output acme_test.hpp
```

접두사는 대소문자와 끝의 `_`를 가리지 않는다(`acme`, `ACME_`, `Acme`은 같다). HEAD가 버전 tag 위가 아니거나 헤더가 tag 이후 바뀌었으면 실패한다.

## 지원 플랫폼과 확인 상태

| 플랫폼 | 상태 |
|:--|:--|
| Windows (MSVC, MinGW) | 자체 검증 통과 |
| Android (NDK clang, arm64·armv7) | 자체 검증 통과 (실기), JUnit 러너는 arm64 실기와 로컬 JVM에서 통과 |
| Linux (GCC, clang) | 자체 검증 통과 (GitHub Actions ubuntu-latest, v0.1.3까지) |
| macOS (clang) | 자체 검증 통과 (GitHub Actions macos-latest, v0.1.3까지) |

## 알려진 제약

- 테스트는 한 스레드에서 실행된다.
- `if constexpr`로 버려진 문장 안의 STEP·CRITERIA·선행 조건 정의는 수집되지 않는다.
- 공유 라이브러리마다 자기 정의만 수집한다.
- 한 프로세스에 `KT_ENABLE_JNI` 라이브러리를 둘 이상 올리면 JNI 함수 이름이 겹친다.
- JNI로 넘기는 문자열은 Modified UTF-8이다. 한글(BMP)은 그대로지만 BMP 밖 문자(이모지 등)는 깨질 수 있다.

## 자체 검증

라이브러리는 kiotty-test 자신이 아닌 `tests/unit/check.hpp`로 검증한다. 이 PC의 빌드 절차는 `.claude/skills/build/SKILL.md`에 있다.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .claude\skills\build\build.ps1 -Toolchain all
```
