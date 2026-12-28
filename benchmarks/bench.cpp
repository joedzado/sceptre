#include <chrono>
#include <cstdio>
#include <string>
#include <string_view>

#ifdef USE_CTRE
#include <cstddef>
#include <ctre.hpp>
#include <ranges>
namespace rx = ctre;
#else
#include "sceptre.hpp"
namespace rx = sceptre;
#endif

// 30 realistic patterns (HTTP, SQL, C++, CSS, logs, URLs, dates, JSON)
static volatile std::size_t g_sink = 0;

__attribute__((noinline)) static std::size_t run_all(std::string_view corpus, int iters) {
    std::size_t hits = 0;
    for (int i = 0; i < iters; ++i) {
        if (rx::search<R"RE(app::(State|Flash)<(\w+)>)RE">(corpus)) ++hits;
        if (rx::search<
                R"RE(\[\[[\s\S]*?attr::flag\(\s*"([^"]+)"\s*,\s*(true|false)\s*\)[\s\S]*?\]\]\s*bool\s+(\w+))RE">(
                corpus))
            ++hits;
        if (rx::search<R"RE((?:struct|class)\s+(\w+)\s*\{)RE">(corpus)) ++hits;
        if (rx::search<R"RE(namespace\s+([\w:]+)\s*\{)RE">(corpus)) ++hits;
        if (rx::search<R"RE(\[\[\s*attr::route\s*\(\s*"([^"]+)"\s*\)\s*\]\])RE">(corpus)) ++hits;
        if (rx::search<R"RE((GET|POST|PUT|DELETE|PATCH)\s+([^\s]+))RE">(corpus)) ++hits;
        if (rx::search<R"RE(--\s*@sql:name:\s*(\w+))RE">(corpus)) ++hits;
        if (rx::search<R"RE(--\s*@sql:param:\s*(\w+)\s+(\w+\??))RE">(corpus)) ++hits;
        if (rx::search<R"RE(--\s*@sql:model:\s*(\w+))RE">(corpus)) ++hits;
        if (rx::search<R"RE(--\s*@sql:scalar:\s*(\w+\??))RE">(corpus)) ++hits;
        if (rx::search<R"RE(:([A-Za-z_]\w*))RE">(corpus)) ++hits;
        if (rx::search<R"RE(\b(?:select|insert|update|delete)\b)RE">(corpus)) ++hits;
        if (rx::search<R"RE(\breturning\b)RE">(corpus)) ++hits;
        if (rx::search<R"RE(\.([A-Za-z][A-Za-z0-9_\-]*))RE">(corpus)) ++hits;
        if (rx::search<R"RE(#([A-Za-z][A-Za-z0-9_\-]*))RE">(corpus)) ++hits;
        if (rx::search<R"RE(\{(\w+)\})RE">(corpus)) ++hits;
        if (rx::search<R"RE(stream_sse\s*\()RE">(corpus)) ++hits;
        if (rx::search<R"RE(stream_ws\s*\()RE">(corpus)) ++hits;
        if (rx::search<R"RE(\bauth_guards\s*\(\s*\))RE">(corpus)) ++hits;
        if (rx::search<R"RE(\broute_guards\s*\(\s*\))RE">(corpus)) ++hits;
        if (rx::search<R"RE(\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2})RE">(corpus)) ++hits;
        if (rx::search<R"RE([a-zA-Z0-9._%+\-]+@[a-zA-Z0-9.\-]+\.[a-zA-Z]{2,})RE">(corpus)) ++hits;
        if (rx::search<R"RE(https?://[a-zA-Z0-9.\-]+(?::\d+)?(?:/[^\s]*)?)RE">(corpus)) ++hits;
        if (rx::search<R"RE(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})RE">(corpus)) ++hits;
        if (rx::search<R"RE(set\((\w+)_PACKAGE_FOLDER_RELEASE)RE">(corpus)) ++hits;
        if (rx::search<R"RE(Task\s*<\s*(?:http::)?Response\s*>\s+(\w+)\s*\()RE">(corpus)) ++hits;
        if (rx::search<R"RE(\.(?:state|flash)\((\w+)\s*\{)RE">(corpus)) ++hits;
        if (rx::search<R"RE((?:has|clear|require)<(\w+)>)RE">(corpus)) ++hits;
        if (rx::search<R"RE(version\s*=\s*"([^"]+)")RE">(corpus)) ++hits;
        if (rx::search<R"RE(-o\s+\S+)RE">(corpus)) ++hits;
    }
    return hits;
}

int main() {
    std::string corpus;
    for (int i = 0; i < 60; ++i) {
        corpus += "    int x = compute_value(a, b, c); // regular source line without matches here\n";
    }
    corpus += R"(
namespace app::routes {
struct User { int id; };
[[attr::flag("/dark", true)]] bool dark_mode;
[[attr::route("GET /api/users/{id}")]]
auto fetch(app::State<Session> s) -> http::Task<http::Response>;
-- @sql:name: get_user
-- @sql:param: uid int64
-- @sql:model: User
-- @sql:scalar: int64?
SELECT * FROM users WHERE id = :uid RETURNING id;
.btn-primary #main-nav
stream_sse(req); stream_ws(req); auth_guards(); route_guards();
2026-12-28T13:55:00 user@example.com https://example.com:8443/v1/test 192.168.1.42
set(WebP_PACKAGE_FOLDER_RELEASE "/opt")
Task<Response> render_get(req)
ctx.state(Session{}); ctx.has<Session>();
version = "2.0.11" -o build/out.o
}
)";

    g_sink = run_all(corpus, 50);

    const int iters = 2000;
    const auto t0 = std::chrono::steady_clock::now();
    const std::size_t hits = run_all(corpus, iters);
    const auto t1 = std::chrono::steady_clock::now();
    g_sink = hits;

    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::printf("%s: hits=%zu  %.2f ms  (%.2f us/iter across 30 regexes on %zu B)\n",
#ifdef USE_CTRE
                "CTRE",
#else
                "sceptre",
#endif
                hits, ms, (ms * 1000.0) / iters, corpus.size());
    return 0;
}
