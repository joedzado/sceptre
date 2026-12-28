<p align="center">
  <img src="assets/sceptre-wordmark.png" alt="scept:re — consteval · dfa · simd" width="680">
</p>

<p align="center">
  Single-header C++23 compile-time regular expressions powered by value-level <code>consteval</code> DFA compilation and SIMD prefilters.
</p>

<p align="center">
  <img src="assets/sceptre-perf.svg" alt="scept:re vs CTRE v3 benchmarks" width="900">
</p>

## Why scept:re

Traditional compile-time regex libraries encode parsers and ASTs as recursive C++ template types, triggering thousands of template instantiations per pattern. **scept:re** compiles each pattern in a single imperative `consteval` pass into compact immutable data (byte-class-compressed DFA, Thompson bytecode, literal/tuple prefilters, and 1-pass capture metadata) executed by one shared non-templated runtime engine.

- **Zero template recursion** — 5× faster clean builds than CTRE v3 on Clang 21.
- **SIMD prefilters** — headerless 16-byte vector (`i8x16`) literal, rare-byte pair, 2/3-byte DFA tuple, and inner-literal backward-walk scanners.
- **Linear-time guarantee** — pre-scaled `uint16_t` DFA with inline accept bit, 1-pass deterministic capture extractor, and zero-allocation PikeVM fallback (immune to ReDoS).
- **Single header, stdlib-only** — drop in [`include/sceptre.hpp`](include/sceptre.hpp) with C++23.

## Quick Start

```cpp
#include "sceptre.hpp"

// Full match
bool ok = sceptre::match<R"(\d{4}-\d{2}-\d{2})">("2026-12-28");

// Search with captures
if (auto m = sceptre::search<R"((GET|POST|PUT)\s+([^\s]+))">(req)) {
    auto method = m.get<1>().to_view(); // "POST"
    auto path   = m.get<2>().to_view(); // "/api/v2/items"
}

// Iterate all matches
for (auto m : sceptre::search_all<R"(:([A-Za-z_]\w*))">(sql)) {
    use(m.get<1>().to_view());
}

// Prefix match
auto hdr = sceptre::starts_with<R"(Bearer\s+(\S+))">(auth_header);
```

## Integration

Copy [`include/sceptre.hpp`](include/sceptre.hpp) into your project, or link via CMake:

```cmake
add_subdirectory(sceptre)
target_link_libraries(my_target PRIVATE sceptre::sceptre)
```

## Supported Syntax

Literals, `.`, `[abc]`, `[^a-z]`, `\d` `\D` `\w` `\W` `\s` `\S`, `*` `+` `?` `{n}` `{n,}` `{n,m}` (greedy and lazy `*?` `+?` `??`), alternation `a|b`, capturing `(...)` and non-capturing `(?:...)` groups, anchors `^` `$` `\b` `\B`, escapes `\n` `\r` `\t` `\f` `\v`.

## Benchmarks

30 mixed real-world patterns (HTTP, SQL, C++, CSS, dates, emails, URLs, IPv4) on a 5.5 KB corpus, Apple Clang 21 (`-std=c++23 -O3`, Apple Silicon):

| Metric | scept:re | CTRE v3 | Speedup |
| --- | ---: | ---: | ---: |
| Search runtime (30 regexes × 5.5 KB) | **7.22 µs** | 147.3 µs | **20.4×** |
| Clean compile time (30 patterns) | **562 ms** | 2,803 ms | **5.0×** |

## License

MIT — see [LICENSE](LICENSE).
