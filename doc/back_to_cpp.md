# Back to C++ — refresh plan (C++14 → C++23)

A learning plan based on this repo: the build already targets C++23 with
warnings-as-errors, CMake presets, and Jenkins CI on arm+x64 — but the sources
are pure C++11/14 style: C function-pointer APIs (`void(*)(int32_t*, size_t)`),
`const char*` names, hand-rolled `std::chrono` timing, raw `std::thread` pools,
polling loops. It is a perfect gym.

And there is a gift inside: `speed_tester/main.cpp` has a genuine data race
(worker threads write `run.state`/`elapsedUs`, the UI thread reads them; the
mutex in `isFinished` guards nothing the writers take — see the NOTE left in
the code asking about it). That is the first modern-C++ exercise, handed to us
by past-us.

## Reading list, in order

| When | Resource | Why |
|---|---|---|
| Week 0 | Scott Meyers, *Effective Modern C++* | Re-warms C++11/14 rust fast; everything else builds on it |
| Week 0–1 | Stroustrup, *A Tour of C++* (3rd ed.) | 250-page sweep of all of C++20; read cover to cover once |
| Ongoing | Filipek, *C++17 in Detail* + *C++20 in Detail* (cppstories.com) | The most practical per-feature write-ups; his blog covers C++23 free |
| Reference | Josuttis, *C++20: The Complete Guide* (+ his *C++23* volume) | Deep dives only when you hit a feature in the plan |
| Phase 2 | Williams, *C++ Concurrency in Action* (2nd ed.) | Threads/atomics/futures; stops at C++17 — pair with Josuttis' *Concurrency with Modern C++* for jthread/semaphores/barriers |
| Free, always | cppreference.com + its compiler-support page; Jason Turner's *C++ Weekly* | Source of truth for "does my compiler have this yet" |

Given the repo name: Alexandrescu's *Writing Fast Code* (CppCon 2019) is
clearly where `alex_sort` comes from — still worth watching for the perf
mindset, but note it predates C++20, so consciously "translate" what you see.

## What actually changed C++14 → 23

C++17 is evolution, not revolution. The leaps are C++20 and, to a lesser
degree, C++23:

| | Language | Library |
|---|---|---|
| **C++17** | structured bindings, `if constexpr`, if-init, fold expressions, CTAD | `optional`/`variant`/`any`, `string_view`, `filesystem`, `charconv`, parallel algorithms |
| **C++20** | **concepts, ranges, coroutines, modules** (the big four), `<=>`, designated init, `consteval` | `span`, `format`, `jthread`/`stop_token`, semaphores/latches/barriers, atomic wait/notify, constexpr containers |
| **C++23** | deducing `this`, `if consteval`, static `operator()` | `expected`, `print`, `move_only_function`, `mdspan`, `generator`, `flat_map`, `stacktrace`, `import std;` |

## The plan: evolve this repo, one standard per phase

### Phase 0 — re-warm-up (a weekend)

Build + run the tests, then run `speed_tester` under ThreadSanitizer and watch
it flag the race. Skim Meyers. No refactors yet.

### Phase 1 — C++17 vocabulary (1–2 weeks)

Mechanical refactors only: `string_view` for all the `const char*` names,
structured bindings in the drawing loops, dedupe the two copies of `measure()`
into `utils` with `[[nodiscard]]`, `std::filesystem` + `charconv` in the
pathfinder's `MapReader`, `try_emplace`/`contains` where map lookups happen.
Small diffs, tests stay green — this rebuilds fluency.

### Phase 2 — C++20, the real jump (2–3 weeks)

- API: sorters take `std::span<int32_t>` instead of pointer+length (the asm
  backends keep the C ABI behind thin shims — good boundary lesson).
- Generics: `template <std::sortable T> void c_quick_sort(std::span<T>)` +
  your own `concept Sorter` — replaces the function-pointer registry, which is
  exactly the concepts pitch.
- Concurrency: fix the race properly — `std::atomic<Run::State>`, worker pool
  on `std::jthread` + `stop_token`, replace the polling loop with a
  `std::latch` or atomic wait/notify. Re-run TSan until clean.
- Rendering: rewrite `draw_table` with ranges + `std::format` (kills the
  `setw`/`strlen` plumbing); `std::source_location` in a tiny assert/log
  helper.

### Phase 3 — C++23 (2 weeks)

`std::expected` as the job-runner's error type, `std::print`,
`std::move_only_function` for tasks, ranges views (`zip`, `chunk`, `to`) in
the benchmark scaffolding, `std::mdspan` over the pathfinder's grid (a
beautiful fit), and if you're brave: `std::generator` for lazily stepping the
A* search, and `import std;` — expect toolchain friction there (check
cppreference's support page; bump CMake to 3.28+ for modules).

### Phase 4 — engineering polish (ongoing)

Sanitizers + clang-tidy into the Jenkins matrix, add real regression tests for
the sorters, and answer the README question: yes, try `mold` — with CMake
3.29+ it is `CMAKE_LINKER_TYPE=mold`, and it mainly shrinks the
edit-link-observe cycles.

## If you want a second project

Something this repo doesn't exercise: a small **task-system library** (thread
pool + futures + cancellation, C++20 concurrency end-to-end), or a **CLI
data-file parser** (expected + string_view + ranges as the design vocabulary).
Both are a week each and reuse everything above.

## Cadence

~6–8 weeks total, one phase at a time, reading the matching book chapters
*before* each phase, not before all of them.
