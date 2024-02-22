// ~/clang++9 -stdlib=libc++ -std=c++2a

#include <iostream>
#include <experimental/coroutine>

using namespace std;
using namespace std::experimental;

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

int main() {
    coroutine();
    return 0;
}