// ~/clang++9 -stdlib=libc++ -std=c++2a

#include <iostream>
#include <experimental/coroutine>

using namespace std;
using namespace std::experimental;

class Generator {
public:
    struct Promise {};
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