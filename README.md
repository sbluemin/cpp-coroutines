# Coroutine

## 각 컴파일러별 코루틴 컴파일 방법

- cl (visual studio) : /std:c++latest
- g++ : -std=c++20 -fcoroutines
- clang++ : **clang**의 경우 아직 실험 단계에 있기 때문에 `experimental/coroutine`을 include 해야함

## 기본적인 코루틴

<aside>
💡 테스트를 진행한 환경은 clang++ 환경이기 때문에 experimental 네임스페이스를 사용합니다. 
g++과 cl의 경우에는 std에 포함되어 있음

</aside>

```cpp
using namespace std;
using namespace std::experimental;

class Generator {
public:
};

void coroutine() {
    const auto Foo = []() -> Generator {
        cout << "Foo" << endl;
        co_await suspend_always{};
        cout << "Foo2" << endl;    
    };

    Foo();
}
```

위 코드 컴파일시에 다음과 같은 컴파일 오류가 발생

```cpp
error: this function cannot be a coroutine: 'std::experimental::coroutine_traits<Generator, const (lambda at /Users/sbluemin/workspace/cpp-test/main.cpp:194:22) &>' has no member named 'promise_type'
[build]     const auto Foo = []() -> Generator {
[build]                      ^
```

오류가 발생하는 이유는 컴파일러가 코루틴 문법 발견시 다음과 같은 코드로 변환

```cpp
Generator Foo() {
	Generator::promise_type pro;
	Generator g = pro.get_return_object();
	co_await pro.initial_suspend();

  try {
		cout << "Foo" << endl;
		co_await suspend_always{};
		cout << "Foo2" << endl;
  }
	catch (...) {
		pro.unhandled_exception();
	}
	pro.return_void();
	co_await pro.final_suspend();
}
```

이에 따라 `promise_type`을 찾을 수 없다는 오류가 발생

즉, 코루틴을 사용하기 위한 Generator는 C++ Coroutine이 정의하는 요구사항을 충족해야 함을 유추 할 수 있다.

<aside>
💡 코루틴을 정의하기 위한 클래스 이름인 **Generator**는 C++20에서 정의하는 일반명사이며 코루틴의 개념중 하나인 이름으로 쓰이고 있다.
이는 다른 Modern Language가 가지는 코루틴보다 C++20은 더 넓은 범위로 코루틴의 기능을 Flexable하게 개발자에게 제공되기 때문이다.

</aside>

> Using a yielding coroutine to serve a number of values to the caller is generally called a "generator".
How "simple" this makes your code depends on your generator framework (ie: the coroutine return type and its associated coroutine machinery). 
But good generator frameworks can expose range interfaces to the generation, allowing you to apply C++20 ranges to them and do all sorts of interesting compositions.
> 

## Generator 첫번째 규칙

- `promise_type` 이 있어야 한다.
- `coroutine_handle<>` 멤버가 있어야 한다.
- 인자가 한개인 생성자
- 소멸자에서 코루틴 파괴

```cpp
class Generator
{
public:
    struct Promise {};
    using promise_type = Promise;

    coroutine_handle<promise_type> coro;

    Generator(coroutine_handle<promise_type> h) : coro(h) {}
    ~Generator() { if (coro) coro.destroy(); }
};
```

위의 코드를 컴파일 하면 다음과 같은 다른 오류를 접하게 된다.

```cpp
[build] /Users/sbluemin/workspace/cpp-test/main.cpp:201:22: error: no member named 'initial_suspend' in 'Generator::Promise'
[build]     const auto Foo = []() -> Generator {
[build]                      ^
```

컴파일 에러를 해석하자면 ***Generator내에 정의된 Promise내 initial_suspend가 없음*** 인데 이 에러를 토대로 유추해보자면 Generator는 아래와 같은 규칙이 추가로 적용된다는 것을 알 수 있다.

<aside>
💡 점점 복잡해지지만 위에서 설명한 **컴파일러가 생성한 코드**를 다시 보게되면 이해가 될 것이다.

</aside>

## Generator 두번째 규칙

- promise_type내 get_return_object가 정의되어야 한다.
- promise_type내 initial_suspend가 정의되어야 한다.
- promise_type내 return_void가 정의되어야 한다.
- promise_type내 final_suspend가 정의되어야 한다.
- promise_type내 unhandled_exception가 정의되어야 한다.

```cpp
// C++20 co-routine이 요구하는 스펙을 충족하는 promise_type
struct Promise {
    Generator get_return_object() { return Generator{ coroutine_handle<Promise>::from_promise(*this) }; }
    suspend_always initial_suspend() { return {}; }
    suspend_always final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::terminate(); }
};
using promise_type = Promise;
```

위 코드를 정의하고 컴파일을 해보면 정상적으로 컴파일이 된다.

<aside>
💡 이러한 규칙들을 지키는것을 Coroutine Framework (일반화된 코루틴)라 불린다.

</aside>

## Coroutine 구현 정리

```cpp
/*
 * Generator
 */
class Generator {
public:
  struct Promise {
			// 코루틴을 생성하기 위한 메소드
			// 컴파일러가 여기서 코루틴 핸들이 생성되고 힙 메모리에 코루틴의 스택 정보가 포함
      Generator get_return_object() { 
				return Generator{ 
						coroutine_handle<Promise>::from_promise(*this) 
				}; 
			}
      suspend_always initial_suspend() { return {}; }
      suspend_always final_suspend() noexcept { return {}; }
      void return_void() {}
      void unhandled_exception() { std::terminate(); }
  };
  using promise_type = Promise;

	// 코루틴의 컨텍스트를 가리키기 위한 핸들
  coroutine_handle<promise_type> coro;

	// 코루틴 생성자
  Generator(coroutine_handle<promise_type> h) : coro(h) {}

	// 코루틴 소멸자
  ~Generator() { 
			// 코루틴 핸들이 유효하다면 코루틴 핸들 제거
      if (coro) 
				coro.destroy(); 
     
      cout << "destroyed co handle." << endl;
  }
};

/*
 * 코루틴 테스트 코드
 */
void coroutine() {
    using namespace std;
    using namespace std::experimental;
		
		// 아래 컴파일러가 변환한 코루틴 코드를 보면서 동작 흐름 파악
    const auto Foo = []() -> Generator {
        cout << "Foo" << endl;
        co_await suspend_always{};
        cout << "Foo2" << endl;    
    };

    auto g = Foo();

    cout << "start" << endl;
    g.coro.resume();

    cout << "end" << endl;
    g.coro.resume();
}

/*
 * 컴파일러가 변환한 코루틴 코드
 */
Generator Foo() {
	Generator::promise_type pro;

	// Generator 객체를 생성하며 코루틴의 Stack frame을 힙 메모리에 보관
	// Generator내 promise_type에 정의한 메소드 호출
	Generator g = pro.get_return_object();
	
	// Generator내 promise_type에 정의한 메소드 호출
	// *해당 메소드 구현 여부에 따라 최초 호출시 lazy execute(awaitable_object 참조)를 할지 달라짐
	co_await pro.initial_suspend();

  try {
		cout << "Foo" << endl;

		// Generator내 promise_type에 정의한 메소드 호출
		co_await suspend_always{};
		cout << "Foo2" << endl;
  }
	catch (...) {
		// Generator내 promise_type에 정의한 메소드 호출
		pro.unhandled_exception();
	}

	// Generator내 promise_type에 정의한 메소드 호출
	pro.return_void();

	// Generator내 promise_type에 정의한 메소드 호출
	co_await pro.final_suspend();
}

/*
 * 실행 결과
 */
start
Foo
end
Foo2
destroyed co handle.
```

## co_yield 키워드

await를 수행하는 중간에 값을 전달해야 할 때는 `co_yield` 를 사용 할 수 있다.

co_yield 또한 co_await와 마찬가지로 해당 키워드를 만나면 컴파일러는 다음과 같은 코드로 변환한다.

`co_await pro.yield_value(10)` (아래 코드의 주석 참조)

이를 통해 co_yield도 마찬가지로 추가적인 요구사항을 충족해야 함을 알 수 있다.

```cpp
/*
 * Generator
 */
class Generator {
public:
    struct Promise {
        int current_value;

        Generator get_return_object() { return Generator{ coroutine_handle<Promise>::from_promise(*this) }; }
        suspend_always initial_suspend() { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
				
				// co_yield를 지원하기 위한 메소드
				// initial_suspend와 final_suspend와 마찬가지로 awaitable_object를 반환해야한다.
        auto yield_value(int value) {
            current_value = value;
            return suspend_always{};
        }
    };
    using promise_type = Promise;

    coroutine_handle<promise_type> coro;

    Generator(coroutine_handle<promise_type> h) : coro(h) {}
    ~Generator() { 
        if (coro) 
            coro.destroy(); 
        
        cout << "destroyed co handle." << endl;
    }
};

/*
 * 테스트 코드 
 */
void coroutine() {
    const auto Foo = []() -> Generator {
        cout << "Foo" << endl;
				// 해당 키워드를 만나면 컴파일러는 다음과 같은 코드로 변환
				// co_await pro.yield_value(10)
        co_yield 10;

        cout << "Foo2" << endl;    
				// 해당 키워드를 만나면 컴파일러는 다음과 같은 코드로 변환
				// co_await pro.yield_value(20)
        co_yield 20;
    };

    auto g = Foo();

    cout << "start" << endl;
    g.coro.resume();
    cout << g.coro.promise().current_value << endl;

    cout << "end" << endl;
    g.coro.resume();
    cout << g.coro.promise().current_value << endl;
}

/*
 * 실행 결과
 */
start
Foo
10
end
Foo2
20
destroyed co handle.
```

## awaitable object

### 개요

co_await에 사용되는 std::suspend_always는 단순한 구조체임

```cpp
struct suspend_always {
  _LIBCPP_INLINE_VISIBILITY
  bool await_ready() const _NOEXCEPT { return false; }
  _LIBCPP_INLINE_VISIBILITY
  void await_suspend(coroutine_handle<>) const _NOEXCEPT {}
  _LIBCPP_INLINE_VISIBILITY
  void await_resume() const _NOEXCEPT {}
};
```

co_await를 만나 위와 같은 구조체를 통하여 coroutine은 다음과 같은 작업을 하게 됨

```cpp
// 아래 코드를 만나면 컴파일러는 다음과 같이 코드를 변환
co_await std::suspend_always{};

/*
 * 컴파일러 변환 코드 
 */
std::suspend_always _awaiter;
if (!_awaiter.await_ready()) {
	_awaiter.await_suspend(coroutine_handle);

	// < SUSPEND COROUTINE >
}
// < RESUME COROUTINE >
_awaiter.await_resume();
```

suspend_always의 경우 await_ready가 false를 반환하므로 변환된 코드에 의해 즉시 suspend 상태로 전이됨

```cpp
const auto Foo = []() -> Generator {
    cout << "Foo 1 : " << std::this_thread::get_id() << endl;
    
    co_await suspend_always{};

    cout << "Foo 2 : " << std::this_thread::get_id() << endl;    
};

auto g = Foo();
cout << "start" << endl;
g.coro.resume();

// 코루틴이 끝날 때까지 반복해서 resume
while (!g.coro.done()) {
    g.coro.resume();
    std::this_thread::sleep_for(std::chrono::seconds(1));
}

cout << "end" << endl;

/*
 * 실행 결과
 */
start
Foo 1 : 138477115950912
Foo 2 : 138477115950912
end
destroyed co handle.
```

suspend_always가 아닌 미리 정의된 suspend_never를 사용 했을 경우 await_ready가 true를 반환하므로 콜러로 전환되지 않고 즉시 실행됨

```cpp
const auto Foo = []() -> Generator {
    cout << "Foo 1 : " << std::this_thread::get_id() << endl;
    
    co_await suspend_never{};

    cout << "Foo 2 : " << std::this_thread::get_id() << endl;    
};

auto g = Foo();
cout << "start" << endl;
g.coro.resume();

while (!g.coro.done())
    std::this_thread::sleep_for(std::chrono::seconds(1));

cout << "end" << endl;

/*
 * 실행 결과
 */
start
Foo 1 : 0x1000ac580
Foo 2 : 0x1000ac580
end
destroyed co handle.
```

### 응용

이에 따라 custom awaitable object를 정의하여 co_await를 재미나게 제어 할 수 있음.

아래 예제는 std::async를 흉내 낸 코드

```cpp
const auto Foo = []() -> Generator {
    struct suspend_then_resume_thread {
        bool await_ready() const noexcept { return false; }
        void await_suspend(coroutine_handle<> h) { 
            std::thread t([h]() mutable { h.resume(); });
            t.detach();
        }
				int await_resume() const noexcept { return 0; }
    };

    cout << "Foo 1 : " << std::this_thread::get_id() << endl;
    
    co_await suspend_then_resume_thread{};

    cout << "Foo 2 : " << std::this_thread::get_id() << endl;    
};

auto g = Foo();
cout << "start" << endl;

// 코루틴 재개
g.coro.resume();

while (!g.coro.done())
    std::this_thread::sleep_for(std::chrono::seconds(1));

cout << "end" << endl;

/*
 * 실행 결과
 */
start
Foo 1 : 0x1000b8580
Foo 2 : 0x16fe87000
end
destroyed co handle.
```

## 정리

개인적으로 C++20이 제공하는 코루틴의 아래 3가지 의미를 이해하는것이 핵심이라 생각하며 **awaitable object**는 그 뒤에 코루틴을 Advanced하게 쓰기 위한 심화 과정이라고 생각한다.

- C++20이 제공하는 코루틴의 디자인 컨셉과 철학이 무엇인가?
- 코루틴이 내부적으로 어떻게 작동하는가?
- Coroutine Framework를 프로그래머블하게 개발자가 구현하게 함으로써 얻는 이점 (다른 Modern Language에 비해)은 무엇인가?