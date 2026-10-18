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

// Minimal test harness: TEST(name) registers a case, CHECK(expr) records a
// failure and continues, REQUIRE(expr) stops the current case.
namespace check
{
    struct Case {
        const char *name;
        std::function<void()> body;
    };

    inline std::vector<Case> &cases()
    {
        static std::vector<Case> all;
        return all;
    }

    inline int &failures()
    {
        static int count = 0;
        return count;
    }

    struct Registrar {
        Registrar(const char *name, std::function<void()> body) { cases().push_back({name, std::move(body)}); }
    };

    struct RequireFailed {};

    inline void fail(const char *expr, const char *file, int line)
    {
        ++failures();
        std::cerr << "  " << file << ":" << line << ": CHECK failed: " << expr << "\n";
    }

    inline int runAll()
    {
        for (auto const &c : cases()) {
            int const before = failures();
            try {
                c.body();
            } catch (RequireFailed const &) {
            } catch (std::exception const &e) {
                ++failures();
                std::cerr << "  exception: " << e.what() << "\n";
            }
            std::cout << (failures() == before ? "[ OK ] " : "[FAIL] ") << c.name << "\n";
        }
        std::cout << cases().size() << " cases, " << failures() << " failed checks\n";
        return failures() == 0 ? 0 : 1;
    }
}

#define CHECK_CONCAT_(a, b) a##b
#define CHECK_CONCAT(a, b) CHECK_CONCAT_(a, b)
#define TEST(name) \
    static void CHECK_CONCAT(test_, __LINE__)(); \
    static check::Registrar CHECK_CONCAT(registrar_, __LINE__)(name, CHECK_CONCAT(test_, __LINE__)); \
    static void CHECK_CONCAT(test_, __LINE__)()
#define CHECK(expr) do { if (!(expr)) check::fail(#expr, __FILE__, __LINE__); } while (0)
#define REQUIRE(expr) do { if (!(expr)) { check::fail(#expr, __FILE__, __LINE__); throw check::RequireFailed{}; } } while (0)
#define CHECK_MAIN() int main() { return check::runAll(); }

#endif /* !CHECK_HPP_ */
