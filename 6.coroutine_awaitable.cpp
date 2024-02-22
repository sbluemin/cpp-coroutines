// ~/clang++9 -stdlib=libc++ -std=c++2a

#include <iostream>
#include <thread>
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
        cout << "Foo 1 : " << std::this_thread::get_id() << endl;
        
        co_await suspend_always{};

        cout << "Foo 2 : " << std::this_thread::get_id() << endl;    
        
        co_return;
    };

    auto g = Foo();
    cout << "start" << endl;

    // 코루틴이 끝날 때까지 반복해서 resume
    while (!g.coro.done()) {
        g.coro.resume();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    cout << "end" << endl;
}

int main() {
    coroutine();
    return 0;
}

/*
    output:

    start
    Foo 1 : 138477115950912
    Foo 2 : 138477115950912
    end
    destroyed co handle.
*/