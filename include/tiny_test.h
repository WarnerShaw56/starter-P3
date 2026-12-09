// ============================================================================
//  tiny_test.h  -  a 60-line test harness, supplied by the course.
//
//  We do not use a real testing framework this semester: the point is that a
//  test is nothing more magical than a function that checks something and
//  counts failures.
//
//  Use it like this:
//
//      #include "tiny_test.h"
//      #include "grid.h"
//
//      TEST(a_new_grid_has_the_size_you_asked_for) {
//          Grid g(4, 3);
//          CHECK_EQ(g.width(), 4);
//          CHECK_EQ(g.height(), 3);
//      }
//
//      int main() { return tiny_test::run_all(); }
//
//  Name your tests as sentences. A failing test should read like a bug report.
// ============================================================================
#ifndef COURSE_TINY_TEST_H
#define COURSE_TINY_TEST_H

#include <cstdio>
#include <string>

namespace tiny_test {

typedef void (*TestFn)();

const int MAX_TESTS = 256;

struct Registry {
    TestFn      fns[MAX_TESTS];
    const char *names[MAX_TESTS];
    int         count;
    int         failures;
    const char *current;
};

inline Registry &registry() {
    static Registry r = {{0}, {0}, 0, 0, ""};
    return r;
}

inline bool add(const char *name, TestFn fn) {
    Registry &r = registry();
    if (r.count < MAX_TESTS) {
        r.names[r.count] = name;
        r.fns[r.count]   = fn;
        ++r.count;
    }
    return true;
}

inline void fail(const char *file, int line, const std::string &message) {
    Registry &r = registry();
    ++r.failures;
    std::printf("  FAIL %s\n       %s:%d\n       %s\n",
                r.current, file, line, message.c_str());
}

inline int run_all() {
    Registry &r = registry();
    std::printf("running %d test(s)\n", r.count);
    for (int i = 0; i < r.count; ++i) {
        r.current = r.names[i];
        const int before = r.failures;
        r.fns[i]();
        if (r.failures == before) std::printf("  ok   %s\n", r.names[i]);
    }
    if (r.failures == 0) {
        std::printf("ALL TESTS PASSED\n");
        return 0;
    }
    std::printf("%d CHECK(S) FAILED\n", r.failures);
    return 1;
}

} // namespace tiny_test

#define TEST(name)                                                            \
    static void name();                                                       \
    static const bool name##_registered = tiny_test::add(#name, &name);       \
    static void name()

#define CHECK(condition)                                                      \
    do {                                                                      \
        if (!(condition)) {                                                   \
            tiny_test::fail(__FILE__, __LINE__,                               \
                            std::string("expected: ") + #condition);          \
        }                                                                     \
    } while (false)

#define CHECK_EQ(actual, expected)                                            \
    do {                                                                      \
        if (!((actual) == (expected))) {                                      \
            tiny_test::fail(__FILE__, __LINE__,                               \
                            std::string(#actual) + " != " + #expected);       \
        }                                                                     \
    } while (false)

#define CHECK_STR_EQ(actual, expected)                                        \
    do {                                                                      \
        std::string a_ = (actual);                                            \
        std::string e_ = (expected);                                          \
        if (a_ != e_) {                                                       \
            tiny_test::fail(__FILE__, __LINE__,                               \
                            "got [" + a_ + "] want [" + e_ + "]");            \
        }                                                                     \
    } while (false)

#endif // COURSE_TINY_TEST_H
