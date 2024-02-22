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

int main() {
    coroutine();
    return 0;
}