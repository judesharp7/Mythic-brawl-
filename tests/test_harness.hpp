#pragma once

#include <cstdio>
#include <cstdlib>

namespace mythic_test {

inline int& failCount() {
    static int count = 0;
    return count;
}

inline int& checkCount() {
    static int count = 0;
    return count;
}

}  // namespace mythic_test

#define MB_CHECK(expr)                                                                 \
    do {                                                                               \
        ++::mythic_test::checkCount();                                                 \
        if (!(expr)) {                                                                 \
            std::fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #expr);     \
            ++::mythic_test::failCount();                                              \
        }                                                                              \
    } while (0)

#define MB_CHECK_EQ(a, b)                                                              \
    do {                                                                               \
        ++::mythic_test::checkCount();                                                 \
        const auto _va = (a);                                                          \
        const auto _vb = (b);                                                          \
        if (!(_va == _vb)) {                                                           \
            std::fprintf(stderr, "[FAIL] %s:%d: %s != %s\n", __FILE__, __LINE__, #a, #b); \
            ++::mythic_test::failCount();                                              \
        }                                                                              \
    } while (0)
