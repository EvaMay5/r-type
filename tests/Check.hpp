/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** Check
*/

#ifndef CHECK_HPP_
#define CHECK_HPP_

#include <functional>
#include <iostream>
#include <string>
#include <vector>

// Minimal test harness: no dependency, one executable per file, run by CTest.
namespace check
{
    inline int failures = 0;

    struct Test {
        std::string name;
        std::function<void()> body;
    };

    inline std::vector<Test> &tests()
    {
        static std::vector<Test> all;
        return all;
    }

    struct Register {
        Register(std::string name, std::function<void()> body) { tests().push_back({std::move(name), std::move(body)}); }
    };

    inline int runAll()
    {
        for (auto const &test : tests()) {
            int const before = failures;
            test.body();
            std::cout << (failures == before ? "[ OK ] " : "[FAIL] ") << test.name << std::endl;
        }
        std::cout << tests().size() << " tests, " << failures << " failed checks" << std::endl;
        return failures == 0 ? 0 : 1;
    }
}

#define CHECK_CONCAT_(a, b) a##b
#define CHECK_CONCAT(a, b) CHECK_CONCAT_(a, b)
#define TEST(name) \
    static void CHECK_CONCAT(test_, __LINE__)(); \
    static check::Register CHECK_CONCAT(reg_, __LINE__)(name, CHECK_CONCAT(test_, __LINE__)); \
    static void CHECK_CONCAT(test_, __LINE__)()
#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            ++check::failures; \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK(" #cond ") failed" << std::endl; \
        } \
    } while (0)

#endif /* !CHECK_HPP_ */
