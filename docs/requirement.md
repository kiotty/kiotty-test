# Kiotty-Test

## 목표

1. C++ Single header test library
2. Windows, Linux, MacOS, Android에서 실행가능
3. Android의 Unit Test와 Instrumental Test에서 쉽게 통합 가능하여, JNI 통로를 통해 Android Unit Test framework 또는 Instrumental Test framework가 이 라이브러리에 리턴한 Assert 지점을 그대로 Android Studio framework 상에서 확인할 수 있도록 하기

## Use-case

1. Test ID와 Test 요약을 명시하여, 테스트를 구성할 수 있다.
2. Step은 Test 과정을 설명한다. 앞에 있는 숫자로 현재 몇 번째 단계인지 표시할 수 있으며 하부 단계를 표시하기 여러 개의 숫자 파라미터로 표시할 수 있다. 깊이는 4단계까지 지원한다.

    ```cpp
    STEP(1, "어쩌구저쩌구") // 1. 어쩌구저쩌구
    STEP(1,1, "어쩌구저쩌구") // 1.1 어쩌구저쩌구
    STEP(2,1,2 "어쩌구저쩌구") // 2.1.2 어쩌구저쩌구
    STEP(2,1,2,3 "어쩌구저쩌구") // 2.1.2.3 어쩌구저쩌구
    ```

3. CRITERIA는 다른 테스트 프레임워크의 ASSERT 대용이다. 몇 번째 단계에 해당하는 지 표시할 수 있으며 하부 단계를 표시하기 위해 여러 개의 숫자 파라미터로 표시할 수 있다. 깊이는 4단계까지 지원한다.

    ```cpp

    CRITERIA_EQUAL(1, "XXX는 YYY여야 한다.", actual, expected)
    CRITERIA_NOT_EQUAL(...)
    CRITERIA_LARGER_THEN(2,2, "XXX는 YYY여야 한다.", result, target)
    CRITERIA_SMALLER_THEN(3, 2,2, "XXX는 YYY여야 한다.", 조건문)
    CRITERIA_NO_LESS_THEN(4, 1, 2,2, "XXX는 YYY여야 한다.", 조건문)
    CRITERIA_NO_MORE_THEN(4, 1, 2,2, "XXX는 YYY여야 한다.", 조건문)

    // 범위 측정
    CRITERIA_IN_HALF_OPEN_RANGE(5, 1, 2, "XXX는 aaa 이상 bbb 미만", xxx, aaa, bbb);
    CRITERIA_IN_OPEN_RANGE(5, 1, 2, "XXX는 aaa 초과 bbb 미만", xxx, aaa, bbb);
    CRITERIA_IN_HALF_CLOSED_RANGE(5, 1, 2, "XXX는 aaa 초과 bbb 이하", xxx, aaa, bbb);
    EXPECT_IN_CLOSED_RANGE(5, 1, 2, "XXX는 aaa 이상 bbb 이하", xxx, aaa, bbb);

    CRITERIA_STRICTLY_NEAR(5, 1, 2, "XXX는 expected에서 delta 미만 정도 떨어져있다.", xxx, delta);
    CRITERIA_NEAR(5, 1, 2, "XXX는 expected에서 delta 정도 떨어져있다.", xxx, expected, delta);

    ```

4. TEST는 성공했을 시, 사용자가 지정한 '테스트 환경' 객체를 SUCCESS 구문을 통해 return할 수 있다. return하는 순간, 테스트 환경은 수행한 테스트가 모두 끝날 때까지 살아있다. 만약, 리턴할 테스트 환경이 없으면 SUCCESS() 구문만 쓰거나 별다른 구문 없이 통과할 수 있다.

    ```cpp
    TEST("과정 ID", "Context가 성공적으로 초기화되었다.")
    {
        STEP(1, "Context를 초기화한다.") {
            auto context_result = createTextContext(GOOD_PARAMETER);
    
            // 조건문에서 통과 실패하면 Return한다.
            // ASSERT_EQ 대용
            CRIETERIA_EQ(1, "Context는 nullptr이 아니어야 한다.", context_result.value, nullptr);
            
            if (a > b) {
                STEP(1,1, "a>b이면, XXX한다.") {
                    
                    CRIETERIA_LARGER_THEN(2 "a>b였을 때, XXX하면 aaa여야 한다.", a, b);
                
                }
            }
            else {
                STEP(1,2, "a>b가 아니면, YYY한다.") {
                    
                    CRIETERIA_LARGER_THEN(3, "a>b였을 때, YYY하면 bbb여야 한다.", 조건문);
                }
            }
        }
    
        STEP(2, "2번쨰 해야할 행동") {
        
        }
        
        SUCCESS(context_result);
    };
    
    TEST("과정 ID", "Context가 잘못된 Configuration을 넣어 실패하여, 에러 메세지를 낸다.")
    {
        STEP(1, "첫번쨰로 해야할 행동") {
            auto context_result = createTextContext( WRONG_PARAMETER );        
            CRIETERIA(1, "context 값이 nullptr이다.", context_result.value == nullptr);
            CRIETERIA(2, "context 안의 result 값이 성공이 아니다.", context_result.code != SUCCESS);
        }

        // 쓰든 말든 자유
        SUCCESS();
    }
    
    ```

5. TEST는 다른 TEST의 선행 조건으로 쓸 수 있다. 선행 조건으로 쓰이는 TEST는 반드시 다른 테스트보다 먼저 호출되어야 한다. 
6. CHECK_PRECONDITION을 통해, 선행조건이 성공적으로 완료되었는지 체크한다. 선행조건이 완료되지 않았으면 CHECK_PRECONDITION이 해당 테스트도 실패로 리턴해준다. 선행조건이 어떻게 완료되었는지도 단계로 표시할 수 있다. 깊이는 4개까지 지원한다.

    ```cpp
    
    TEST("과정 ID", "")
    {
        auto environment1 = PRE_CONDITION("과정 ID");
        CHECK_PRECONDITION(1, environment1); // 1. "${과정 ID의 TEST 요약}"
        auto environment2 = PRE_CONDITION("과정 ID2");
        CHECK_PRECONDITION(2, environment2); // 2. "${과정 ID2의 TEST 요약}"
    
        CRITERIA(3, "..."); 
    }
    ```

    > 1. 함수를 호출하면 함수를 호출했을 떄 그 함수의 Scope 내에 있는 thread_local 변수 또는 전역 변수 값이 초기화되고 다음 호출할 떄는 이미 초기화된 값을 쓴다. 이 기법을 활용해볼 수도 있을 것 같다.
    > 2. 아니면 테스트 함수에 wrapper를 둬서 이미 수행했으면 이미 초기화된 객체를 return하고, 아니면 TEST를 수행하는 기법을 활용해볼 수도 있을 것 같다.

7. Post Condition은 특정 Test ID를 참조하는 모든 테스트가 종료된 다음에 호출될 수 있다.

    ```cpp
    POST_CONDITION("과정 ID", "Context를 성공적으로 해제하였다.")
    {
        auto environment = PRE_CONDITION("과정 ID");
        CHECK_PRECONDITION(1, environment1); // 1. "${과정 ID의 TEST 요약}"
        
        STEP(1, "첫번쨰로 해야할 행동") {
            releaseContext(environment.value());
        }
    }    
    ```

8. Test를 묶을 수 있다.

    ```cpp
    enum class TestSuite : uint64_t {
        TEST_SUITE_NONE = 0x00,
        TEST_SUITE_1 = 0x01,
        ...
        TEST_SUITE_63 = 0x8000000000000000
    };

    TEST_SUITE_NAME_1("aaa");
    TEST_SUITE_NAME_2("bbb");
    TEST_SUITE_NAME_63("zzz");    

    // aaa suites에 test를 묶는다.
    TEST_SUITE("aaa").ASSEMBLE({"과정 ID", "과정 ID2", ...});
    // aa suites에 test를 묵되 wildcard를 통한 검색을 해서 테스트를 모으는 것도 허용한다.
    TEST_SUITE("aaa").ASSEMBLE({"test-ab1-*", "과정 ID2", ...});
    ```

9.  사용자는 GUI 테스트 어플리케이션으로 파일을 통해 테스트 진행 상황을 파악할 수 있다. 테스트 어플리케이션은 TEST, STEP, CRITERIA, PRE_CONDITION, CHECK_PRECONDITION, POST_CONDITION 등의 명령어를 수행하여 지속적으로 테스트 파일을 갱신한다. GUI 테스트 어플리케이션은 파일이 변할 때마다 그 파일을 감시할 수 있다.

10. GUI 테스트 어플리케이션은 특정 디렉토리를 열어서 그 디렉토리 내에 있는 깊이 1의 테스트 파일을 전부 볼 수 있다. 그 테스트 파일을 열면 탭이 생기는 데 그 탭이 활성화되었을 경우에만 테스트 파일을 감시한다.

11. 테스트 파일을 감시하는 탭에서는 다음의 기능을 제공한다.

    - 테스트를 표 형식을 보여준다.
      - ID, 요약, 선행조건(Pre-Condition), 과정(Step), 통과조건(Criteria) 순으로 보여준다.
      - Wildcard 검색으로 필요한 ID 또는 요약으로 추릴 수 있다.
      - 다중 태그 방식으로 복수의 Test Suite에 속하는 테스트들만 볼 수 있다.

    ```예시
    |ID|요약|선행조건|과정|통과조건|
    |:-:|:--|:--|:--|:--|
    |UNIT-FILE-03|특수 디렉토리에 있는 파일을 양식에 맞게 모두 읽는다.|1. 라이브러리 컨텍스트가 성공적으로 초기화되었다. (UNIT-CTX-01)<br/>2. 특수 디렉토리에 있는 파일을 연다. (UNIT-FILE-01)|1. 파일의 길이를 읽는다.<br/>1.1 파일의 길이가 0이면, 파일 길이 읽기를 재시도한다.<br/>2. 파일을 최대 chunk 길이만큼 읽는다.<br/> |1. 파일의 길이가 0가 아니여야 한다.<br/> 2. read 함수의 return 값으로 받은 길이와 입력 길이가 같아야 한다.|
    ```

13. 테스트 파일은 고정 길이의 event를 append하는 방식을 사용한다.
14. Test 라이브러리를 사용하는 테스트 프로그램은 매우 짧은 토큰을 소모해도 테스트의 진행 결과를 AI가 파악할 수 있도록 한다.
    - 테스트 최종 결과를 넘겨주어, AI가 이를 바탕으로 테스트 레포트를 작성할 수 있도록 한다.
    - 특정 ID가 어떤 Step, 어떤 기준에서 실패했으며 기대되는 값이 무엇이었고 어떤 값이 나왔는지 알게한다. 

15. Test의 자료구조는 개념적으로 아래를 갖추게 하여 언제든지 다른 포맷으로 쉽게 변환할 수 있는 구조를 유지한다.

    - List<Test>
    - Test
      - String description;
      - List<PreCondition> pre_conditions;
        - PreCondition
          - uint32_t number;
          - List<PreCondition> subs;
          - Reference<Test> test;
      - List<Step> steps;
        - Step
          - uint32_t number;
          - List<Step> subs;
          - String description;
          - Status status; // TO_DO, DOING, SUCCESS, FAIL
      - List<Criteria> criterias;
        - Criteria
          - uint32_t number;
          - List<Criteria> subs;
          - String description;
          - CriteriaType type;
            - CriteriaType // 3번 참고
          - String actual
          - String expected;
          - String expected2;
          - String delta;
          - Status status; // NOT_DETERMINED(어법 맞는 거 있으면 그거 써줘), SUCCESS, FAIL

16. Step의 통과기준은 다음 Step으로 넘어간 것이며, 마지막 Step의 통과기준은 Success를 호출했거나 함수가 종료되었을 때다. Step은 Step을 호출했을 때 Doing 상태가 된다.그리고 다음 Step을 수행하기 전에 Step 이후에 실행된 Criteria가 실패했으면 그 Step은 실패처리된다.

> 함수가 종료된 것을 테스트 프로세스가 인지할 수 없으면 무조건 Success를 호출하는 것을 기준으로 한다.


17. 아직 오지 않은 Step이나 Criteria는 회색. 진행 중인 Step은 검은색. 실패한 Step은 빨강색. 성공한 Step은 파랑색으로 보이게 함.

## 비기능적 요구사항

1. 개발 중 요구사항은 개발이 완료되기 직전까지 절대로 주석을 넣지 않는다.
2. Test library는 Single header로 작성하며, AI가 바람직한 테스트 코드를 생성할 수 있도록 테스트 작성 요령을 말해준다.

   - 모든 문장은 주체, 객체, 동사가 명확해야 한다.
   - 요약은 최대한 간결한 한 문장으로 표현한다. 만약, 간결한 한 문장이 되지 않는다면 긴 한 문장보다 짧은 두 문장으로 쪼개는 게 좋다.
   - 과정, 통과조건은 최대한 간결한 문장으로 표현한다.

3. 버전에 대한 명세는 최상위 디렉토리의 README.md에서 한다.
4. 다른 프로젝트의 라이브러리 종속성을 제거하기 위해, Organization과 project_name을 바꿔서 Single Header를 뽑아주는 bash가 존재한다.
    - 버전 추적성을 용이하게 하기 위해 버전이 없는 git tag 위에서는 동작하지 않는다.

## 고민 사항

1. GUI 테스트 어플리케이션은 미리 모든 테스트에 대한 ID, 요약, 과정, 기준에 대한 정보를 전부 수집해야 하는데 Compile time에 이것에 대한 정보를 모두 수집해서 빼줄 수 있을까?