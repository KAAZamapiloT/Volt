#include <cstdio>
#include <cstdlib>
#include <memory>
#include <volt/JobSystems/Task.hpp>
#include <volt/JobSystems/ThreadPool.hpp>

using volt::Task;
using volt::thread_pool;

void enqueue(thread_pool& pool, Task& t);

// call only after t.release() returned true
void push(thread_pool& pool, Task& t) {
    pool.submit([&pool, &t] {
        t.invoke(t);
        for (std::uint32_t i = 0; i < t.successor_count; ++i)
            enqueue(pool, *t.successors[i]);
    });
}

void enqueue(thread_pool& pool, Task& t) {
    if (t.release()) push(pool, t);
}

void check(bool ok, const char* msg) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::abort(); }
}

void test_sole() {
    auto token = std::make_shared<int>(0);
    Task t;
    t.emplace([token] { *token = 42; });
    check(t.release(), "not ready");
    t.invoke(t);
    check(*token == 42, "did not run");
    check(token.use_count() == 1, "capture not destroyed");
}

void test_diamond(thread_pool& pool) {
    for (int i = 0; i < 10000; ++i) {
        int va = 0, vb = 0, vc = 0, vd = 0;
        Task a, b, c, d;
        a.emplace([&] { va = 1; });
        b.emplace([&] { vb = va + 1; });
        c.emplace([&] { vc = va + 2; });
        d.emplace([&] { vd = vb + vc; });
        a.precede(b); a.precede(c);
        b.precede(d); c.precede(d);

        enqueue(pool, d); enqueue(pool, c);  // reverse order on purpose
        enqueue(pool, b); enqueue(pool, a);
        pool.wait();
        check(vd == 5, "wrong order");
    }
}

int main() {
    test_sole();
    thread_pool pool(4);
    test_diamond(pool);
    std::puts("OK");
}
