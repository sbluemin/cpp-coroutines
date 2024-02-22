// ~/clang++9 -stdlib=libc++ -std=c++2a

#include <iostream>
#include <experimental/coroutine>

using namespace std;
using namespace std::experimental;

class Generator {
public:
    // C++20 co-routine이 요구하는 스펙을 충족하는 promise_type
    struct Promise {
        Generator get_return_object() { return Generator{ coroutine_handle<Promise>::from_promise(*this) }; }
        suspend_always initial_suspend() { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
    };

    using promise_type = Promise;

    coroutine_handle<promise_type> coro;

    Generator(coroutine_handle<promise_type> h) : coro(h) {}
    ~Generator() { if (coro) coro.destroy(); }
};

void coroutine() {
    const auto Foo = []() -> Generator {
        cout << "Foo" << endl;
        co_await suspend_always{};
        cout << "Foo2" << endl;    
    };

    Foo();
}

int main() {
    coroutine();
    return 0;
}