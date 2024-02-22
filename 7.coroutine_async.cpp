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
}

int main() {
    coroutine();
    return 0;
}

/*
    output:

    start
    Foo 1 : 128589483849536
    Foo 2 : 128589483845376
    end
    destroyed co handle.
*/