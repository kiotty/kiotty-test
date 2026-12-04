# Kiotty-Test

## 목표

1. C++ Single header test library
2. Windows, Linux, MacOS, Android에서 실행가능
3. Android의 Unit Test와 Instrumental Test에서 쉽게 통합 가능하여, JNI 통로를 통해 Android Unit Test framework 또는 Instrumental Test framework가 이 라이브러리에 리턴한 Assert 지점을 그대로 Android Studio framework 상에서 확인할 수 있도록 하기

## Use-case

1. 

```cpp
SETUP("과정 ID", "Context가 성공적으로 초기화되었다.")
{
    STEP(1, "Context를 초기화한다.") {
        auto context_result = createTextContext(GOOD_PARAMETER);

        // 조건문에서 통과 실패하면 Return한다.
        // ASSERT_EQ 대용
        CRIETERIA(1, "Context는 nullptr이 아니어야 한다.", context_result.value != nullptr);
        
        if (a > b) {
            STEP(1,1, "a>b이면, XXX한다.") {
                
                CRIETERIA(2 "a>b였을 때, XXX하면 aaa여야 한다.", 조건문);
            
            }
        }
        else {
            STEP(1,2, "a>b가 아니면, YYY한다.") {
                
                CRIETERIA(3, "a>b였을 때, YYY하면 bbb여야 한다.", 조건문);
            }
        }
    }

    STEP(2, "2번쨰 해야할 행동") {
    
    }
    
    SUCCESS();
};

SETUP("과정 ID", "Context가 잘못된 Configuration을 넣어 실패하여, 에러 메세지를 낸다.")
{
    STEP(1, "첫번쨰로 해야할 행동") {
        auto context_result = createTextContext( WRONG_PARAMETER );        
        CRIETERIA(1, "context 값이 nullptr이다.", context_result.value == nullptr);
        CRIETERIA(2, "context 안의 result 값이 성공이 아니다.", context_result.code != SUCCESS);

    }
}

```

```cpp

TEST("과정 ID", "")
{
    PRE_CONDITION("과정 ID");
}

```

```cpp
SETUP("과정 ID", "")
{
    auto& environment = PRE_CONDITION("과정 ID");

    STEP(1, "");
    releaseTextContext(environment.context);
}
```

