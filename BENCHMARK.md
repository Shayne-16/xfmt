# XFMT Benchmarks

Microbenchmarks for the `xformat()` engine and the `xstr` core primitive, measured
with two builds of the same harness:

| label | source |
| --- | --- |
| **before** | `51f467f` (the commit before the stack-overflow fix) |
| **after** | `faecf85` (`[fix]: Fix stack overflow caused by width and several xstr bugs`) |

> **Provenance.** Every figure in this document was produced by an AI agent
> (DeepSeek Harness, model `deepseek-v4-flash`) invoking tools on the maintainer's own
> machine. Nothing here is estimated or copied from elsewhere: each number was measured,
> the harness verified byte-equality against the `snprintf` control before timing
> anything, the whole collection was re-run with the collection order reversed, and the
> results have been reviewed and approved by the maintainer.

The goal is twofold: show how `xfmt` compares to `snprintf`, and be honest about what
the safety fixes cost in throughput.

## Test environment

| item | value |
| --- | --- |
| CPU | Intel(R) Core(TM) Ultra 5 225H (hybrid, 14 threads) |
| benchmark core | pinned to CPU 2 (a 4.9 GHz P-core) via `taskset -c 2` |
| scaling governor | `powersave` |
| OS / kernel | Ubuntu 26.04.1 LTS / 7.0.0-31-generic |
| compiler | gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0 |
| C library | glibc 2.43 |
| flags | `-std=c11 -O2` |

## Method

* **Timing** — `clock_gettime(CLOCK_MONOTONIC)`. Each case runs a warm-up, then 9
  in-process repetitions of 10 000 calls; the min and median of those 9 are kept.
  The whole binary is then run **5 times** and the median of the 5 per-run values is
  reported, per version.
* **Workload** — every call formats 100 placeholders, so a result is reported as
  **ns per placeholder** to make the cases comparable.
* **Optimisation barrier** — the returned length is written to a `volatile` sink.
* **Equivalence check** — before trusting any number, the harness verifies that
  `xformat()` and the `snprintf` loop produce **byte-identical output** for every
  benchmarked pattern. This matters: an earlier revision of this harness compared
  `{0d}` formatting `0` against `snprintf` formatting `42`, i.e. two different amounts
  of work. Both `before` and `after` pass the check.
* **Baseline** — the control side is a `snprintf()` loop that performs the same number
  of formatting operations with the same length checking. It is the closest
  "caller-provided buffer, bounded write" analogue of what `xformat()` does.

Cases:

| case | format string (×100) | control |
| --- | --- | --- |
| `int_seq` | `{d} ` (sequential, consumes 100 args, values 0..99) | `%d ` |
| `int_idx` | `{0d} ` (index reuse, one arg) | `%d ` with 42 |
| `hex_idx` | `{0x} ` | `%x ` with 42 |
| `str_idx` | `{0s} ` | `%s ` with `"hello"` |
| `dbl_p2` | `{0f:.2} ` | `%.2f ` with 3.14 |
| `hex_pad60` | `{0x:60} ` | `%060x ` with 42 |

## Results

All numbers are ns per placeholder, median of 5 runs, pinned to CPU 2. Lower is better.
Absolute values drift by up to ~15% between sessions on this machine (see caveats) —
**the ratios are the stable part**.

### 1. `xfmt` vs `snprintf` (after, `faecf85`)

| case | xfmt | snprintf | xfmt / snprintf |
| --- | ---: | ---: | ---: |
| `int_seq` | 26.29 | 31.28 | **0.84×** |
| `int_idx` | 25.16 | 31.78 | **0.79×** |
| `hex_idx` | 25.71 | 31.76 | **0.81×** |
| `str_idx` | 24.76 | 23.50 | 1.05× |
| `dbl_p2` | 41.76 | 61.58 | **0.68×** |
| `hex_pad60` | 33.46 | 33.61 | 1.00× |

`xfmt` is faster than `snprintf` in five of six cases, and roughly on par in the sixth
(pure `%s` passthrough, where there is nothing to convert). The float case is the
largest win — glibc performs exact decimal conversion for `%f`, while `xfmt`
uses fixed-point arithmetic.

### 2. What the fixes cost (before → after)

| case | before | after | delta |
| --- | ---: | ---: | ---: |
| `int_seq` | 25.09 | 26.29 | +4.8% |
| `int_idx` | 24.36 | 25.16 | +3.3% |
| `hex_idx` | 25.49 | 25.71 | +0.9% |
| `str_idx` | 24.51 | 24.76 | +1.0% |
| `dbl_p2` | 30.42 | 41.76 | **+37.3%** |
| `hex_pad60` | 29.56 | 33.46 | **+13.2%** |

Re-running the collection with the order reversed (new first, old second) reproduces
the same deltas (+5.0% / +3.0% / +0.8% / −0.0% / +37.2% / +13.7%), so these are not
ordering or warm-up artefacts.

### 3. Where the cost comes from

Four builds were measured in a single session so the deltas are internally comparable:
`before`, `after`, and the two variants below. Values are relative to `before`
**from that same session**.

| variant | what differs from `after` |
| --- | --- |
| `after` | — |
| `parser-reverted` | `src/xfmt.c` restored to the old (overflow-prone) parser; converter unchanged |
| `double-scaling` | the float scaling uses `double` instead of `long double` |

| case | before | after | parser-reverted | double-scaling |
| --- | ---: | ---: | ---: | ---: |
| `int_seq` | 1.000 | 1.039 | 1.045 | 1.045 |
| `int_idx` | 1.000 | 1.023 | 1.041 | 1.025 |
| `hex_idx` | 1.000 | 1.002 | 1.012 | 1.010 |
| `str_idx` | 1.000 | 0.975 | 0.986 | 1.012 |
| `dbl_p2` | 1.000 | **1.416** | 1.414 | **1.054** |
| `hex_pad60` | 1.000 | 1.125 | 1.097 | 1.123 |

Conclusions:

* **The parser changes are performance-neutral.** `parser-reverted` tracks `after`
  for every case, so the saturation checks added to the FSM cost nothing measurable.
* **The float regression is almost entirely `long double`.** `double-scaling` lands at
  1.054 while `after` is at 1.416: about 88% of the +38% is the extended-precision
  multiply used to match `printf`'s round-half-to-even for values such as `0.35`.
  The remaining ~5% is the carry propagation, the `nan`/`inf` guard and the
  large-magnitude path — that is the price of correctness, not of the precision change.
* **Wide padding (+12%) comes from splitting one batched write into two.** Before, the
  padding and the digits were assembled in a stack array and appended in a single
  `xstr_append()`. Now the zeros are appended first and the digits second, so
  `{0x:60}` performs two appends instead of one. This is what makes an unbounded
  width safe.
* **The integer cases regress by 2–5%** even though the new code does strictly less
  copying. The cause was not isolated further (`perf` is not permitted on this
  machine); the added branches in `append_int()`/`append_uint()` and code layout are
  the likely candidates. In absolute terms this is about 1 ns per placeholder.

### 4. `xstr_append()` throughput

Appending 64 MiB in 1 KiB chunks:

| version | throughput |
| --- | ---: |
| before | 1784 MB/s |
| after | 1870 MB/s |

Unchanged within noise — the padding fix moves work into `xstr_append()` but does not
slow the primitive down.

## Caveats

* **Single machine, single microbenchmark.** These numbers say nothing about
  application-level performance; profile your own workload.
* **Absolute values are not stable across sessions.** The same `before` build measured
  25.09 ns/placeholder in one collection and 28.47 in another (~13% drift), with the
  `powersave` governor and a hybrid CPU. Compare ratios measured in the same session.
* **The baseline is not an API-equivalent comparison.** `snprintf` needs a
  caller-supplied buffer and returns a length; `xformat` takes a growable `xstr`,
  dispatches on type, and resets via `xstr_clean()`, whose cost is included. Both sides
  perform the same number of formatting operations and produce identical bytes, which
  is as close as the two APIs get.
* **`hex_pad60` measures padding, not conversion.** 60 of the 61 output characters per
  placeholder are padding, which is why this case is dominated by the append pattern.

## Reproducing

These numbers come from a small self-contained harness: one C file that links against
the library sources plus a runner that alternates the two builds, pins the CPU and
aggregates the medians. The harness formats 100 placeholders per call, verifies
byte-equality against the `snprintf` control before timing anything, and prints
`case,metric,value` CSV rows.

```bash
git archive 51f467f | tar -x -C old     # before
git archive faecf85 | tar -x -C new     # after
for v in old new; do
    gcc -std=c11 -O2 -D_POSIX_C_SOURCE=200809L -I$v/include $v/src/*.c bench.c -o $v/bench
    taskset -c 2 ./$v/bench
done
```
