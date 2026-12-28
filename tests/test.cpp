#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "sceptre.hpp"

#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                       \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

int main() {
    // 1. Full match (DFA path)
    CHECK(sceptre::match<"hello">("hello"));
    CHECK(!sceptre::match<"hello">("hello!"));
    CHECK(sceptre::match<R"([+\-]?\d+)">("-42"));
    CHECK(!sceptre::match<R"([+\-]?\d+)">("-42a"));
    CHECK(sceptre::match<R"(\d{4}-\d{2}-\d{2})">("2026-12-28"));
    CHECK(!sceptre::match<R"(\d{4}-\d{2}-\d{2})">("2026-12-2"));

    // 2. Captures + alternation + quantifiers (1-pass & literal-branch 1-pass)
    {
        const auto m = sceptre::match<R"(\s*(\d+(?:\.\d+)?)\s*([kKmMgG]?)[iI]?[bB]?\s*)">("  64.5 MiB ");
        CHECK(m);
        CHECK(m.get<1>().to_view() == "64.5");
        CHECK(m.get<2>().to_view() == "M");
    }
    {
        const auto m = sceptre::search<R"(app::(State|Flash)<(\w+)>)">("foo(app::Flash<Banner> b)");
        CHECK(m);
        CHECK(m.get<1>().to_view() == "Flash");
        CHECK(m.get<2>().to_view() == "Banner");
    }
    {
        const auto m = sceptre::match<R"((GET|POST|PUT|DELETE|PATCH)\s+([^\s]+))">("POST /api/v2/items");
        CHECK(m);
        CHECK(m.get<1>().to_view() == "POST");
        CHECK(m.get<2>().to_view() == "/api/v2/items");
    }

    // 3. Lazy quantifiers
    {
        const auto m = sceptre::search<
            R"RE(\[\[[\s\S]*?attr::flag\(\s*"([^"]+)"\s*,\s*(true|false)\s*\)[\s\S]*?\]\]\s*bool\s+(\w+))RE">(
            R"([[foo, attr::flag("/dark", true)]] bool dark_mode; [[attr::flag("/beta", false)]] bool beta;)");
        CHECK(m);
        CHECK(m.get<1>().to_view() == "/dark");
        CHECK(m.get<2>().to_view() == "true");
        CHECK(m.get<3>().to_view() == "dark_mode");
    }

    // 4. Word boundaries & anchors
    CHECK(sceptre::search<R"(\breturning\b)">("insert into t values(1) returning id"));
    CHECK(!sceptre::search<R"(\breturning\b)">("select nonreturning from t"));
    CHECK(sceptre::search<R"(^GET\s+/\S+)">("GET /api/users HTTP/1.1"));
    CHECK(!sceptre::search<R"(^GET\s+/\S+)">(" POST /api/users"));
    CHECK(sceptre::search<R"RE(\.at\("([^"]+)"\)$)RE">("v.at(\"user_id\")"));
    CHECK(!sceptre::search<R"RE(\.at\("([^"]+)"\)$)RE">("v.at(\"user_id\").x"));

    // 5. search_all & fixed-offset capture extraction
    {
        std::vector<std::string> found;
        for (const auto m :
             sceptre::search_all<R"(:([A-Za-z_]\w*))">("SELECT * FROM u WHERE id = :user_id AND org = :org_id")) {
            found.emplace_back(m.get<1>().to_view());
        }
        CHECK(found.size() == 2);
        CHECK(found[0] == "user_id");
        CHECK(found[1] == "org_id");
    }

    // 6. starts_with
    {
        const auto m =
            sceptre::starts_with<R"(--\s*@sql:param:\s*(\w+)\s+(\w+\??))">("-- @sql:param: uid int64? extra");
        CHECK(m);
        CHECK(m.get<1>().to_view() == "uid");
        CHECK(m.get<2>().to_view() == "int64?");
    }

    // 7. Edge lengths and positions (0..64 padding)
    for (std::size_t pad = 0; pad <= 64; ++pad) {
        std::string s(pad, ' ');
        s += "192.168.1.42";
        const auto ip = sceptre::search<R"(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})">(s);
        CHECK(ip);
        CHECK(ip.to_view() == "192.168.1.42");

        std::string s2(pad, 'x');
        s2 += " user@a.co";
        const auto em = sceptre::search<R"([a-zA-Z0-9._%+\-]+@[a-zA-Z0-9.\-]+\.[a-zA-Z]{2,})">(s2);
        CHECK(em);
        CHECK(em.to_view() == "user@a.co");
    }

    // 8. ReDoS immunity (linear-time guarantee)
    {
        const std::string evil(41, 'a');
        CHECK(!sceptre::match<"a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?aaaaaaaaaaaaaaaaaaaa">(evil));
        CHECK(sceptre::match<"a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?a?aaaaaaaaaaaaaaaaaaaa">(std::string(40, 'a')));
        CHECK(sceptre::match<"a?a?a?a?a?a?a?a?a?a?aaaaaaaaaaaaaaaaaaaa">(std::string(25, 'a')));
    }

    // 9. Compile-time metadata verification
    static_assert(sceptre::detail::Compiled<R"(\d{4}-\d{2}-\d{2})">::view.has_dfa);
    static_assert(sceptre::detail::Compiled<R"(app::(State|Flash)<(\w+)>)">::view.has_dfa);
    static_assert(sceptre::detail::Compiled<R"(app::(State|Flash)<(\w+)>)">::view.prefix_len == 5);
    static_assert(sceptre::detail::Compiled<R"(app::(State|Flash)<(\w+)>)">::view.is_onepass);
    static_assert(sceptre::detail::Compiled<R"(:([A-Za-z_]\w*))">::view.has_fixed_cap1);

    std::printf("ALL SCEPTRE TESTS PASSED!\n");
    return 0;
}
