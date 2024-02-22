// ~/clang++9 -stdlib=libc++ -std=c++2a

#include <iostream>
#include <experimental/coroutine>

using namespace std;
using namespace std::experimental;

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

int main() {
    coroutine();
    return 0;
}

/*
    output:

    start
    Foo
    10
    end
    Foo2
    20
    destroyed co handle.
*/