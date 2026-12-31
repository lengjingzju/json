# LJSON

![License](https://img.shields.io/badge/license-MIT-brightgreen.svg) ![Language](https://img.shields.io/badge/language-C99%20%2F%20C11-blue.svg) ![Version](https://img.shields.io/badge/version-v5.1.0-orange.svg) ![Dependencies](https://img.shields.io/badge/dependencies-0-success.svg) ![SIMD](https://img.shields.io/badge/SIMD-not%20required-brightgreen.svg) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows%20%7C%20RTOS-lightgrey.svg) ![Modes](https://img.shields.io/badge/parse%20modes-8-blueviolet.svg) ![Print](https://img.shields.io/badge/RAW%20printing-blueviolet.svg)

[中文版](./README_zh-cn.md)

> **LJSON in One Sentence**
>
> **LJSON is one library, two engines, two DOMs, with SAX and true streaming: a fully JSON5-compliant all-round JSON engine and one of the fastest bidirectional number↔string conversion engines available; the 32-byte editable DOM and the 8-byte coordinate-index DOM (RAW) each do their own job.**
>
> It is written in **pure C99**, has **zero third-party dependencies**, and **depends on no CPU-specific features (no SIMD, no inline assembly)**. In RAW mode it uses **nodes half the size of yyjson's** and pushes parsing and formatted printing to **an almost across-the-board win over yyjson's memory-pool mode**: zero-allocation loops, true streaming over GB-scale files, and a maintainable pure-C structure all at once. All of the performance comes from **algorithms, data structures, and engineering trade-offs**, not from squeezing a particular instruction set.

> **Why LJSON: Ten Things to Read First**

| # | Selling point | What LJSON does | What it means for you |
|:--:|------|------|------|
| 1 | **Pure C99, zero dependencies** | Only standard headers such as `<string.h>` / `<stdlib.h>` / `<stdio.h>`; two files `jnum.c` and `json.c` are enough to build | Works on embedded, RTOS, bare metal, cross-compilation; builds very fast |
| 2 | **No CPU-feature dependency** | No SIMD, no inline assembly; every compiler intrinsic used (`__builtin_clzll`, `_umul128`, `__int128`) has a portable C fallback | Change architecture without changing code; consistent on ARM/x86/RISC-V/MIPS |
| 3 | **8-byte coordinate DOM, nodes half the size of yyjson's** | `rjson_object` in RAW mode = 8 bytes (`yyjson_val` is 16 bytes), the tape has the same item count as yyjson vals, so fewer bytes are written | For the same data the tape is a few dozen times smaller than the input; twitter needs only about 213 KB, while yyjson's pool reserves about 12× the input by its official formula (7.2 MB) |
| 4 | **RAW mode almost across-the-board beats yyjson's memory pool** | On the twitter / citm_catalog / canada samples, RAW parsing and formatted printing beat yyjson's strongest `insitu_pool` across the board, leading by 2~3× on float-heavy samples | The extreme read-only path is no longer someone else's specialty, and LJSON stays editable, truly streaming, and standard C strings |
| 5 | **8 parse modes** | Classic DOM / memory-pool DOM / reuse DOM / file-stream DOM / file-stream + memory-pool DOM / SAX / SAX file-stream / **RAW coordinate-index DOM** | Small messages, large files, read-only scans, editable trees, coordinate indexes — each has an optimal answer |
| 6 | **5 print paths with true streaming** | DOM→string/file, SAX→string/file, RAW→string (format/unformat); parse while reading, write while printing | A 1 GB JSON can be reformatted with KB-level memory; RAW printing computes the capacity once per round, then it is all memcpy |
| 7 | **Editable and zero-copy at once** | Reuse mode (mode 3) reuses the original string in place and is **natively editable** (yyjson needs an extra conversion); RAW is **semi-editable**, changing values without touching the hierarchy | For "fast but also mutable" workloads, LJSON is one of the few viable answers |
| 8 | **Zero heap allocation** | After the first allocation, the library performs **no heap allocation at all** during the parse/print loop | High-frequency message handling with no fragmentation, no allocation jitter, predictable latency |
| 9 | **In-house ldouble numeric engine** | float→string takes about **0.25%~10%** of `snprintf`; string→number is **2~19× faster** than `strtod` | Float-heavy JSON (geospatial, time series) gains an order of magnitude in print performance |
| 10 | **Engineering maintainability** | Clear structure, **bilingual Chinese/English comments** on every API; API style modeled on cJSON | Readable, modifiable, extensible — not a black box you can only admire |

In one sentence: **you can pick a near-optimal path in any scenario, while still beating yyjson's memory-pool mode — famous for extreme performance — on the most extreme read-only coordinate path.**

![json performance comparison chart](./image/json_cmp_chart.png)

![json performance comparison table](./image/json_cmp_table.png)

---

- [1. Project Positioning](#1-project-positioning)
  - [1.1 Dual-Mode Engine: One Library, Two Engines and Two DOMs](#11-dual-mode-engine-one-library-two-engines-and-two-doms)
  - [1.2 What "General-Purpose and Fastest" Means](#12-what-general-purpose-and-fastest-means)
  - [1.3 Version and Compatibility](#13-version-and-compatibility)
- [2. Key Features](#2-key-features)
  - [2.1 JSON Engine Features](#21-json-engine-features)
  - [2.2 Numeric Engine (LDOUBLE) Features](#22-numeric-engine-ldouble-features)
  - [2.3 Supported Data Types](#23-supported-data-types)
- [3. Architecture: 8 Parse Modes × 5 Print Modes Matrix](#3-architecture-8-parse-modes--5-print-modes-matrix)
  - [3.1 Eight Parse Modes](#31-eight-parse-modes)
  - [3.2 Five Print Modes](#32-five-print-modes)
  - [3.3 Mode Selection Guide](#33-mode-selection-guide)
  - [3.4 Mode Combination Matrix](#34-mode-combination-matrix)
- [4. Quick Start](#4-quick-start)
  - [4.1 Where to Find the API Documentation](#41-where-to-find-the-api-documentation)
  - [4.2 Recommended: The Zero-Heap-Allocation Mode](#42-recommended-the-zero-heap-allocation-mode)
  - [4.3 Minimal Example: Parse → Read → Print](#43-minimal-example-parse--read--print)
  - [4.4 RAW Minimal Example: Parse → Read → Print](#44-raw-minimal-example-parse--read--print)
  - [4.5 Memory-Pool Mode and Reuse Mode](#45-memory-pool-mode-and-reuse-mode)
  - [4.6 RAW Reuse and Access Acceleration](#46-raw-reuse-and-access-acceleration)
  - [4.7 Two Ways to Speed Up Message Parsing](#47-two-ways-to-speed-up-message-parsing)
  - [4.8 Editing: Add / Modify / Delete](#48-editing-add--modify--delete)
  - [4.9 RAW Semi-Editable Interfaces](#49-raw-semi-editable-interfaces)
  - [4.10 SAX Parsing: Callback Driven](#410-sax-parsing-callback-driven)
  - [4.11 SAX Printing: Output Directly Without a DOM](#411-sax-printing-output-directly-without-a-dom)
  - [4.12 Streaming File Parsing and Printing](#412-streaming-file-parsing-and-printing)
  - [4.13 Using the Numeric Engine Standalone](#413-using-the-numeric-engine-standalone)
  - [4.14 The Binary Extension Type](#414-the-binary-extension-type)
- [5. Building and Running](#5-building-and-running)
  - [5.1 How to Build and Install](#51-how-to-build-and-install)
  - [5.2 Compile-Time Switches](#52-compile-time-switches)
  - [5.3 How to Run](#53-how-to-run)
  - [5.4 Debugging](#54-debugging)
  - [5.5 Parse Configuration](#55-parse-configuration)
- [6. Performance Benchmarks](#6-performance-benchmarks)
  - [6.1 Test Notes and Environment](#61-test-notes-and-environment)
  - [6.2 Intel i7-1260P (v5.1.0)](#62-intel-i7-1260p-v510)
  - [6.3 ARM Cortex-A53 (historical data, v3 era)](#63-arm-cortex-a53-historical-data-v3-era)
  - [6.4 Intel i7-10700 (historical data, v3 era)](#64-intel-i7-10700-historical-data-v3-era)
  - [6.5 Numeric Conversion Performance](#65-numeric-conversion-performance)
- [7. Why LJSON Is So Fast: A Code-Level Deep Dive](#7-why-ljson-is-so-fast-a-code-level-deep-dive)
  - [7.1 Methodology: Measure → Analyze → Optimize → Verify](#71-methodology-measure--analyze--optimize--verify)
  - [7.2 The Optimization Hierarchy: Where the Gains Come From](#72-the-optimization-hierarchy-where-the-gains-come-from)
  - [7.3 Amdahl's Law: Why Pick the Right Path First](#73-amdahls-law-why-pick-the-right-path-first)
  - [7.4 Algorithms and Frameworks: Mode Matrix and Coordinate-Index Tape](#74-algorithms-and-frameworks-mode-matrix-and-coordinate-index-tape)
  - [7.5 Hot/Cold Splitting and Two-Stage String Parsing](#75-hotcold-splitting-and-two-stage-string-parsing)
  - [7.6 Local Variables and Register Residency](#76-local-variables-and-register-residency)
  - [7.7 Scenario Tuning: Probability Layering of Whitespace and Separators](#77-scenario-tuning-probability-layering-of-whitespace-and-separators)
  - [7.8 Data Decorrelation: Independent Index Unrolling](#78-data-decorrelation-independent-index-unrolling)
  - [7.9 Print Hot Path: Local cur + SYNC Macros + 64 Extra Bytes](#79-print-hot-path-local-cur--sync-macros--64-extra-bytes)
  - [7.10 Data Structures: The 32-Byte json_object and the 8-Byte rjson_object](#710-data-structures-the-32-byte-json_object-and-the-8-byte-rjson_object)
  - [7.11 Linked List Design: A Singly Circular List with O(1) Append](#711-linked-list-design-a-singly-circular-list-with-o1-append)
  - [7.12 Memory Reuse: Bump Pool, Print Buffer and Zero-Allocation Loops](#712-memory-reuse-bump-pool-print-buffer-and-zero-allocation-loops)
  - [7.13 Zero Copy and Coordinates That Do Not Modify the Original String](#713-zero-copy-and-coordinates-that-do-not-modify-the-original-string)
  - [7.14 Trading Space for Time: Lookup Tables, Recorded Information and Access Acceleration](#714-trading-space-for-time-lookup-tables-recorded-information-and-access-acceleration)
  - [7.15 Fast Integer Division: Turn Division into Multiplication](#715-fast-integer-division-turn-division-into-multiplication)
  - [7.16 Bulk Operations and Portable Fallbacks](#716-bulk-operations-and-portable-fallbacks)
  - [7.17 Branch Prediction, Compile-Time Configuration and Loop Unrolling](#717-branch-prediction-compile-time-configuration-and-loop-unrolling)
  - [7.18 True Streaming: Folding I/O into the Parse/Print Pipeline](#718-true-streaming-folding-io-into-the-parseprint-pipeline)
  - [7.19 Trading Precision for Speed: The ldouble Compromise](#719-trading-precision-for-speed-the-ldouble-compromise)
  - [7.20 The Complete Optimization Checklist](#720-the-complete-optimization-checklist)
- [8. Head-to-Head: LJSON vs yyjson / RapidJSON / cJSON](#8-head-to-head-ljson-vs-yyjson--rapidjson--cjson)
  - [8.1 At a Glance](#81-at-a-glance)
  - [8.2 vs cJSON](#82-vs-cjson)
  - [8.3 vs RapidJSON](#83-vs-rapidjson)
  - [8.4 vs yyjson](#84-vs-yyjson)
  - [8.5 Decision Tree: Which One Should I Pick?](#85-decision-tree-which-one-should-i-pick)
- [9. FAQ](#9-faq)
- [10. References and License](#10-references-and-license)

---

## 1. Project Positioning

### 1.1 Dual-Mode Engine: One Library, Two Engines and Two DOMs

LJSON ships two engines in one repository. They can be used independently or work together deeply:

| Engine | Source | Header | Responsibility | Usable standalone |
|------|------|--------|------|:------------:|
| **JSON engine** | `json.c` | `json.h` | Parsing and generating JSON5 text: DOM / SAX / RAW paradigms, true streaming file I/O, memory pool, in-place reuse, zero-heap allocation, `json_items` / `rjson_items` access acceleration | ✅ |
| **Numeric engine (jnum)** | `jnum.c` | `jnum.h` | Bidirectional high-speed number ↔ string conversion: integers / long integers / hex / double, with the in-house **ldouble** algorithm | ✅ just compile `jnum.c` |

The JSON engine has two internal DOM representations:

| DOM | Node | Positioning | Data model |
|-----|------|------|----------|
| **Editable DOM** | `json_object`, 32 bytes | General-purpose, add/modify/delete/query, linked-list tree | Values stored in place, strings are standard C strings |
| **Coordinate-index DOM (RAW)** | `rjson_object`, 8 bytes | Fastest parse/print, semi-editable, zero-copy | A contiguous tape array + `(offset, value)` coordinates into the original character sequence |

**How the two work together**: every number printed as JSON goes through a "number → string" conversion. LJSON does not call `sprintf`; the print path calls its own `jnum_dtoa` directly. RAW mode prints the binary extension header `<len:data>` with `jnum_itoa`. That single decision is the direct reason print performance on float-heavy data (such as `canada.json`) beats cJSON by an order of magnitude.

### 1.2 What "General-Purpose and Fastest" Means

LJSON is positioned as a **general-purpose JSON library**, not a benchmark-specialized one. Its objective function balances five variables at once:

```
performance  +  memory footprint  +  editability  +  streaming  +  maintainability
```

This explains how it differs from the "extremist" libraries:

* **Extremists** (e.g. yyjson's read-only mode): push one point to the extreme, at the cost of **giving up streaming, giving up in-place editability, giving up standard C strings, giving up code readability**, and reserving a pool of about 12× the input.
* **LJSON**: provides a complete mode matrix so every scenario can match a near-optimal path; RAW mode uses **smaller nodes, less memory, and the same pure-C style** to win on that extreme path, without sacrificing any of the above.

Its architectural philosophy in one sentence:

> **There is no absolutely optimal mode, only the most suitable mode.**
> Rather than compromise by forcing every scenario into a single implementation, hand the choice to the user — but make sure every choice is still fast.

### 1.3 Version and Compatibility

* Current version: **v5.1.0** (`JSON_VERSION` = `0x050100`)
* Born: **October 2019**
* **Important compatibility note**: on 64-bit systems, starting from **v5.0.0**, the editable JSON object was shrunk from **40 bytes** to **32 bytes**, improving parse speed by **5%~10%**, and is **not compatible with v3.x.x**. When upgrading from v3 to v5, update your calling code accordingly. v5.1.0 adds RAW mode, controlled by `JSON_RAW_APIS_SUPPORT`, enabled by default.

---

## 2. Key Features

### 2.1 JSON Engine Features

**① RAW mode almost across-the-board beats yyjson's memory pool**

On three samples — `1000xtwitter.json` (602 MB), `1000xcitm_catalog.json` (1647 MB), `100xcanada.json` (215 MB) — and on 1000 repeated parse/print rounds of the three original files:

* RAW parse speed is **2.055~3.528 GB/s** (huge files) and **2.511~4.458 GB/s** (repeated runs), ahead of yyjson's strongest `insitu_pool` across the board: repeated parse twitter +4%, citm +17%, canada **+92%**; on huge files canada **95%**, twitter **50%**, citm **2.4×** faster.
* RAW formatted printing leads on all three samples, about **3.5×** on float-heavy canada; compact printing is **2.8~4.2×** faster on canada and **13~38%** on twitter, with only about **4%** slowdown on citm's 1000 repeated runs (already about **4% ahead** in the huge-file comparison).
* RAW nodes are **8 bytes**, half of yyjson's `yyjson_val` (16 bytes); the twitter tape is about 213 KB, while yyjson's pool reserves about 7.2 MB by the official `yyjson_read_max_memory_usage`. On the 1.7 GB huge file, yyjson's pool mode is missing because `malloc pool` failed, while LJSON RAW and all other modes completed.

Full data and analysis are in [6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files), [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files), and [8. Head-to-Head](#8-head-to-head-ljson-vs-yyjson--rapidjson--cjson).

**② Full JSON5 support (off by default for speed, enable on demand)**

Supports hex numbers, comments, trailing commas, single-quoted/unquoted keys, special characters inside strings, `NaN`/`Infinity`, and other modern JSON features.

> ⚠️ **Important**: some JSON5 features significantly affect the parse hot path, so they are **off by default** (speed first). Set the corresponding macro to 1 in `json.c` and rebuild when you need them; see [5.5 Parse Configuration](#55-parse-configuration).
> Among them, `JSON_PARSE_SKIP_COMMENT` (comments) and `JSON_PARSE_SPECIAL_QUOTES` (single-quoted/unquoted keys) are **off by default and have the largest speed impact**.

**③ True streaming file handling**

* Parsing: **parse while reading the file**, not "read it all, then parse"
* Printing: **write the file while printing**, not "print it all, then write"
* SAX + file streaming brings memory down to **constant level**: even a 1 GB JSON file can be reformatted with KB-level memory

**④ Multi-level memory management**

| Level | Approach | Benefit |
|------|------|------|
| Classic allocation | `malloc` / `free` per node | General-purpose, individually freeable |
| Memory pool | Large-block bump allocation | No fragmentation, near-zero allocation cost |
| In-place string reuse | Use the original buffer directly as storage for keys and strings | Zero copy, saves one memcpy and one malloc |
| Coordinate tape reuse | `rjson_dom_t`'s `size/ptr/offset` and `mems` are kept for reuse | 0 heap allocations per round, no page-table churn |
| Zero-allocation loop | Keep reusing after the first allocation | Zero `malloc` inside the library during the loop, predictable latency |

**⑤ Memory reuse (three meanings)**

1. **The original data is used directly as the storage for keys and strings** (in-place reuse)
2. **The same block of memory is reused across many parses and prints**, with no heap allocation inside the library
3. **RAW edited values are appended to `mems[1]`**; the original character sequence stays read-only, so editing and parsing share one single buffer

Repeatedly allocating/freeing large blocks causes page-table and TLB churn; keeping the same block in the loop yields a measured **40%~60%** throughput gain in high-frequency parse/print loops.

**⑥ Extended data types**

Besides standard JSON types: long integers (64-bit), hex numbers, the **binary data extension (format `<len:data>`)**, and RAW-specific `JSON_RNUM` / `JSON_KEY`.

**⑦ Compact objects**

The editable DOM's `json_object` is **32 bytes** (since v5.0.0), while RAW's `rjson_object` is only **8 bytes** (since v5.1.0): one `uint32_t keyval` (shift/mask storage for type/provided/escaped/value) + one `uint32_t offset`. See [7.10 Data Structures](#710-data-structures-the-32-byte-json_object-and-the-8-byte-rjson_object).

**⑧ Developer friendly**

* API modeled on [cJSON](https://github.com/DaveGamble/cJSON), so migration cost is minimal
* Pure C, no third-party library dependencies
* Supports gcc / clang / MSVC and other compilers, x86 / ARM / RISC-V and other architectures
* Every API has **bilingual Chinese/English comments**; the RAW section explicitly documents the "escaped string / trailing 0" convention
* C11 `_Generic` generic interfaces + C++ overloads, one API for every type

### 2.2 Numeric Engine (LDOUBLE) Features

**String → number (atod)**

* In the v5.0.6 benchmark's individual cases it is **2~19× faster** than the standard library's `strtod` (group means **4~18×**)

**Number → string (dtoa)**

* Takes about **0.25%~10%** of `snprintf`, **10~390×** faster in individual cases; group means **12~59×** on Linux, **20~268×** on Windows
* **17-digit precision**, and **always outputs the shortest exact representation**
* Every group mean from A~J beats **grisu2** (**1.4~4.1×**, best individual case **16.7×**); a few Linux individual cases are slightly slower
* Every group mean from A~J beats **dragonbox** (**1.2~1.7×**, best individual case **3.1×**); a few individual cases are slightly slower

> Note: LDOUBLE pursues the **shortest representation** rather than mechanical round-to-even at boundaries for the sake of speed, so it does not fully conform to IEEE-754's strict round-trip convention. If your scenario needs standard library behavior, compile with `-DJSON_DTOA_ALGORITHM=1` to switch back to `sprintf`.

> Full group data and the six subplots are in [6.5 Numeric Conversion Performance](#65-numeric-conversion-performance).

### 2.3 Supported Data Types

`json_type_t` defined in `json.h`:

| Type | Meaning | Value member | Note |
|------|------|--------------|------|
| `JSON_NULL` | null | — | No value member |
| `JSON_BOOL` | true / false | `vnum.vbool` | |
| `JSON_INT` | 32-bit signed integer | `vnum.vint` | |
| `JSON_HEX` | 32-bit unsigned hex | `vnum.vhex` | Extension, printed with `0x` prefix |
| `JSON_LINT` | 64-bit signed long integer | `vnum.vlint` | Extension |
| `JSON_LHEX` | 64-bit unsigned long hex | `vnum.vlhex` | Extension, printed with `0x` prefix |
| `JSON_DOUBLE` | double-precision float | `vnum.vdbl` | Converted by the ldouble algorithm |
| `JSON_STRING` | string | `vstr` + `istr` | With length and escape flag |
| `JSON_BINARY` | binary data | `vbin` + `istr` | Extension, format `<len:data>` |
| `JSON_ARRAY` | array | `value.head` | List head |
| `JSON_OBJECT` | object | `value.head` | List head |

On the numeric engine side, `jnum_type_t` in `jnum.h` corresponds one-to-one (`JNUM_NULL` / `JNUM_BOOL` / `JNUM_INT` / `JNUM_HEX` / `JNUM_LINT` / `JNUM_LHEX` / `JNUM_DOUBLE`).

---

## 3. Architecture: 8 Parse Modes × 5 Print Modes Matrix

LJSON's core design is the **mode matrix**: three paradigms — editable DOM, SAX, RAW — with 8 parse modes, and printing combined by "output target × formatted or not". Understand this matrix and you understand all of LJSON.

### 3.1 Eight Parse Modes

| Mode | Name | Core API | Memory behavior | Editable | Typical scenario |
|:----:|------|----------|----------|:------:|----------|
| **1** | DOM classic mode | `json_parse_str` | `malloc`/`free`, per-node allocation | ✅ | General, small JSON, free add/remove of nodes |
| **2** | DOM memory-pool mode | `json_fast_parse_str` | Large-block pool bump allocation, no fragmentation | ✅ | Medium/large JSON, low allocation overhead |
| **3** | **DOM reuse mode** ⭐ | `json_reuse_parse_str` | Pool + **in-place reuse** of strings (zero copy) | ✅ | **High-frequency parsing, message bus, fast and mutable** |
| **4** | DOM file-stream mode | `json_parse_file` | Parse while reading, `malloc` allocation | ✅ | Large files, avoid one-shot reads |
| **5** | DOM file-stream + pool | `json_fast_parse_file` | Parse while reading + pool | ✅ | Large files + low allocation overhead |
| **6** | SAX mode | `json_sax_parse_str` | Callback driven, no complete tree | — | Extraction/conversion only, memory sensitive |
| **7** | **SAX file-stream mode** ⭐ | `json_sax_parse_file` | Parse while reading + callbacks | — | **Constant-level memory for GB-scale files** |
| **8** | **RAW coordinate-index DOM** ⭐ | `rjson_parse_str` / `rjson_parse_common` | 8-byte tape + coordinates into the original character sequence, zero copy, zero-heap reuse | Semi-editable | **Fastest parse / forwarding, random coordinate access, read-only scanning** |

**The eight modes differ by only four orthogonal switches**

Don't be intimidated by eight modes: the first seven differ only by three orthogonal switches, and mode 8 adds one more dimension, "DOM representation":

```
┌─ Build a DOM tree? ─── DOM (1/2/3/4/5)        vs SAX (6/7)
├─ Where does memory come from? ─ malloc (1/4)  vs memory pool (2/3/5)
└─ Where is data read from? ──── in-memory string (1/2/3/6) vs file stream (4/5/7)

┌─ DOM representation ── editable linked tree (1/2/3/4/5) vs coordinate tape (8) vs no tree (6/7)
├─ Where does memory come from? ─ malloc (1/4) vs pool (2/3/5) vs tape reuse (8)
├─ Where do strings come from? ─ copy (1/2/4/5) vs in-place reuse (3) vs read-only coordinates (8)
└─ Where is data read from? ──── in-memory string (1/2/3/6/8) vs file stream (4/5/7)
```

* **DOM vs SAX**: DOM builds the whole JSON tree, freely add/delete/modify/query; SAX only hands you events in callbacks, no tree, constant memory, but you never get "the whole tree".
* **malloc vs memory pool**: the pool allocates one large block and then bump-allocates internally (just move a pointer), so **a single node cannot be freed**, but everything can be freed at once.
* **String vs file stream**: file stream is **true streaming** — parse while reading, no need to load the whole file first.
* **Linked tree vs coordinate tape**: the linked tree is 32-byte nodes + pointers, easy to restructure; the tape is a contiguous array of 8-byte items, good for sequential scanning and random access by offset, cache friendly, allocated once and reused.
* **malloc vs pool vs tape reuse**: the pool bump-allocates after one large allocation; the tape keeps even `size`/`ptr`, and re-parsing only clears `offset`, so there are **no heap allocations at all** during the loop.

**Why is mode 3 (reuse mode) special?**

It is the only mode that does all three things at once:

1. Uses a memory pool (near-zero allocation cost)
2. **Reuses the original buffer in place** for strings (zero copy, saves one memcpy + one malloc)
3. **Stays editable** (yyjson's reuse mode is read-only; editing requires an extra conversion, doubling memory)

The cost: **the original buffer is modified in place** and cannot be freed while the json is in use. That is why it is the first choice for high-frequency message handling. With mode 8 available, workloads that do not restructure the tree are better off with RAW, but "fast and still needs structural changes" remains mode 3's home turf.

**Why is mode 8 (RAW) special?**

1. `rjson_parse_common` builds only a **coordinate system**: each tape item records the type, length/flags, and an `offset` into the original character sequence; **the original string is not modified**.
2. Container items write no extra end item: `value` stores the number of direct children, `offset` stores the container's end index in the tape; printing closes at `dom_cnt == parent_end`.
3. Strings store the **escaped character sequence**, so printing is just `"` + `memcpy` slice + `"`, with no per-character escaping.
4. Numbers are not parsed into binary values; the original slice is kept (the length in `JSON_RNUM`) and `rjson_get_number_value` parses it on demand; `nan`/`inf`/`-inf` stay in `value` via `jnum_flag`.
5. Semi-editable: `rjson_set_string_value` / `rjson_set_binary_value` / `rjson_set_number_value` / `rjson_set_key` append the escaped new value to `mems[1]` and set `provided=1`, so **values can change, but nodes cannot be added/removed and the container hierarchy cannot change**.

### 3.2 Five Print Modes

**The five print modes**

- DOM from the json structure tree to a string
- DOM from the json structure tree streamed to a file (write while printing)
- SAX directly from data to a string
- SAX directly from data streamed to a file (write while printing)
- DOM from the raw tape structure tree to a string

An overview of the five print paths (generic interface / specialized interface / output target):

| Print path | Generic interface | Specialized interface | Output target |
|----------|----------|----------|----------|
| DOM → string | `json_print_common` | `json_print_format` / `json_print_unformat` | string |
| DOM → file (true streaming) | `json_print_common` | `json_fprint_format` / `json_fprint_unformat` | file |
| SAX → string | `json_sax_print_start` + `json_sax_print_value` + `json_sax_print_finish` | `json_sax_print_format_start` / `json_sax_print_unformat_start` | string |
| SAX → file (true streaming) | same as above | `json_sax_fprint_format_start` / `json_sax_fprint_unformat_start` | file |
| **RAW → string** | **`rjson_print_common`** | **`rjson_print_format` / `rjson_print_unformat`** | string |

`json_print_choice_t` uses `format_flag`, `path`, `item_total`, and `ptr` to pick the path once; the four start functions are syntactic sugar.

**The generic DOM print interface is `json_print_common(json, json_print_choice_t *choice);` — the 4 specialized interfaces are:**

| Mode | DOM print API | Description |
|:----:|--------------|------|
| DOM → string (formatted) | `json_print_format(json, item_total, &len, ptr)` | Standard serialization |
| DOM → string (compact) | `json_print_unformat(json, item_total, &len, ptr)` | Compact output |
| DOM → file (formatted, **true streaming**) | `json_fprint_format(json, item_total, path, ptr)` | Write while printing |
| DOM → file (compact, **true streaming**) | `json_fprint_unformat(json, item_total, path, ptr)` | Write while printing |

**The three common SAX print calls (shared by all SAX print modes)**

| Stage | API | Purpose |
|------|-----|------|
| Start | `json_sax_print_start(json_print_choice_t *choice)` | Generic start; `choice` decides "string or file, formatted or compact" |
| Output | `json_sax_print_value(hd, type, jkey, value)` | Generic output; values of all types go through it |
| Finish | `json_sax_print_finish(hd, length, ptr)` | Wrap up, return the string (string output) or flush the buffer (file output) |

**The four specialized SAX start functions**

All 4 start functions below are syntactic sugar for `json_sax_print_start`, just pre-filling `format_flag` and `path` in `choice`:

| Mode | start API | Equivalent to |
|:----:|-----------|--------|
| 1 | `json_sax_print_format_start(item_total, ptr)` | `choice.format_flag = true;  choice.path = NULL;` |
| 2 | `json_sax_print_unformat_start(item_total, ptr)` | `choice.format_flag = false; choice.path = NULL;` |
| 3 | `json_sax_fprint_format_start(item_total, path, ptr)` | `choice.format_flag = true;  choice.path = path;` |
| 4 | `json_sax_fprint_unformat_start(item_total, path, ptr)` | `choice.format_flag = false; choice.path = path;` |

> `ptr` (`json_print_ptr_t`) is for **reusing the print buffer**: once passed, the result keeps reusing `ptr->p`, and a single `json_memory_free(ptr->p)` at the end releases it.

**The fifth: DOM from the raw tape structure tree to a string**

The generic interface is `rjson_print_common(rjson_dom_t *dom, json_print_choice_t *choice)`, with two specialized interfaces:

| Mode | RAW print API | Description |
|:----:|--------------|------|
| RAW → string (formatted) | `rjson_print_format(dom, &len, ptr)` | Formatted output in tape order, with indentation |
| RAW → string (compact) | `rjson_print_unformat(dom, &len, ptr)` | Compact output in tape order |

`rjson_print_common` follows `choice->format_flag` into two independent tape traversals, `_rjson_print_format` / `_rjson_print_unformat`; `path` must be empty (RAW only prints to a string), `item_total` comes automatically from `dom->offset`, and `ptr` is likewise for reusing the print buffer.

### 3.3 Mode Selection Guide

**The conclusion first:**

> **Parsing: mode 8 (RAW) for the extreme, mode 3 (reuse) when you need to restructure the tree.**
> **Printing: SAX direct printing when the data already lives in your business structures; `rjson_print_*` when you already have a RAW tape.**

Mode 8 is LJSON's fastest parse path in both the huge-file and repeated-parse measurements, and is **zero-copy + zero-heap-allocation**; mode 3 is the only mode with "pool + in-place reuse + natively editable" at once, at the cost of modifying the original buffer in place and not freeing it during use.

Fall back to other modes only in these cases:

| Case | Use instead |
|------|------|
| Must add/remove nodes, hold parts of the subtree long-term | Mode 1 / 3 (editable DOM) |
| Must leave the original buffer untouched | Mode 2 / 8 (string copy or read-only coordinates) |
| Data comes from a huge file and you don't want a one-shot read | Mode 5 (want DOM) or mode 7 (no DOM) |
| Only need a few fields from a huge file | Mode 7 (SAX callbacks) |
| Repeated lookups by key, random access by array index | Mode 8's `rjson_get_items` / `rjson_get_array_item` |

**Why is SAX direct printing the default?**

Because **a DOM is an intermediate product**. If your data already lives in your own structures (business objects, arrays, query results), then "build a DOM first, then print from the DOM" is two entirely redundant conversions:

```
❌ your data → build DOM (N mallocs + list linking) → traverse DOM to print → delete DOM
✅ your data → SAX print (write straight into the buffer)
```

SAX printing removes the construction and destruction of the whole DOM tree, and measured print throughput reaches the **8 GB/s class** (see [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files)).

Build a DOM before printing only in these cases:

| Case | Use instead |
|------|------|
| The data is already JSON and you want to "read, tweak, output" | DOM parse + DOM print |
| Need random access by key, many edits, repeated printing | DOM parse + DOM print |
| Need to reformat an existing JSON file | Mode 5/7 streaming, or `json_fprint_format` |
| The data is already JSON, read-only forwarding or value edits | Mode 8 parse + `rjson_print_*` |

**Recommended combination 1: mode 3 parse + SAX print + zero heap allocation**

LJSON's classic answer for "high-frequency message send/receive", featuring:

* Parsing reuses the memory pool `mem`, printing reuses `json_print_ptr_t`'s `p`
* **Zero heap allocation inside the library** during the loop
* Access accelerated with `json_get_items`, with `json_items_t` reused as well

**Strongly recommended combination: mode 8 parse + RAW print + zero heap allocation**

This is LJSON's standard answer for "high-frequency message send/receive and forwarding"; full code in [4.2 Recommended: The Zero-Heap-Allocation Mode](#42-recommended-the-zero-heap-allocation-mode): both `rjson_dom_t` and `json_print_ptr_t` are initialized once, with **zero heap allocation inside the library** during the loop.

### 3.4 Mode Combination Matrix

| Scenario | Parse | Print | Memory profile |
|------|:----:|:----:|----------|
| Small messages, high-frequency send/receive / forwarding (recommended) | 8 | `rjson_print_unformat` | Zero heap allocation, tape on the order of 213 KB |
| Small messages, high-frequency send/receive (tree edits) | 3 | SAX→string | Zero heap allocation, constant memory |
| Small messages, high-frequency send/receive (write to file) | 3 | SAX→file | Zero heap allocation + true streaming write |
| Regular business JSON | 1 or 2 | DOM→string | One-shot, simple |
| Huge file reformatting (want DOM) | 5 | DOM→file | Streaming read + streaming write |
| Huge file reformatting (no DOM) | 7 | SAX→file | **Constant-level memory** |
| Extract fields from a huge file | 7 | Custom (handle in callbacks) | **Constant-level memory** |
| Generate a huge JSON | — | SAX→file | Generate while writing |
| JSON to JSON (filter/rewrite) | 7 or 8 | SAX→file / `rjson_print_*` | Parsing and printing in one pipeline |

> Mode 7 in `json_test.c` is implemented as "SAX printing directly inside SAX parse callbacks"; on the 1.7 GB `citm_catalog.json` it completes "read → parse → format → write" with **constant-level memory**.

---

## 4. Quick Start

### 4.1 Where to Find the API Documentation

**The complete, authoritative API documentation lives in the two headers — [json.h](./json.h) and [jnum.h](./jnum.h) — with bilingual Chinese/English comments on every interface** (parameter meaning, return value, notes, usage advice). Read them directly; there is no need to look for another document.

Memorize these naming rules and you will barely need to check the docs:

| Prefix / suffix | Meaning | Example |
|-------------|------|------|
| `json_` | Classic interface (malloc allocation) | `json_create_int` |
| `pjson_` | Memory-pool interface (one extra `json_mem_t *mem` parameter) | `pjson_create_int` |
| `json_create_xxx` | Create an object of a specified type | `json_create_double` |
| `json_create_unit(s)` | C11 `_Generic` version, no need to remember type suffixes | `json_create_unit(3.14)` |
| `json_add_xxx_to_array/object` | Add a value of a specified type | `json_add_string_to_object` |
| `json_get_xxx_value` | Get a value of a specified type | `json_get_lint_value` |
| `json_sax_print_xxx` | SAX print one value | `json_sax_print_double` |
| `json_fprint_xxx` | Print to a file (true streaming) | `json_fprint_format` |
| `json_sax_fprint_xxx_start` | SAX print to a file (true streaming) | `json_sax_fprint_format_start` |

The runnable example set is in [json_test.c](./json_test.c): how to call all 8 parse modes, the complete SAX print flow, and the repeated parse/print pattern of reuse mode are all there.

**The easiest pitfalls to step into**

| Watch out | Explanation |
|------|------|
| Parse interfaces take `char *`, not `const char *` | Reuse mode modifies the buffer in place (others do not), so you cannot pass a string literal |
| In memory-pool mode you cannot `json_del_object` one by one | Only `pjson_memory_free(&mem)` frees everything at once |
| In reuse mode the original buffer cannot be freed while in use | Strings point directly into the original buffer |
| `json_string_t`'s `info` must be filled | Use `json_string_info_update()` to fill `len` / `escaped` automatically |
| The print buffer can be reused | Pass `json_print_ptr_t *ptr` and free `ptr->p` only once at the end |
| `jnum_xxx` buffers need at least 27 bytes | Clearly stated in the header comments |
| Every nesting level needs its own `json_items_t` | They cannot be shared |

---

The RAW section's API documentation is likewise in [json.h](./json.h), prefixed with `rjson_`, with bilingual Chinese/English comments on every interface. The section header states the convention uniformly: **except for `rjson_set_tape_string`, whose parameter is the pre-escape string, all string parameters and results are escaped character sequences**; character sequences in `mems[0]` may have no trailing 0, while every edited string in `mems[1]` ends with a null character; interfaces that need to scan to the end of a string require a trailing 0 in the parameter, while the rest use the explicit length in `info.len`.

The runnable example set is in [json_test.c](./json_test.c); comparison test programs are in the [benchmark](./benchmark) folder, including `json_test.sh`, `yyjson_test.c`, `rapidjson_test.c`, `cjson_test.c`, `strdup_test.c`, and `benchmark.sh`.

---

### 4.2 Recommended: The Zero-Heap-Allocation Mode

**If you do not need to add/remove nodes or restructure the tree, use RAW's zero-heap-allocation mode (first choice); otherwise use reuse's zero-heap-allocation mode (second choice).**

What they share: memory is allocated only on the first pass, and **the library performs no heap allocation at all afterwards** — no fragmentation, no allocation jitter, predictable latency during the loop.

**First choice: RAW's zero-heap-allocation mode**

RAW mode does not modify the original character sequence; it only builds a coordinate system of 8-byte tape items. On a re-parse it keeps `dom->size` / `dom->ptr` and only clears `dom->offset`. The print side reuses a buffer via `json_print_ptr_t`. The pattern below has been verified against the latest interfaces:

```c
#include <string.h>
#include "json.h"

/* First choice when no node add/remove or structural changes are needed: RAW zero-heap mode */
int raw_loop(const char *buf, uint32_t size, int times)
{
    rjson_dom_t dom = {0};
    json_print_ptr_t ptr = {0};
    size_t len = 0;
    int i = 0;

    for (i = 0; i < times; ++i) {
        rjson_object *json = rjson_parse_str(&dom, buf, size);
        if (!json)
            return -1;
        if (!rjson_print_unformat(&dom, &len, &ptr))
            return -1;
        /* ptr.p is this round's output, reused again next round */
    }

    json_memory_free(ptr.p);
    rjson_dom_free(&dom);
    return 0;
}
```

Three key points:

1. In `rjson_parse_common`, `if (!dom->size)` and `if (!dom->ptr)` are true only on the first round; afterwards `size`/`ptr` are kept and only `dom->offset`, `orig->offset`, `extra->offset` are cleared.
2. When tape capacity is insufficient, `_rjson_object_block_realloc` grows by 1.5× and stops growing once steady state is reached; `mems[1]` likewise grows by blocks and is reused.
3. `json_print_ptr_t ptr` is reused for the whole loop; `rjson_print_format` / `rjson_print_unformat` write the result back to `ptr.p`, which is freed once at the end.

Measured under this setup, twitter's 1000 repeated parses reach **3.717 GB/s**, formatted printing **5.075 GB/s**, compact printing **7.962 GB/s** (see [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files)), with zero heap allocation inside the library during the loop.

**Second choice: reuse's zero-heap-allocation mode**

**If your scenario is "small JSON parsed and printed in a loop" (high-frequency messaging, RPC, gateway forwarding), use this section's pattern directly and don't look at the others first.**

Its feature: LJSON allocates memory only on the first pass, and **the library performs no heap allocation at all afterwards** — no fragmentation, no allocation jitter, predictable latency during the loop.

**Four rules**

* Keep reusing the memory pool `mem` for storing parsed json objects
* Reuse the original string for string values (so the original string is modified and cannot be freed while json is in use)
* To get objects under a `JSON_ARRAY` / `JSON_OBJECT`, use `json_get_items` for acceleration and keep reusing that object's memory (each level needs its own `json_items_t`)
* Keep reusing the `p` member of `json_print_ptr_t` for printing

```c
size_t len = 0;

// Initialize once (parsing)
json_mem_t mem;
pjson_memory_init(&mem);
/* obj_mgr needs a suitable value so one memory block can hold all objects; if the original string is not reused, the other 2 mgrs also need to be set */
mem.valid = true;
mem.obj_mgr.mem_size = max_data_size;

// Reuse items for parse acceleration
json_items_t items;
memset(&items, 0, sizeof(items));

// Initialize once (printing)
json_print_ptr_t ptr = {PRINT_BUF_LEN, 0};

// Business loop
while (1) {
    /* ---- Receive message JSON and parse ---- */
    json_object *json = json_reuse_parse_str(buf, &len, &mem);
        // Get all data under a JSON_ARRAY
        if (json_get_items(array, &items) < 0)
            return -1;
        for (size_t i = 0; i < items.count; ++i) {
            ids.push_back(json_get_lint_value(items.items[i].json));
        }

    /* ----- Business logic ---- */

    /* ---- Send message JSON printing ----*/
    json_sax_print_hd hd = json_sax_print_unformat_start(100, &ptr); // start printing (reuse ptr)
    json_sax_print_object(hd, NULL, JSON_SAX_START); // top-level left brace
        // Print data under a JSON_OBJECT
        json_sax_print_string(hd, &key, sval);
        // Print all data under a JSON_ARRAY
        json_sax_print_array(hd, &key, JSON_SAX_START);
        for (const auto &v : ids) {
            json_sax_print_lint(hd, NULL, v);
        }
        json_sax_print_array(hd, NULL, JSON_SAX_FINISH);
    ret |= json_sax_print_object(hd, NULL, JSON_SAX_FINISH); // top-level right brace
    json_sax_print_finish(hd, len, &ptr) // finish printing; the generated string is in ptr.p or the return value

    /* ----- JSON memory pool handling ---- */
    // The json structure is no longer needed; keep only the first list node
    pjson_memory_refresh(&mem);
}

// Destroy resources once (parsing)
json_free_items(&items);
pjson_memory_free(&mem);

// Destroy resources once (printing)
json_memory_free(ptr.p);
```

**How does this code achieve zero heap allocation? Three key points**

1. **`mem.valid = true` + `obj_mgr.mem_size`**: tells LJSON "the pool already has usable memory, and one block can hold all objects". Parsing then uses bump allocation (pointer addition) and never triggers a new `malloc`.
2. **`pjson_memory_refresh(&mem)`**: called at the end of every round; it **keeps only the first memory block node**, frees the rest, and resets the write pointer back to the start of the block — so the next round allocates from the beginning of the same block again.
3. **`json_print_ptr_t ptr`**: the print buffer is reused for the whole loop; `json_sax_print_finish(hd, len, &ptr)` writes the result string back to `ptr.p` for the next round.

Measured in this mode, the twitter sample reaches **2.71 GB/s parsing, 5.18 GB/s compact printing** (the historical reuse figures in [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files)), with zero heap allocation inside the library during the loop.

> Note: `PRINT_BUF_LEN` is your own initial print buffer size (e.g. `#define PRINT_BUF_LEN 4096`). When the buffer is too small, LJSON grows it automatically and updates `ptr.p`, so there is no need to worry about overflow.
>
> The three mechanisms behind this pattern are analyzed at source level in [7.12 Memory Reuse: Bump Pool, Print Buffer and Zero-Allocation Loops](#712-memory-reuse-bump-pool-print-buffer-and-zero-allocation-loops) and [7.13 Zero Copy and Coordinates That Do Not Modify the Original String](#713-zero-copy-and-coordinates-that-do-not-modify-the-original-string).

> Note: `PRINT_BUF_LEN` is your own initial print buffer size (e.g. `#define PRINT_BUF_LEN 4096`). When the buffer is too small, LJSON grows it automatically and updates `ptr.p`, so there is no need to worry about overflow.

---

### 4.3 Minimal Example: Parse → Read → Print

```c
#include <stdio.h>
#include "json.h"

int main(void)
{
    /* Note: parse interfaces use this buffer in place, so it must be a writable char[], not a string literal */
    char text[] = "{\"Name\":\"LJSON\",\"Year\":2019,\"Score\":9.9,"
                  "\"Tags\":[\"fast\",\"stream\",\"json5\"]}";
    size_t len = 0;
    char *out = NULL;

    /* 1. Parse: mode 1, classic DOM */
    json_object *root = json_parse_str(text, sizeof(text) - 1);
    if (!root) {
        printf("parse failed!\n");
        return -1;
    }

    /* 2. Read: get object members by key */
    json_object *name = json_get_object_item(root, "Name", NULL);
    json_object *year = json_get_object_item(root, "Year", NULL);
    json_object *score = json_get_object_item(root, "Score", NULL);

    printf("Name  = %s\n", name->value.vstr);
    printf("Year  = %d\n", json_get_int_value(year));
    printf("Score = %g\n", json_get_double_value(score));

    /* 3. Get array: elements by index */
    json_object *tags = json_get_object_item(root, "Tags", NULL);
    int i, n = json_get_array_size(tags);
    printf("Tags  = [");
    for (i = 0; i < n; ++i) {
        json_object *item = json_get_array_item(tags, i, NULL);
        printf("%s\"%s\"", i ? ", " : "", item->value.vstr);
    }
    printf("]\n");

    /* 4. Print: DOM -> formatted string */
    out = json_print_format(root, json_item_total_get(root), &len, NULL);
    printf("format   (%zu bytes):\n%s\n", len, out);
    json_memory_free(out);

    /* 5. Print: DOM -> compact string */
    out = json_print_unformat(root, json_item_total_get(root), &len, NULL);
    printf("unformat (%zu bytes):\n%s\n", len, out);
    json_memory_free(out);

    /* 6. Free the whole tree */
    json_del_object(root);
    return 0;
}
```

### 4.4 RAW Minimal Example: Parse → Read → Print

RAW's original string is **read-only**: no writable `char[]` is needed, and no trailing 0 is required (`size` gives the length explicitly):

```c
#include <stdio.h>
#include "json.h"

int main(void)
{
    const char *text = "{\"Name\":\"LJSON\",\"Year\":2019}";
    rjson_dom_t dom = {0};
    json_print_ptr_t ptr = {0};
    size_t len = 0;
    char *out = NULL;

    rjson_object *root = rjson_parse_str(&dom, text, (uint32_t)strlen(text));
    if (!root)
        return -1;

    /* Both the parameter and the result are the item holding the value */
    rjson_object *year = rjson_get_object_item(&dom, root, "Year", NULL);
    printf("Year = %d\n", rjson_get_int_value(&dom, year));
    printf("tape items = %d\n", rjson_item_total_get(&dom));

    out = rjson_print_unformat(&dom, &len, &ptr);
    printf("%s\n", out);

    json_memory_free(ptr.p);
    rjson_dom_free(&dom);
    return 0;
}
```

`rjson_dom_free` only frees the tape and `mems[1]` allocated by `rjson_parse_common`; the original string buffer is managed by the caller.

### 4.5 Memory-Pool Mode and Reuse Mode

Just replace `json_parse_str` with `json_fast_parse_str` (mode 2) or `json_reuse_parse_str` (mode 3); the only difference is passing one extra `json_mem_t`:

```c
#include <stdio.h>
#include "json.h"

int main(void)
{
    char data[] = "{\"Name\":\"LJSON\",\"Year\":2019,\"Score\":9.9,"
                  "\"Tags\":[\"fast\",\"stream\",\"json5\"]}";
    size_t size = strlen(data);
    json_object *json = NULL;
    json_mem_t mem;

    /* Assume data/size already holds a JSON text (must be writable) */

    pjson_memory_init(&mem);          /* Initialize once */

    /* Mode 2: memory-pool mode — strings are copied, the original buffer is untouched */
    json = json_fast_parse_str(data, size, &mem);

    /* Mode 3: reuse mode — strings reuse the original buffer in place (it is modified!), still editable */
    /* mem.valid = true;                 mark that usable memory exists */
    /* mem.obj_mgr.mem_size = size;      let one memory block hold all objects */
    /* json = json_reuse_parse_str(data, size, &mem); */

    if (!json) {
        printf("parse failed!\n");
        pjson_memory_free(&mem);
        return -1;
    }

    /* Use the pool's allocated-object count as item_total for printing, saving one recursive count */
    int item_total = pjson_memory_statistics(&mem.obj_mgr) / (int)sizeof(json_object);
    size_t len = 0;
    char *out = json_print_format(json, item_total, &len, NULL);
    printf("%s\n", out);
    json_memory_free(out);

    /* In memory-pool mode you cannot json_del_object node by node, only free everything at once */
    pjson_memory_free(&mem);
    return 0;
}
```

> ⚠️ In memory-pool / reuse mode **do not** call `json_del_object` on individual nodes; only `pjson_memory_free(&mem)` frees everything at once.
> In reuse mode the original buffer is modified in place and **cannot be freed** while json is in use.

### 4.6 RAW Reuse and Access Acceleration

RAW has its own reuse structure `rjson_dom_t` and access-acceleration structure `rjson_items_t` (`hash` + `rjson_object *json`). The pattern below is verified against the latest interfaces: parse the same text three times in a row, with tape and items allocated once and repeatedly reused:

```c
#include <stdio.h>
#include <string.h>
#include "json.h"

int main(void)
{
    const char *text = "{\"Name\":\"LJSON\",\"Year\":2019,\"Tags\":[\"fast\",\"stream\"]}";
    rjson_dom_t dom = {0};
    rjson_items_t items = {0};
    int i = 0;

    for (i = 0; i < 3; ++i) {
        json_string_t jstr = {0};
        rjson_object *root = rjson_parse_str(&dom, text, (uint32_t)strlen(text));
        rjson_object *tags = NULL;
        if (!root)
            return -1;
        tags = rjson_get_object_item(&dom, root, "Tags", NULL);
        if (rjson_get_items(&dom, tags, &items) < 0)
            return -1;

        rjson_get_string_value(&dom, items.items[0].json, &jstr);
        /* RAW strings are fixed-length character sequences by info.len and may have no trailing 0 */
        printf("round %d: size=%d, item0=%.*s\n", i,
               rjson_get_array_size(tags), (int)jstr.info.len, jstr.str);
    }

    rjson_free_items(&items);
    rjson_dom_free(&dom);
    return 0;
}
```

Key points:

* `rjson_parse_str` sets `mems[0].str` / `mems[0].size` and clears `mems[0].offset` internally; on a re-parse `dom->size` / `dom->ptr` are kept for reuse.
* `rjson_get_items` extracts an array into a contiguous array with O(1) indexing; for objects it `qsort`s by hash once, after which `rjson_search_object_item` does a binary O(logN) search, with `rjson_string_hash_code` computing the hash.
* Zero the `rjson_items_t` before use and `rjson_free_items` afterwards; **each nesting level needs its own items**.

### 4.7 Two Ways to Speed Up Message Parsing

For "request/response message" JSON with **fixed structure and fixed field order**, LJSON offers two acceleration techniques. They come from real production projects and can be copied directly.

#### 4.7.1 Basics: Make Key Strings Constant

Start with a small optimization: **define all keys as static `json_string_t`, with the length fixed at compile time**, avoiding a `strlen` on every lookup.

```cpp
/* Use a macro to fix the key's name and length once and for all */
#define DEF_LJSON_STR(name, size)  json_string_t JmixerMsgStr::name = \
        {.str = const_cast<char *>(#name), .info = { .escaped = 0, .len = size }}

DEF_LJSON_STR(id, 2);
DEF_LJSON_STR(cid, 3);
DEF_LJSON_STR(pack_ms, 7);
DEF_LJSON_STR(samp_rate, 9);
/* Use the value-carrying version when the value differs from the name */
#define DEF_LJSON_STR_VAL(name, val, size)  json_string_t JmixerMsgStr::name = \
        {.str = const_cast<char *>(val), .info = { .escaped = 0, .len = size }}
DEF_LJSON_STR_VAL(g711a, "G.711A", 6);
```

After that all lookups use `JmixerMsgStr::pack_ms.str`, with neither string literals nor `strlen`.

#### 4.7.2 Speed-Up Mode 1: Get items First, Then Access in Bulk

**Applies when**: the payload contains a `JSON_ARRAY` or a `JSON_OBJECT` with many members, and you need to **iterate** or **look up by key repeatedly**.

`json_get_items` extracts all child objects under a `JSON_ARRAY` / `JSON_OBJECT` into a **contiguous array** `items` in one shot:

* Array (`JSON_ARRAY`): **O(1)** access by index, faster than `json_get_array_item`'s O(N)
* Object (`JSON_OBJECT`): **binary search O(logN)** by key hash (internally `qsort`s and marks hash conflicts)

A real case — parsing a "mixer list" (an array with objects inside):

```cpp
int JmixerMsgMixer::parse(json_object *json, json_items_t *items)
{
    json_object *item = NULL, *sub = NULL;

    /* ① Ordinary fields still use json_get_object_item */
    item = json_get_object_item(json, JmixerMsgStr::cid.str, NULL);
    if (!item)
        return -1;
    cid = static_cast<uint32_t>(json_get_lint_value(item));
    if (cid == 0)
        return -1;

    /* ② On an array: get_items first, then iterate by index in O(1) */
    item = json_get_object_item(json, JmixerMsgStr::ids.str, NULL);
    if (!item)
        return -1;
    if (json_get_items(item, items) < 0)
        return -1;
    for (size_t i = 0; i < items->count; ++i) {
        ids.push_back(static_cast<uint32_t>(json_get_lint_value(items->items[i].json)));
    }
    if (ids.empty())
        return -1;

    /* ③ Objects inside the array: get by key on items->items[i].json */
    item = json_get_object_item(json, JmixerMsgStr::set_ids.str, NULL);
    if (item) {
        set_flag = true;
    } else {
        item = json_get_object_item(json, JmixerMsgStr::add_ids.str, NULL);
        set_flag = false;
    }
    if (item) {
        if (json_get_items(item, items) == 0) {
            for (size_t i = 0; i < items->count; ++i) {
                AudioMixerSource v;
                sub = json_get_object_item(items->items[i].json, JmixerMsgStr::id.str, NULL);
                if (!sub)
                    continue;
                v.id = static_cast<uint32_t>(json_get_lint_value(sub));

                sub = json_get_object_item(items->items[i].json, JmixerMsgStr::decay.str, NULL);
                if (!sub)
                    continue;
                v.decay = static_cast<uint8_t>(json_get_int_value(sub));
                if (v.decay > 9)
                    v.decay = 9;
                new_ids.push_back(v);
            }
        }
    }
    return 0;
}
```

**Three key points**

1. `items` is **provided and reused by the caller** (usually defined outside the loop, or passed as a `json_items_t items[2]` array by level); once the capacity is enough, no more allocation — that is why it can be used in zero-heap-allocation mode.
2. **Each nesting level needs its own `json_items_t`**. The example above uses one level at a time, so the same `items` is reused; if two levels must be held simultaneously (such as the `idxs` and `crops` arrays in `JVmixerMsgLinkParam`), pass `items[2]`.
3. `memset(&items, 0, sizeof(items))` before use, and `json_free_items(&items)` after everything is done (if items is an array of `json_items_t`, call it on each array element separately).

**Binary lookup by key in the object case**:

```c
json_string_t jkey = {0};
jkey.str = (char *)"Name";
json_string_info_update(&jkey);                     /* fills info.len / info.escaped automatically */
uint32_t hash = json_string_hash_code(&jkey);
json_object *found = json_search_object_item(&items, &jkey, hash);
```

#### 4.7.3 Speed-Up Mode 2: Pre-fill prev, Continue the Search

**Applies when**: fields **appear in a fixed order** and are **read once in sequence**. The third parameter `prev` of `json_get_object_item` is "the node found last time"; once passed, the lookup **starts after prev** instead of scanning from the head every time.

A real case — parsing "area parameters" (`x` → `y` → `w` → `h` in fixed order):

```cpp
int JVmixerMsgArea::parse(json_object *json)
{
    json_object *item = NULL, *prev = NULL;

    item = json_get_object_item(json, JVmixerMsgStr::x.str, &prev);
    if (!item)
        return -1;
    x = static_cast<uint16_t>(json_get_int_value(item));

    prev = item; /* ★ use this result as the starting point for the next lookup */
    item = json_get_object_item(json, JVmixerMsgStr::y.str, &prev);
    if (!item)
        return -1;
    y = static_cast<uint16_t>(json_get_int_value(item));

    prev = item;
    item = json_get_object_item(json, JVmixerMsgStr::w.str, &prev);
    if (!item)
        return -1;
    w = static_cast<uint16_t>(json_get_int_value(item));

    prev = item;
    item = json_get_object_item(json, JVmixerMsgStr::h.str, &prev);
    if (!item)
        return -1;
    h = static_cast<uint16_t>(json_get_int_value(item));

    return 0;
}
```

**Why is this faster?**

```
Without prev: start from the list head every time → O(N) + O(N) + O(N) + O(N) = O(4N)
With    prev: continue from the last position     → only 1~2 steps on average  ≈ O(N)
```

For an object with dozens of fields this is a **several-fold** difference, and the more fields, the larger the gain.

> ⚠️ **Prerequisite**: fields must appear in the JSON in the order used by the code.
> If a key appears **before** `prev`, `json_get_object_item` wraps back to the list head and makes one more pass (nothing is missed, but it is not faster).
> So **when field order is uncertain, switch to Speed-Up Mode 1's `json_get_items` + binary search in 4.7.2**.

#### 4.7.4 How to Choose Between the Two Modes

| Scenario | Recommended | Reason |
|------|------|------|
| Iterate all elements of an array | **Mode 1 (items)** | O(1) indexing, and a contiguous array is cache friendly |
| Many fields, fixed order, read once | **Mode 2 (prev)** | Continued search, barely walks the list |
| Many fields, uncertain order, repeated lookups by key | **Mode 1 (items + binary)** | O(logN), independent of order |
| Array of objects, get each by key | **Combine both** | items gets the elements, then get by key |
| Parse once outside a loop, very few fields | Just `json_get_object_item(json, key, NULL)` | No need to optimize |

**The two can be stacked**: use items for the array first, then prev inside an element for fixed-order fields.

> The corresponding acceleration interfaces on the RAW side are `rjson_get_items` / `rjson_free_items` / `rjson_search_object_item` / `rjson_string_hash_code`; usage is exactly the same as the two modes above, only with `rjson_items_t` and `rjson_object *` as the types.

### 4.8 Editing: Add / Modify / Delete

```c
#include <stdio.h>
#include <string.h>
#include "json.h"

/* It is recommended to make keys constant as in `4.7.1 Basics: Make Key Strings Constant`,
   rather than computing set_str every time */
static void set_str(json_string_t *js, char *s)
{
    js->info.len = 0; /* len must be cleared first, otherwise update will not compute it */
    js->str = s;
    json_string_info_update(js); /* fills len and the escaped flag */
}

int main(void)
{
    json_object *root = json_create_object();

    /* Add values of various types */
    json_string_t jkey;

    set_str(&jkey, (char *)"Name");
    json_string_t jval;
    set_str(&jval, (char *)"LJSON");
    json_add_string_to_object(root, &jkey, &jval);

    set_str(&jkey, (char *)"Age");
    json_add_int_to_object(root, &jkey, 30);

    set_str(&jkey, (char *)"Score");
    json_add_double_to_object(root, &jkey, 9.9);

    set_str(&jkey, (char *)"Big");
    json_add_lint_to_object(root, &jkey, 1234567890123LL);

    set_str(&jkey, (char *)"Mask");
    json_add_hex_to_object(root, &jkey, 0xDEADBEEF);

    /* Add an array */
    set_str(&jkey, (char *)"Hobby");
    json_object *hobby = json_add_array_to_object(root, &jkey);
    json_string_t h1, h2;
    set_str(&h1, (char *)"Reading");
    set_str(&h2, (char *)"Walking");
    json_add_string_to_array(hobby, &h1);
    json_add_string_to_array(hobby, &h2);

    /* Modify */
    json_object *age = json_get_object_item(root, "Age", NULL);
    json_set_int_value(age, 31);

    /* Delete (by key / by index) */
    json_del_item_from_object(root, "Score");
    json_del_item_from_array(hobby, 0);

    /* Replace */
    json_object *newage = json_create_int(32);
    set_str(&jkey, (char *)"NewAge");  /* empty-key support is off by default, so set it before replacement */
    json_set_key(newage, &jkey);
    json_replace_item_in_object(root, newage);

    /* Deep copy */
    json_object *copy = json_deepcopy(root);

    /* C11 generic style (or C++ overload style), one line, no type suffixes to remember */
    set_str(&jkey, (char *)"Generic");
    json_object_append(root, &jkey, 3.14159); /* automatically recognized as double */

    size_t len = 0;
    char *out = json_print_format(root, json_item_total_get(root), &len, NULL);
    printf("%s\n", out);

    json_memory_free(out);
    json_del_object(copy);
    json_del_object(root);
    return 0;
}
```

### 4.9 RAW Semi-Editable Interfaces

RAW can **change values**, but **cannot change container values (which would change the hierarchy) or add/remove nodes**. The parameter and result of every editing interface is **the item holding the value**; the only exception is `rjson_set_key` (parameter is the value item, but it changes the KEY item in front of it).

```c
#include <stdio.h>
#include <string.h>
#include "json.h"

int main(void)
{
    const char *text = "{\"Name\":\"LJSON\",\"Age\":30}";
    rjson_dom_t dom = {0};
    json_print_ptr_t ptr = {0};
    json_string_t jstr = {0}, jkey = {0};
    size_t len = 0;

    rjson_object *root = rjson_parse_str(&dom, text, (uint32_t)strlen(text));
    rjson_object *val = NULL;
    if (!root)
        return -1;
    val = rjson_get_object_item(&dom, root, "Name", NULL);

    jstr.str = (char *)"Yuanbao";   /* escaped string */
    rjson_string_info_update(&jstr);
    if (rjson_set_string_value(&dom, val, &jstr) < 0)
        return -1;

    jkey.str = (char *)"Name2";
    rjson_string_info_update(&jkey);
    if (rjson_set_key(&dom, val, &jkey) < 0)
        return -1;

    val = rjson_get_object_item(&dom, root, "Age", NULL);
    if (rjson_set_int_value(&dom, val, 31) < 0)
        return -1;
    printf("Age = %d\n", rjson_get_int_value(&dom, val));

    printf("%s\n", rjson_print_unformat(&dom, &len, &ptr));
    json_memory_free(ptr.p);
    rjson_dom_free(&dom);
    return 0;
}
```

Overview of the main interfaces:

| Category | Interface |
|------|------|
| String | `rjson_get_string_value`, `rjson_set_string_value`, `rjson_set_key`, `rjson_set_tape_string` (the only one taking a pre-escape string) |
| Binary | `rjson_get_binary_value`, `rjson_set_binary_value` |
| Number | `rjson_get_number_value` / `rjson_set_number_value` and the `rjson_get_xxx_value` / `rjson_set_xxx_value` / `rjson_set_number` derived inlines |
| Container | `rjson_get_array_size` / `rjson_get_object_size`, `rjson_get_array_item` / `rjson_get_object_item` |
| Access acceleration | `rjson_get_items` / `rjson_free_items` / `rjson_search_object_item` |
| Conversion | `rjson_to_mutdom(dom, mem, reuse)`: convert the coordinate DOM to an editable DOM, optionally with classic allocation, pool allocation, or reuse mode |

Edited values are always appended to `mems[1]` as **escaped strings** with a `'\0'` and `provided=1`; the original character sequence in `mems[0]` is never modified. Booleans stay in the item's `value`, `nan`/`inf`/`-inf` are represented with `jnum_flag`, and ordinary numbers generate original-slice strings that `rjson_get_number_value` parses back into numbers on access.

### 4.10 SAX Parsing: Callback Driven

SAX parsing builds no DOM tree; every parsed value triggers one callback into your code. Good for "extract fields from a huge file" or "JSON to JSON".

For the callback function, see `_sax_parser_cb` in [json_test.c](./json_test.c).

### 4.11 SAX Printing: Output Directly Without a DOM

This is the **recommended default print path**. When the data already lives in your structures, don't build a DOM first.

See also `test_json_sax_print` in [json_test.c](./json_test.c).

```c
#include <stdio.h>
#include "json.h"

/* It is recommended to make keys constant as in `4.7.1 Basics: Make Key Strings Constant`,
   rather than computing set_str every time */
static void set_str(json_string_t *js, char *s)
{
    js->info.len = 0; /* len must be cleared first, otherwise update will not compute it */
    js->str = s;
    json_string_info_update(js); /* fills len and the escaped flag */
}

int main(void)
{
    json_sax_print_hd hd = NULL;
    json_string_t jkey, jstr;
    size_t len = 0;
    char *out = NULL;

    /* Start: formatted output to a string (the second parameter is the estimated total
       object count, used to allocate enough buffer in one shot) */
    hd = json_sax_print_format_start(100, NULL);

    /* Top-level left brace */
    json_sax_print_object_start(hd, NULL);

    set_str(&jkey, (char *)"Name");
    set_str(&jstr, (char *)"LengJing");
    json_sax_print_object_item(hd, &jkey, &jstr);

    set_str(&jkey, (char *)"Age");
    json_sax_print_object_item(hd, &jkey, 30);              /* C11 generic: int32 recognized automatically */

    set_str(&jkey, (char *)"Phone");
    set_str(&jstr, (char *)"18368887550");
    json_sax_print_object_item(hd, &jkey, &jstr);

    /* Nested array */
    set_str(&jkey, (char *)"Hobby");
    json_sax_print_array_start(hd, &jkey);
    set_str(&jstr, (char *)"Reading");
    json_sax_print_array_item(hd, &jstr);
    set_str(&jstr, (char *)"Walking");
    json_sax_print_array_item(hd, &jstr);
    set_str(&jstr, (char *)"Thinking");
    json_sax_print_array_item(hd, &jstr);
    json_sax_print_array_finish(hd);

    /* Top-level right brace */
    json_sax_print_object_finish(hd);

    /* Finish: get the result string */
    out = json_sax_print_finish(hd, &len, NULL);
    printf("%s\n", out);
    json_memory_free(out);

    return 0;
}
```

**Printing to a file (true streaming)** only requires replacing start with `json_sax_fprint_format_start`:

```c
/* Generate while writing the file; no need to accumulate the whole string in memory first */
hd = json_sax_fprint_format_start(100, "out.json", NULL);
/* ... the same series of json_sax_print_xxx ... */
json_sax_print_finish(hd, NULL, NULL);
```

### 4.12 Streaming File Parsing and Printing

```c
#include "json.h"

int main(void)
{
    json_object *json = NULL;
    json_mem_t mem;

    /* Mode 5: DOM file stream + pool, parse while reading + pool allocation */
    pjson_memory_init(&mem);
    json = json_fast_parse_file("big.json", &mem);

    /* File-stream printing beyond mode 2: write the file while printing */
    int item_total = pjson_memory_statistics(&mem.obj_mgr) / (int)sizeof(json_object);
    json_fprint_format(json, item_total, "out.format.json", NULL);

    pjson_memory_free(&mem);
    return 0;
}
```

> The value of true streaming: the 1.7 GB `citm_catalog.json` takes only **2946 ms** with mode 7 for "read+parse+format+write", and **peak memory is constant-level**.

### 4.13 Using the Numeric Engine Standalone

`jnum.h` can be used standalone without depending on `json.h`; it is an independent numeric conversion library:

```c
#include <stdio.h>
#include "jnum.h"

int main(void)
{
    char buf[32];        /* the docs recommend at least 27 bytes */
    int len;

    /* Number -> string */
    len = jnum_dtoa(3.14159265358979, buf);   printf("dtoa : %s (%d)\n", buf, len);
    len = jnum_itoa(-123456, buf);            printf("itoa : %s (%d)\n", buf, len);
    len = jnum_ltoa(1234567890123LL, buf);    printf("ltoa : %s (%d)\n", buf, len);
    len = jnum_htoa(0xDEADBEEF, buf);         printf("htoa : %s (%d)\n", buf, len);
    len = jnum_lhtoa(0x123456789ABCDEFULL, buf); printf("lhtoa: %s (%d)\n", buf, len);

    /* String -> number (in the v5.0.6 benchmark jnum_atod is 2~19× faster than strtod) */
    printf("atod : %g\n", jnum_atod("3.14159265358979"));
    printf("atoi : %d\n", jnum_atoi("-123456"));
    printf("atol : %lld\n", (long long)jnum_atol("1234567890123"));
    printf("atoh : %u\n", jnum_atoh("0xDEADBEEF"));

    /* Use jnum_parse when you need to know the parsed type */
    jnum_type_t type;
    jnum_value_t value;
    int used = jnum_parse("  0x1F", &type, &value);   /* leading whitespace skipped automatically */
    printf("type=%d, hex=0x%X, used=%d\n", type, value.vhex, used);

    return 0;
}
```

### 4.14 The Binary Extension Type

LJSON supports a binary data extension whose text format is `<len:data>` (e.g. `<8:\x01\x02...>`):

```c
#include <string.h>
#include "json.h"
#include <stdio.h>
#include "json.h"

int main(void)
{
    unsigned int raw[8] = {1, 2, 3, 4, 5, 6, 7, 8};

    /* Construct */
    json_binary_t jbin;
    jbin.bin = raw;
    jbin.info.len = sizeof(raw);
    json_object *bin = json_create_binary(&jbin);

    /* Read */
    json_binary_t out;
    json_get_binary_value(bin, &out);
    printf("len = %u\n", out.info.len);

    /* Printed as an object member it takes the form <8:...> */
    json_object *root = json_create_object();
    json_string_t jkey;
    jkey.str = (char *)"Binary";
    json_string_info_update(&jkey);
    json_add_binary_to_object(root, &jkey, &jbin);

    size_t len = 0;
    char *s = json_print_unformat(root, json_item_total_get(root), &len, NULL);
    printf("%s len=%d\n", s, (int)len);

    json_memory_free(s);
    json_del_object(root);
    return 0;
}
```

When RAW prints the binary extension header, `jnum_itoa(val_value, cur)` generates the `<len:` part on the spot, and the data part is a direct `memcpy` slice — there is no need to format the whole string first.

---

## 5. Building and Running

### 5.1 How to Build and Install

**① Direct compilation (simplest, just two .c files)**

```sh
gcc -o ljson json.c jnum.c json_test.c -O2 -ffunction-sections -fdata-sections -W -Wall
```

If you only need the numeric engine:

```sh
gcc -o jnum_test jnum.c jnum_test.c -O2 -W -Wall
```

**② [IMAKE](https://github.com/lengjingzju/cbuild-ng) build + install**

```sh
make O=<build output dir> && make O=<build output dir> DESTDIR=<install dir> install
```

> The `install` target installs the build artifacts (library files and the `json.h` / `jnum.h` headers) into the directory given by `DESTDIR`,
> so other projects can `#include <json.h>` and link directly.

**③ Cross compilation + install**

```sh
make O=<build output dir> CROSS_COMPILE=<cross compiler prefix> && make O=<build output dir> DESTDIR=<install dir> install
```

For example, ARM cross compilation:

```sh
make O=obj-arm CROSS_COMPILE=arm-linux-gnueabihf- && make O=obj-arm DESTDIR=./install-arm install
```

**④ Windows (MSVC)**

Open `MSC\ljson\ljson.sln` with `Visual Studio 2022` and build directly.

> Note: `JNUM_MANUAL_LOOP_UNFOLD` in `jnum.c` defaults to **0** under MSVC (manual unrolling in the numeric engine slows MSVC down),
> and functions such as `jnum_atoi` in `jnum.h` do not use `inline` under MSVC either (inline hurts performance there). All of this is handled automatically inside the library.
> By contrast, `JSON_MANUAL_LOOP_UNFOLD` in `json.c` now defaults to **1 on both gcc and MSVC** (recent measurements show unrolling helps on both compilers); see [7.17 Branch Prediction, Compile-Time Configuration and Loop Unrolling](#717-branch-prediction-compile-time-configuration-and-loop-unrolling).

The comparison test programs are in `benchmark`:

```sh
gcc -O2 -std=gnu99 -Isrc -o yyjson benchmark/yyjson_test.c src/yyjson.c  # yyjson
g++ -o rapidjson benchmark/rapidjson_test.c -Iinclude -O2
gcc -o cjson benchmark/cjson_test.c cJSON.c -O2
gcc -o strdup benchmark/strdup_test.c -O2
./benchmark/json_test.sh <json file>
```

### 5.2 Compile-Time Switches

**① Choose the float-to-string algorithm**

```sh
gcc -DJSON_DTOA_ALGORITHM=n ...      # or make DTOA=n
```

| n | Algorithm | Description |
|:-:|------|------|
| **0** | **ldouble (in-house, default)** | Fastest, 17-digit precision, always the shortest exact representation |
| 1 | C standard library `sprintf` (`%1.16g`) | Slowest, but fully standard behavior |
| 2 | Personally optimized grisu2 | Google's classic algorithm |
| 3 | Personally optimized dragonbox | Newer algorithm, faster than grisu2 |

**② Choose the large or small lookup table**

```sh
gcc -DUSING_SMALL_LUT=n ...          # or make SMALL=n
```

| n | Description |
|:-:|------|
| **0** | Large lookup table (default), possibly a bit faster |
| 1 | Small lookup table, code section about **5 KB** smaller |

> The small lookup table suits embedded scenarios where instruction cache is tight or firmware size matters.

**③ Feature switches in the headers (both default to 1)**

| Macro | Default | Description |
|----|:------:|------|
| `JSON_SAX_APIS_SUPPORT` | 1 | Compile the entire SAX parse/print interface set |
| `JSON_RAW_APIS_SUPPORT` | 1 | Compile the entire RAW coordinate-index DOM interface set (including `JSON_RNUM` / `JSON_KEY` types) |

### 5.3 How to Run

```sh
./ljson <json file> <test number 1-8>          # test the various parse modes and print modes
./ljson <json file> <test number 1-3> diswr    # do not generate output files
./ljson <json file> <test count greater than 8>        # mode 3 (reuse mode) parses repeatedly the given number of times
./ljson <json file> <test count greater than 8> print  # reuse print mode, repeatedly print from the DOM to a string
./ljson <json file> <test count greater than 8>:raw        # RAW mode parses repeatedly the given number of times
./ljson <json file> <test count greater than 8>:raw print # RAW mode repeats format/unformat
./yyjson <json file> <1-4>[:mut]          # yyjson's four read configs, optionally converted to an editable DOM
./yyjson <json file> <count>:mut:insitu_pool [print]
```

Correspondence:

| Parameter | API called | Mode |
|------|-----------|:----:|
| `1` | `json_parse_str()` | DOM classic mode |
| `2` | `json_fast_parse_str()` | DOM memory-pool mode |
| `3` | `json_reuse_parse_str()` | DOM reuse mode |
| `4` | `json_parse_file()` | DOM file-stream mode |
| `5` | `json_fast_parse_file()` | DOM file-stream + pool |
| `6` | `json_sax_parse_str()` | SAX mode |
| `7` | `json_sax_parse_file()` | SAX file-stream mode |
| `8` | `rjson_parse_str()` | **RAW coordinate-index DOM** |
| `>8` | mode 3 + `pjson_memory_refresh()` loop | reuse mode repeated parsing |
| `>8 print` | `json_print_format/unformat()` loop | reuse mode repeated printing |
| `>8:raw` / `>8:raw print` | `rjson_parse_str()` / `rjson_print_format/unformat()` loop | RAW zero-heap loop |

yyjson's four modes: `1` default (copy input + dynamic allocator), `2` insitu (`YYJSON_READ_INSITU` + dynamic allocator), `3` pool (fixed pool + copy input), `4` insitu_pool (fixed pool + INSITU, 0 allocations/round); the `:mut` suffix means an extra `yyjson_doc_mut_copy` into an editable DOM. `benchmark/json_test.sh` runs the full comparison over these modes.

### 5.4 Debugging

Set `JSON_ERROR_PRINT_ENABLE` in `json.c` to `1` and rebuild; on a parse/print error it prints the function name, line number, and the text near the error location, making invalid JSON easy to locate.

You can also specify it directly at compile time:

```sh
gcc -DJSON_ERROR_PRINT_ENABLE=1 -o ljson json.c jnum.c json_test.c -O2 -W -Wall
```

### 5.5 Parse Configuration

The macros below live in **`json.c`**; the table lists the **defaults in the source code**:

| Macro | Default | Description | JSON5 |
|----|:------:|------|:------:|
| `JSON_PARSE_SKIP_COMMENT` | **0** | Allow C-style single/multi-line comments | ✅ |
| `JSON_PARSE_LAST_COMMA` | 1 | Allow a trailing comma on the last element of arrays/objects | ✅ |
| `JSON_PARSE_EMPTY_KEY` | 0 | Allow empty-string keys | ❌ |
| `JSON_PARSE_SPECIAL_CHAR` | 1 | Allow special characters inside strings (e.g. newline) | ✅ |
| `JSON_PARSE_NUL_ESCAPE` | 1 | Accept the `\0` escape emitted by the print side for an embedded NUL byte; set to 0 to restore the old behavior of rejecting it | ❌ |
| `JSON_PARSE_SPECIAL_QUOTES` | **0** | Allow single-quoted strings/keys, unquoted keys | ✅ |
| `JSON_PARSE_HEX_NUM` | 1 | Allow hex numbers (e.g. `0xFF`) | ✅ |
| `JSON_PARSE_SPECIAL_NUM` | 1 | Allow special numbers: `+99` `.1234` `10.` `001`, etc. | ✅ |
| `JSON_PARSE_SPECIAL_DOUBLE` | 1 | Allow `NaN` `Infinity` `-Infinity` | ✅ |
| `JSON_PARSE_SINGLE_VALUE` | 1 | Allow a JSON value not starting with an array/object | ❌ |
| `JSON_PARSE_FINISHED_CHAR` | 0 | Ignore the trailing-character check after parsing | ❌ |
| `JSON_ERROR_PRINT_ENABLE` | 0 | Print error information | — |

Related behavior switches (also in `json.c`):

| Macro | Default | Description |
|----|:------:|------|
| `JSON_DTOA_ALGORITHM` | 0 | Float-to-string algorithm (see 5.2) |
| `JSON_MANUAL_LOOP_UNFOLD` | 1 | Manually unroll parse/print loops (measurements show gains on both gcc and MSVC) |
| `JSON_PRINT_UTF16_SUPPORT` | 0 | Convert control characters to `\u00XX` when printing; when off, the NUL byte is written as the `\0` escape |
| `JSON_PARSE_NUL_ESCAPE` | 1 | Whether the parser accepts the `\0` escape and restores a real NUL byte (see below) |
| `USING_SMALL_LUT` | 0 | Use the small lookup table in the numeric engine |

> **About the NUL byte and the `\0` escape (syntax/literal boundary)**
>
> After `\u0000` is parsed into the DOM it is a real 0 byte. With the default `JSON_PRINT_UTF16_SUPPORT=0`, `char_escape_lut` returns `48` (`'0'`) for that byte, so the print side writes the two-character `\0` escape: the output no longer contains an embedded NUL (`strlen(out)` agrees with the returned `len`). The parse side, with `JSON_PARSE_NUL_ESCAPE=1`, accepts `\0` and restores the 0 byte, so **parse → print → parse round-trips inside the library with no content loss**.
> Setting `JSON_PARSE_NUL_ESCAPE` to **0** restores the old strict behavior: the parser rejects `\0` as an invalid escape, and it no longer matches the default print side. With `JSON_PRINT_UTF16_SUPPORT=1`, bytes 0x00–0x1f are emitted as standard `\u00XX` escapes instead, unaffected by this switch.
> Note that `\0` is not a standard JSON escape, and with UTF16 support off the other C0 control characters are still emitted as raw bytes, so **the default output is not guaranteed to be strict RFC 8259 text**; enable `JSON_PRINT_UTF16_SUPPORT` for that. Also, `json_string_info_get` follows the C-string contract (the scan stops at the first NUL byte): length-aware content must be supplied by the caller via an explicit `info.len`, and printed data is used by `len`, not `strlen`.

> **About the default JSON5 policy (important)**
>
> LJSON **fully supports JSON5**, but the default configuration is **speed first**:
>
> * The two costly JSON5 features on the parse hot path — **comments** (`JSON_PARSE_SKIP_COMMENT`) and **single-quoted/unquoted keys** (`JSON_PARSE_SPECIAL_QUOTES`) — **default to 0 (off)**, because they add one extra check to every character fetch.
> * The remaining JSON5 features with little hot-path impact (trailing commas, special characters, hex, special numbers, `NaN`/`Infinity`) **default to 1 (on)**.
>
> For full JSON5 / lenient parsing, set the corresponding macros to `1` and rebuild. **Enabling comments and special quotes noticeably affects parse speed** — this is an intentional design trade-off.

> **About compliance**
>
> If you need 100% conformance with [nativejson-benchmark](https://github.com/miloyip/nativejson-benchmark)'s strict validation, set `JSON_PARSE_EMPTY_KEY` to **1** and all other values to **0**; `JSON_PARSE_NUL_ESCAPE=0` is what rejects the non-standard `\0` escape.

> All parse configurations apply **simultaneously to all three paradigms: editable DOM, SAX, and RAW**.

---

## 6. Performance Benchmarks

### 6.1 Test Notes and Environment

**Test samples**

The samples come from the [nativejson-benchmark](https://github.com/miloyip/nativejson-benchmark) project. To stress huge-file scenarios they were enlarged by repeated concatenation:

| Sample | Original size | Enlarged | Data characteristics |
|------|---------:|-------:|----------|
| `twitter.json` | 631,514 B (617 KB) | ×1000 = **602 MB** | String + integer heavy, medium nesting |
| `citm_catalog.json` | 1,727,204 B (1687 KB) | ×1000 = **1647 MB** | Multi-level nested objects, indentation heavy |
| `canada.json` | 2,251,051 B (2198 KB) | ×100 = **215 MB** | **Float heavy** (geographic coordinates) |

**Test scripts and programs**

[benchmark/json_test.sh](./benchmark/json_test.sh) runs `./ljson` modes 1~3, 8, 4~7, `./yyjson` 1~4 and `1:mut`~`4:mut`, then `rapidjson` / `cjson` / `strdup`. The tables in [6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files) and [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files) take the **best value per cell** from multiple independent runs (minimum time / corresponding maximum speed).

The comparison programs are all compiled with `-O2` and default options (for the full build and install method see [5.1 How to Build and Install](#51-how-to-build-and-install)):

**Compiling the comparison libraries (`-O2`, default options)**

```sh
gcc -o cjson cjson_test.c cJSON.c -O2               # cJSON
g++ -o rapidjson rapidjson_test.c -Iinclude -O2     # RapidJSON
gcc -o yyjson yyjson_test.c src/yyjson.c -Isrc -O2  # yyjson
gcc -o strdup strdup_test.c -O2                     # strdup and strlen
```

**Timing conventions (read this before looking at the data)**

| Mode | Output item | Meaning |
|:----:|--------|------|
| DOM 1 / 2 / 3, RAW 8 | `read` and `parse` separated | `parse` **excludes** file reading time |
| DOM 1 / 2 / 3, RAW 8 | `format` / `unformat` | Time to print to a string, **excludes** writing files |
| DOM 4 / 5 | `read+parse` | Parse while reading, cannot be split, **includes** reading |
| DOM 4 / 5 | `format+write` / `unformat+write` | Write while printing, **includes** writing files |
| SAX 6 | `parse+format` | Parsing and formatting on the same pipeline |
| SAX 7 | `read+parse+format+write` | Whole flow in one pipeline, **includes read and write** |
| `strdup` | `strdup` / `strlen` | **Memory bandwidth baseline** |

The speed convention matches `json_test.c` / `yyjson_test.c`: `speed = input bytes / (1.024^3 × total time)`, in GB/s, with the numerator always the **original input file size**; the time tables take the minimum (Table 3 shows the integer milliseconds of the best run), Table 4 keeps the best measured speed verbatim from the log (some entries have 4 decimals), and Table 2 is computed from the minimum time and keeps 3 decimals.

**yyjson modes in the comparison group**

* `1` default / `2` insitu / `3` pool / `4` insitu_pool (fixed pool + INSITU, 0 allocations/round)
* `[unm]`: read-only mode; `[mut]`: converted to an editable DOM by `yyjson_doc_mut_copy`
* In yyjson's pool modes **allocating the pool is not counted in parse time**; LJSON reuse and raw allocate memory on the first parse, and that is counted

### 6.2 Intel i7-1260P (v5.1.0)

> Test platform: PC | CPU: Intel i7-1260P | OS: Debian 13 (VMWare) | LJSON v5.1.0

This section is the **main benchmark** for the current version; the two subsections below answer two questions:

* [6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files): enlarge the files to 602 MB ~ 1647 MB and look at **single-pass** extreme parse/print throughput and memory behavior;
* [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files): repeat the same small file 1000 times and look at zero-heap-allocation and latency stability under **high-frequency loops**.

Both table groups are organized as "three files × parse / format / unformat sub-columns", giving both time and speed for a direct comparison of LJSON's modes with cJSON / RapidJSON / yyjson. [6.3 ARM Cortex-A53 (historical data, v3 era)](#63-arm-cortex-a53-historical-data-v3-era) and [6.4 Intel i7-10700 (historical data, v3 era)](#64-intel-i7-10700-historical-data-v3-era) are historical data from the v3 era on other platforms, only as a reference for long-term behavior, **not representative of the current version**.

#### 6.2.1 One-Shot Parse and Print Measurements on Huge Files

Tables 1 and 2 are split into three large columns by file, with the total size in parentheses. Each column has parse / format / unformat sub-columns; MB uses the 1.024 base, consistent with the speed formula.

**Table 1: Time (ms, smaller is better)**

<table>
  <thead>
    <tr><th rowspan="2">Mode</th><th colspan="3">1000xtwitter.json(602MB)</th><th colspan="3">1000xcitm_catalog.json(1647MB)</th><th colspan="3">100xcanada.json(215MB)</th></tr>
    <tr><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th></tr>
  </thead>
  <tbody>
    <tr><td>`ljson [dom] 1`</td><td>909</td><td>272</td><td>227</td><td>1708</td><td>533</td><td>432</td><td>491</td><td>277</td><td>240</td></tr>
    <tr><td>`ljson [dom] 2`</td><td>386</td><td>230</td><td>173</td><td>763</td><td>438</td><td>306</td><td>255</td><td>247</td><td>228</td></tr>
    <tr><td>`ljson [dom] 3`</td><td>291</td><td>233</td><td>185</td><td>719</td><td>482</td><td>360</td><td>253</td><td>246</td><td>229</td></tr>
    <tr><td>`ljson [dom] 8`</td><td>190</td><td>202</td><td>150</td><td>456</td><td>419</td><td>277</td><td>102</td><td>102</td><td>74</td></tr>
    <tr><td>`ljson [dom] 4`</td><td>1450</td><td>583</td><td>474</td><td>3005</td><td>684</td><td>527</td><td>602</td><td>305</td><td>289</td></tr>
    <tr><td>`ljson [dom] 5`</td><td>916</td><td>558</td><td>408</td><td>1965</td><td>591</td><td>391</td><td>372</td><td>291</td><td>267</td></tr>
    <tr><td>`ljson [sax] 6`</td><td colspan="2">681</td><td>—</td><td colspan="2">1437</td><td>—</td><td colspan="2">631</td><td>—</td></tr>
    <tr><td>`ljson [sax] 7`</td><td colspan="2">1570</td><td>—</td><td colspan="2">2952</td><td>—</td><td colspan="2">854</td><td>—</td></tr>
    <tr><td>`yyjson [unm] 1`</td><td>413</td><td>282</td><td>175</td><td>1109</td><td>619</td><td>305</td><td>241</td><td>360</td><td>210</td></tr>
    <tr><td>`yyjson [unm] 2`</td><td>418</td><td>282</td><td>175</td><td>1120</td><td>624</td><td>289</td><td>242</td><td>358</td><td>208</td></tr>
    <tr><td>`yyjson [unm] 3`</td><td>402</td><td>283</td><td>173</td><td>failed</td><td>failed</td><td>failed</td><td>240</td><td>360</td><td>210</td></tr>
    <tr><td>`yyjson [unm] 4`</td><td>285</td><td>282</td><td>170</td><td>failed</td><td>failed</td><td>failed</td><td>199</td><td>369</td><td>213</td></tr>
    <tr><td>`yyjson [mut] 1`</td><td>752</td><td>307</td><td>202</td><td>1778</td><td>676</td><td>371</td><td>362</td><td>365</td><td>226</td></tr>
    <tr><td>`yyjson [mut] 2`</td><td>764</td><td>301</td><td>206</td><td>1771</td><td>652</td><td>355</td><td>359</td><td>372</td><td>229</td></tr>
    <tr><td>`yyjson [mut] 3`</td><td>761</td><td>306</td><td>213</td><td>failed</td><td>failed</td><td>failed</td><td>367</td><td>369</td><td>228</td></tr>
    <tr><td>`yyjson [mut] 4`</td><td>622</td><td>301</td><td>203</td><td>failed</td><td>failed</td><td>failed</td><td>321</td><td>370</td><td>231</td></tr>
    <tr><td>`rapidjson [dom]`</td><td>834</td><td>707</td><td>612</td><td>1373</td><td>1050</td><td>666</td><td>330</td><td>742</td><td>590</td></tr>
    <tr><td>`cjson [dom]`</td><td>1464</td><td>985</td><td>909</td><td>3324</td><td>1598</td><td>1428</td><td>1851</td><td>5883</td><td>5886</td></tr>
    <tr><td>`strdup [str]`</td><td colspan="2">157</td><td>—</td><td colspan="2">418</td><td>—</td><td colspan="2">53</td><td>—</td></tr>
  </tbody>
</table>

**Table 2: Speed (GB/s, larger is better)**

<table>
  <thead>
    <tr><th rowspan="2">Mode</th><th colspan="3">1000xtwitter.json(602MB)</th><th colspan="3">1000xcitm_catalog.json(1647MB)</th><th colspan="3">100xcanada.json(215MB)</th></tr>
    <tr><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th></tr>
  </thead>
  <tbody>
    <tr><td>`ljson [dom] 1`</td><td>0.647</td><td>2.162</td><td>2.591</td><td>0.942</td><td>3.018</td><td>3.724</td><td>0.427</td><td>0.757</td><td>0.874</td></tr>
    <tr><td>`ljson [dom] 2`</td><td>1.524</td><td>2.557</td><td>3.400</td><td>2.108</td><td>3.673</td><td>5.257</td><td>0.822</td><td>0.849</td><td>0.919</td></tr>
    <tr><td>`ljson [dom] 3`</td><td>2.021</td><td>2.524</td><td>3.179</td><td>2.237</td><td>3.337</td><td>4.468</td><td>0.829</td><td>0.852</td><td>0.915</td></tr>
    <tr><td>`ljson [dom] 8`</td><td>3.096</td><td>2.912</td><td>3.921</td><td>3.528</td><td>3.839</td><td>5.807</td><td>2.055</td><td>2.055</td><td>2.833</td></tr>
    <tr><td>`ljson [dom] 4`</td><td>0.406</td><td>1.009</td><td>1.241</td><td>0.535</td><td>2.352</td><td>3.052</td><td>0.348</td><td>0.687</td><td>0.725</td></tr>
    <tr><td>`ljson [dom] 5`</td><td>0.642</td><td>1.054</td><td>1.442</td><td>0.819</td><td>2.722</td><td>4.114</td><td>0.564</td><td>0.720</td><td>0.785</td></tr>
    <tr><td>`ljson [sax] 6`</td><td colspan="2">0.864</td><td>—</td><td colspan="2">1.119</td><td>—</td><td colspan="2">0.332</td><td>—</td></tr>
    <tr><td>`ljson [sax] 7`</td><td colspan="2">0.375</td><td>—</td><td colspan="2">0.545</td><td>—</td><td colspan="2">0.245</td><td>—</td></tr>
    <tr><td>`yyjson [unm] 1`</td><td>1.424</td><td>2.086</td><td>3.361</td><td>1.450</td><td>2.599</td><td>5.274</td><td>0.870</td><td>0.582</td><td>0.998</td></tr>
    <tr><td>`yyjson [unm] 2`</td><td>1.407</td><td>2.086</td><td>3.361</td><td>1.436</td><td>2.578</td><td>5.566</td><td>0.866</td><td>0.586</td><td>1.008</td></tr>
    <tr><td>`yyjson [unm] 3`</td><td>1.463</td><td>2.078</td><td>3.400</td><td>—</td><td>—</td><td>—</td><td>0.874</td><td>0.582</td><td>0.998</td></tr>
    <tr><td>`yyjson [unm] 4`</td><td>2.064</td><td>2.086</td><td>3.460</td><td>—</td><td>—</td><td>—</td><td>1.053</td><td>0.568</td><td>0.984</td></tr>
    <tr><td>`yyjson [mut] 1`</td><td>0.782</td><td>1.916</td><td>2.912</td><td>0.905</td><td>2.380</td><td>4.336</td><td>0.579</td><td>0.574</td><td>0.928</td></tr>
    <tr><td>`yyjson [mut] 2`</td><td>0.770</td><td>1.954</td><td>2.855</td><td>0.908</td><td>2.467</td><td>4.531</td><td>0.584</td><td>0.564</td><td>0.915</td></tr>
    <tr><td>`yyjson [mut] 3`</td><td>0.773</td><td>1.922</td><td>2.761</td><td>—</td><td>—</td><td>—</td><td>0.571</td><td>0.568</td><td>0.919</td></tr>
    <tr><td>`yyjson [mut] 4`</td><td>0.946</td><td>1.954</td><td>2.897</td><td>—</td><td>—</td><td>—</td><td>0.653</td><td>0.567</td><td>0.908</td></tr>
    <tr><td>`rapidjson [dom]`</td><td>0.705</td><td>0.832</td><td>0.961</td><td>1.172</td><td>1.532</td><td>2.415</td><td>0.635</td><td>0.283</td><td>0.355</td></tr>
    <tr><td>`cjson [dom]`</td><td>0.402</td><td>0.597</td><td>0.647</td><td>0.484</td><td>1.007</td><td>1.126</td><td>0.113</td><td>0.036</td><td>0.036</td></tr>
    <tr><td>`strdup [str]`</td><td colspan="2">3.746</td><td>—</td><td colspan="2">3.848</td><td>—</td><td colspan="2">3.956</td><td>—</td></tr>
  </tbody>
</table>

**Notes on special modes**

* `ljson [dom] 4` / `ljson [dom] 5` are file-stream modes; the three columns are combined times of read+parse, format+write, unformat+write (including file I/O), not pure parse/print; Table 2's speeds are also computed from the combined times.
* `ljson [sax] 6`'s parse and formatted-print columns are merged (`colspan="2"`) with parse+format (SAX formatting happens during parsing); the unformat column is empty.
* `ljson [sax] 7`'s parse and formatted-print columns are merged (`colspan="2"`) with the whole-flow read+parse+format+write value; the unformat column is empty.

The parse column of the `strdup [str]` row holds the strdup time as a pure memory-copy baseline, not parsing; there is no print data. `yyjson [unm] 3` / `4` and `yyjson [mut] 3` / `4` fail pool allocation on `1000xcitm_catalog.json` (`malloc pool (978842826) failed!` / `malloc pool (3546604120) failed!`), recorded as "failed" in Table 1 and "—" in Table 2; the other two files are fine. "—" means the mode has no independent data for that stage.

**How to read these two tables**

* **RAW (mode 8) parse leads across the board**: `1000xtwitter.json` **3.096**, `1000xcitm_catalog.json` **3.528**, `100xcanada.json` **2.055 GB/s**. Against yyjson's strongest `insitu_pool`, twitter is **50%** faster (3.096 vs 2.064), canada **95%** (2.055 vs 1.053); on `1000xcitm_catalog.json` yyjson's pool mode fails allocation outright, while RAW finishes parsing in 456 ms, **2.4×** faster than yyjson's fastest available read-only mode (1109 ms).
* **RAW formatted printing leads across the board**: `1000xtwitter.json` **2.912** (vs 2.086, +40%), `1000xcitm_catalog.json` **3.839** (vs 2.599, +48%), `100xcanada.json` **2.055** (vs 0.586, **3.5×**). Compact printing: `1000xtwitter.json` **3.921**, `1000xcitm_catalog.json` **5.807**, `100xcanada.json` **2.833** — against yyjson's fastest read-only mode that is +13%, +4%, **2.8×** respectively (yyjson's fastest INSITU read-only mode in the `1000xcitm_catalog.json` column is 5.566 GB/s, so RAW at 5.807 is about **4% faster**; the small deficit under this comparison is gone).
* **RAW vs LJSON's own editable DOM**: parse is **1.53~2.48×** faster than mode 3, print **1.1~3.1×** — exactly what "coordinate tape + read-only original string + sequential printing" buys.
* **Streaming does not trade time for memory**: mode 7 adds a file write, yet the total time is on par with the classic DOM "read+parse+format (no write)" path, while memory drops from GB level to KB level.
* **Memory bandwidth view**: `strdup` copies 602 MB once in 157 ms (3.746 GB/s), while RAW completes a full parse in 190 ms (3.096 GB/s) — **parsing all JSON semantics costs about 1.2× "copying the data verbatim once"**.

#### 6.2.2 Repeated Parse and Print Measurements on Files

Tables 3 and 4 are split into three large columns by file, with the file size in parentheses; all repeat parse/print 1000 times.

`./ljson xxx.json 1000` and `./yyjson xxx.json 1000:mut:insitu_pool` are essentially the same in principle and effect (editable DOM); `./ljson xxx.json 1000:raw` and `./yyjson xxx.json 1000:insitu_pool` are essentially the same in principle and effect (coordinate / immutable DOM).

**Table 3: Time (ms, smaller is better)**

<table>
  <thead>
    <tr><th rowspan="2">Mode</th><th colspan="3">twitter.json(617KB)</th><th colspan="3">citm_catalog.json(1687KB)</th><th colspan="3">canada.json(2198KB)</th></tr>
    <tr><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th></tr>
  </thead>
  <tbody>
    <tr><td>`ljson 1000 (reuse)`</td><td>209</td><td>123</td><td>90</td><td>524</td><td>265</td><td>188</td><td>2426</td><td>2145</td><td>2025</td></tr>
    <tr><td>`ljson 1000:raw`</td><td>158</td><td>116</td><td>74</td><td>361</td><td>286</td><td>168</td><td>835</td><td>659</td><td>438</td></tr>
    <tr><td>`yyjson 1000:mut:insitu_pool`</td><td>424</td><td>162</td><td>122</td><td>559</td><td>299</td><td>209</td><td>1924</td><td>2375</td><td>1996</td></tr>
    <tr><td>`yyjson 1000:insitu_pool`</td><td>164</td><td>158</td><td>102</td><td>424</td><td>296</td><td>161</td><td>1600</td><td>2323</td><td>1857</td></tr>
  </tbody>
</table>

**Table 4: Speed (GB/s, larger is better)**

<table>
  <thead>
    <tr><th rowspan="2">Mode</th><th colspan="3">twitter.json(617KB)</th><th colspan="3">citm_catalog.json(1687KB)</th><th colspan="3">canada.json(2198KB)</th></tr>
    <tr><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th></tr>
  </thead>
  <tbody>
    <tr><td>`ljson 1000 (reuse)`</td><td>2.81</td><td>4.786</td><td>6.504</td><td>3.07</td><td>6.075</td><td>8.559</td><td>0.8642</td><td>0.9771</td><td>1.035</td></tr>
    <tr><td>`ljson 1000:raw`</td><td>3.717</td><td>5.075</td><td>7.962</td><td>4.458</td><td>5.633</td><td>9.565</td><td>2.511</td><td>3.182</td><td>4.784</td></tr>
    <tr><td>`yyjson 1000:mut:insitu_pool`</td><td>1.387</td><td>3.622</td><td>4.835</td><td>2.877</td><td>5.384</td><td>7.707</td><td>1.09</td><td>0.8828</td><td>1.05</td></tr>
    <tr><td>`yyjson 1000:insitu_pool`</td><td>3.584</td><td>3.717</td><td>5.758</td><td>3.797</td><td>5.436</td><td>10.02</td><td>1.311</td><td>0.9024</td><td>1.129</td></tr>
  </tbody>
</table>

**How to read these two tables**

* **RAW parse fully beats yyjson `insitu_pool`**: `twitter.json` **3.717 vs 3.584** (+4%), `citm_catalog.json` **4.458 vs 3.797** (+17%), `canada.json` **2.511 vs 1.311** (**+92%**). On float-heavy canada it is nearly twice as fast, because RAW numbers only store the original slice and need no conversion to binary values.
* **RAW formatted printing**: `twitter.json` +37%, `citm_catalog.json` +4%, `canada.json` **3.5×**; compact printing `twitter.json` +38%, `canada.json` **4.2×**. The only losing cell is `citm_catalog.json`'s compact printing (9.565 vs 10.02, about 4% slower) — yyjson's read-only copy path still has a slight edge on citm-like data dominated by long strings and integers with heavy indentation; on the huge-file shape of the same data RAW is already about 4% ahead.
* **The editable comparison also leads**: `ljson 1000 (reuse)` vs `yyjson 1000:mut:insitu_pool`, parse `twitter.json` **2.03×**, `citm_catalog.json` +7%; format / unformat are faster on `twitter.json` and `citm_catalog.json`, while `canada.json` format is 11% faster and unformat is roughly level. yyjson's `mut` requires an extra deep-copy conversion, while LJSON's reuse mode is natively editable.
* **The value of zero heap allocation**: the key point of this group is not just "fast", but that RAW and reuse modes do zero heap allocation inside the library during the loop, with stable latency and no jitter — more important than peak throughput for server-side message handling.

### 6.3 ARM Cortex-A53 (historical data, v3 era)

> Test platform: ARM64 board | CPU: ARM Cortex-A53 | OS: Linux-5.15<br>
> Test results: LJSON parses up to **475%** faster than cJSON and prints up to **2836%** faster; parses up to **131%** faster than RapidJSON and prints up to **147%** faster (times include file I/O)

![AARCH64-Linux test results](image/test_for_aarch64.png)

**Brief summary**

* Even on a low-end core like the Cortex-A53, LJSON's advantage over cJSON is actually **larger** (printing up to 28× faster), showing its optimizations work just as well on weak CPUs — what it saves are real instructions and memory accesses.
* It also holds a steady advantage over RapidJSON (up to 1.3× faster parsing, 1.5× faster printing).
* This group **includes file I/O time**, so the percentages are diluted by I/O.

### 6.4 Intel i7-10700 (historical data, v3 era)

> Test platform: PC | CPU: Intel i7-10700 | OS: Ubuntu 18.04 (VirtualBox)<br>
> Test results: LJSON parses up to **560%** faster than cJSON and prints up to **3184%** faster; parses up to **75%** faster than RapidJSON and prints up to **133%** faster (times include file I/O)

![x86_64-Linux test results](image/test_for_x86_64.png)

**Brief summary**

* On desktop-class x86, the print advantage over cJSON reaches **31×**, the parse advantage **5.6×**.
* Over RapidJSON, 75% faster parsing and 33% faster printing (note this group **includes file I/O**, which dilutes the gap).
* This group also included C++ libraries such as JsonCpp and nlohmann for comparison.

### 6.5 Numeric Conversion Performance

**Test method**

```sh
make O=obj
./benchmark/benchmark.sh obj
./benchmark/benchmark.sh obj atod
```

**Test environment**

> Test platform: PC | CPU: Intel i7-1260P | OS: Debian 13 (VMWare 26H1) | LJSON v5.0.6<br>
> Test platform: PC | CPU: Intel i7-1260P | OS: Windows 11 (MSVC 2026) | LJSON v5.0.6<br>
> Test command (dtoa): `./jnum_test <num> 10000000` # ten million iterations<br>
> Test command (atod): `./jnum_test a <num> 10000000` # ten million iterations

![Numeric string conversion test results](image/test_for_ldouble.png)

**How the chart is computed**

* `100% = 1×`; `speedup = baseline time / algorithm time × 100%`. The top row uses `snprintf` as the baseline for `ldouble` / `grisu2` / `dragonbox`; the middle row uses `snprintf`, `grisu2`, and `dragonbox` as baselines for `ldouble`; the bottom row uses `strtod` as the baseline for `jnum_atod`.
* Each bar is the arithmetic mean of all individual-case speedups in the same A~J group. Group definitions are in the note at the very bottom of the chart: `d` is the number of significant digits of the mantissa (excluding leading 0 and the decimal point), `e` is the input's decimal exponent.
* In the raw logs, the second percentage on the `grisu2` / `dragonbox` lines is `ldouble time / current algorithm time`; the middle row takes its reciprocal to show `ldouble`'s speedup over those algorithms.
* The Linux / Windows subplots in the same row share one vertical-axis scale. Above **80×** in the top row and **5×** in the middle row, the speedup represented per axis unit grows by 10×; the bottom atod row uses a uniform linear scale. Bars are labeled with the multiple (double font size), the axis is labeled in percentages, and the compression note sits in the top-right of each subplot.
* The middle row has a shared **80× virtual-pointer ceiling**, which is not the same as the top row's 80× compression threshold: this is a hard cut on bar height, not a scale switch. If the 267.9× Windows E bar were drawn at its true height, it would flatten the 0~5× main observation area (`ldouble` vs grisu2 / dragonbox). That bar is therefore cut at the ceiling with a break mark and an up arrow on top, while the true value is still labeled. Both columns use the same scale, so the virtual pointer does not affect cross-system comparison.

**Test conclusions**

| Comparison | Linux: individual case / group mean | Windows: individual case / group mean |
|------|---------:|---------:|
| `ldouble` vs `snprintf` | `9.7~86.3×` / `12.2~58.9×` | `16.0~392.5×` / `19.9~267.9×` |
| `grisu2` vs `snprintf` | `1.2~65.0×` / `6.7~39.8×` | `1.9~230.8×` / `11.0~175.3×` |
| `dragonbox` vs `snprintf` | `6.8~61.4×` / `9.4~40.0×` | `12.2~241.5×` / `15.0~175.8×` |
| `ldouble` vs `grisu2` | `0.9~16.7×` / `1.4~4.1×` | `1.0~14.3×` / `1.4~3.8× `|
| `ldouble` vs `dragonbox` | `0.9~3.1×` / `1.3~1.7×` | `0.9~2.6×` / `1.2~1.6×` |
| `jnum_atod` vs `strtod` | `2.2~18.9×` / `4.5~15.8×` | `3.4~19.1×` / `4.3~18.0× `|

**Details visible in the chart** (one canvas, 6 subplots: 2 columns × 3 rows):

* **Top row — dtoa vs `snprintf`**: `ldouble` (blue), `grisu2` (orange), `dragonbox` (green), 3 tight bars per group. On both systems, `ldouble` is the tallest bar in all 10 groups. Windows E group mean reaches **267.9×** (best individual case **392.5×**) because MSVC's `snprintf` is relatively slower on extreme exponents.
* **Middle row — ldouble vs other algorithms**: 3 bars per group show `ldouble`'s speedup over `snprintf`, `grisu2`, and `dragonbox`. The best group-mean advantages are **4.1×** over `grisu2` (Linux E) and **1.7×** over `dragonbox` (Linux I); a few individual cases are slightly below 1×. The out-of-range Windows E bar is drawn at the virtual-pointer height to keep the 0~5× comparison readable.
* **Bottom row — atod vs `strtod`**: 1 `jnum_atod` bar per group. H/I tiny values and subnormal groups are strongest (Linux group means **14.3~15.8×**, Windows **17.4~18.0×**), the integer J group weakest (**4.3~4.5×**).

## 7. Why LJSON Is So Fast: A Code-Level Deep Dive

This chapter answers one question: **with no SIMD, no inline assembly, and pure C99, where does LJSON's performance come from?**

The answer: **it is not one "silver bullet", but twenty-some techniques that each contribute only a few percentage points, stacked in the right layers; the single biggest one is replacing the entire data model for RAW mode.** Each item is explained below against the latest source.

Reading advice: start with [7.2 The Optimization Hierarchy](#72-the-optimization-hierarchy-where-the-gains-come-from) and [7.3 Amdahl's Law](#73-amdahls-law-why-pick-the-right-path-first) to see the layers of gains, then [7.4 Algorithms and Frameworks](#74-algorithms-and-frameworks-mode-matrix-and-coordinate-index-tape) through [7.13 Zero Copy](#713-zero-copy-and-coordinates-that-do-not-modify-the-original-string) for the "structural" moves, and finally [7.15 Fast Integer Division](#715-fast-integer-division-turn-division-into-multiplication) onward for "instruction-squeezing" details; [7.20 The Complete Optimization Checklist](#720-the-complete-optimization-checklist) works as an index at any time.

### 7.1 Methodology: Measure → Analyze → Optimize → Verify

Every optimization in LJSON follows a closed loop, rather than "someone heard this was faster so it got added":

```
   ┌──────────┐    ┌──────────┐    ┌──────────┐    ┌──────────┐
   │ Measure  │───►│ Analyze  │───►│ Optimize │───►│  Verify  │
   │ Profile  │    │ Analyze  │    │ Optimize │    │  Test    │
   └──────────┘    └──────────┘    └──────────┘    └────┬─────┘
        ▲                                               │
        └─────────────── roll back if it misses ────────┘
```

**The "verify" step left several real traces in LJSON** — all evidence of measurements overturning assumptions:

| Assumed approach | Measured conclusion | Handling in the source |
|--------------|----------|--------------|
| Manual loop unrolling must be faster | It was **slower under MSVC** in early builds; recent measurements show **gains on both gcc and MSVC** | Dropped the `#if defined(_MSC_VER)` special case: `JSON_MANUAL_LOOP_UNFOLD 1` on both, still switchable with `-D...=0` |
| All JSON5 features on is "more complete" | **One extra check per character fetch** on the hot path | Off by default, enable it yourself if needed |
| Pre-allocating with local variables is faster | `json_sax_print_value` handled the same way as `_json_print_value_format` got slightly slower | Keep the two distinct implementations |

**The techniques not used are deliberate trade-offs too**: SIMD, inline assembly, computed goto, compiler-specific attributes (flatten / hot / cold), and endianness-dependent 8-byte packed writes do not appear in the source. Performance is built on algorithms, data structures, and standard C, so it is equally fast and equally maintainable on every architecture.

### 7.2 The Optimization Hierarchy: Where the Gains Come From

Performance gains are **layered**: the higher the layer, the larger the gain and the earlier you should do it:

```
Large gain ─────────────────────────────────────────────────► Small gain

  Algorithms/DS  ►  Space for time  ►  Precision for speed  ►  Memory hierarchy  ►  Fewer allocs  ►  CPU microarch  ►  Compiler  ►  Micro-opt
   10x~1000x        2x~100x            2x~50x                2x~10x               1.5x~5x          1.5x~4x          1.1x~2x      <1.1x
```

**Every LJSON technique sits on a definite layer:**

| Layer | Typical gain | LJSON's corresponding technique | Section |
|------|---------:|------------------|:----:|
| **Algorithm / framework choice** | 10×~1000× | **8 parse modes × print modes matrix** (pick the right path), coordinate-index tape | 7.4 |
| **Algorithm / data structure** | 10×~1000× | In-house **ldouble** numeric conversion algorithm | 7.19 |
| **Space for time** | 2×~100× | Lookup tables, memory-pool **over-allocation**, print buffer's **64 extra bytes** | 7.9 7.12 7.14 |
| **Precision for speed** | 2×~50× | ldouble's 17-digit precision and shortest-representation trade-off | 7.19 |
| **Memory hierarchy** | 2×~10× | 32-byte `json_object`, 8-byte `rjson_object`, contiguous `json_items` array, small lookup tables | 7.10 7.14 |
| **Fewer dynamic allocations** | 1.5×~5× | Bump memory pool, in-place string reuse, zero-heap-allocation loops | 7.12 7.13 |
| **CPU microarchitecture** | 1.5×~4× | `likely/unlikely` branch prediction, manual loop unrolling, **local `cur` variable**, hot/cold splitting, independent index unrolling | 7.5 7.6 7.8 7.17 |
| **Compiler** | 1.1×~2× | Compile-time config switches, `static inline`, `__attribute__((always_inline))`, shift/mask macros | 7.10 7.17 |
| **Micro-optimization** | <1.1× | Bitfield reuse, single fixed-length `memcpy`, fast integer division | 7.10 7.15 7.16 |

**The most important information in this table is in the top two rows**: LJSON's biggest gains come from the **framework layer (choosing the right mode)** and the **algorithm layer (ldouble)**, not from low-level micro-optimizations.

With RAW mode added, the top two rows of the hierarchy gain one more item: the coordinate-index tape belongs to the **algorithm / data structure** layer, alongside the mode matrix and ldouble, as the layer with the largest gains.

**The most important information in this table is in the top two rows**: the biggest gains come from the **framework layer (choosing the right mode)**, the **data model layer (tape)**, and the **algorithm layer (ldouble)**, not from low-level micro-optimizations.

### 7.3 Amdahl's Law: Why Pick the Right Path First

Amdahl's law: if some part accounts for a fraction $p$ of the total time and is sped up by $S$, the overall speedup is

$$Speedup = \frac{1}{(1-p) + p/S}$$

| Hotspot fraction $p$ | Speedup $S=2$ | Speedup $S=10$ | Speedup $S=\infty$ |
|:---:|:---:|:---:|:---:|
| 10% | 1.05× | 1.09× | 1.11× |
| 50% | 1.33× | 1.82× | 2.0× |
| 90% | 1.82× | 5.26× | **10.0×** |

**Conclusion: optimizing code that accounts for 10% gives only 11% overall improvement even if you make it infinitely fast.**

That is exactly why LJSON prioritizes "framework, data model, and memory strategy". Measured evidence (twitter huge file, from [6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files) Table 1):

```
Mode 1 → Mode 2: change memory strategy (malloc → pool)        903 ms → 377 ms   2.4×
Mode 2 → Mode 3: change copy strategy (copy → in-place reuse)  377 ms → 280 ms   1.35×
Mode 3 → Mode 8: change data model (linked tree → tape)        280 ms → 190 ms   1.47×
```

The three changes progressively remove "the fixed framework overhead per value", for a cumulative **4.75×** — that is "optimize the biggest fraction first".

### 7.4 Algorithms and Frameworks: Mode Matrix and Coordinate-Index Tape

The 8 parse modes × print modes matrix LJSON offers (see Chapter 3) is itself the single biggest performance gain.

**Three orthogonal switches determine seven modes**

```
┌─ Build a DOM tree? ───── DOM (1/2/3/4/5)     vs SAX (6/7)
├─ Where does memory come from? ─ malloc (1/4)  vs pool (2/3/5)
└─ Where is data read from? ──── in-memory string (1/2/3/6) vs file stream (4/5/7)
```

**The layer where you choose determines the ceiling**:

| Decision | What it affects | Magnitude |
|------|-----------|------|
| DOM vs SAX | Whether the whole tree is built (N allocations + N list links) | Several times |
| malloc vs pool | Cost per allocation (hundreds of ns vs one instruction) | 2× |
| Copy vs in-place reuse | One malloc + memcpy per string | 30% |
| File stream vs full read | Peak memory (GB level vs KB level) | Several orders of magnitude less memory |

**The print side is the same**: "build a DOM then print" vs "SAX direct print" differs by the construction and destruction of the whole tree. Hence the default advice in 3.3 Mode Selection Guide — **parse with mode 3, print with SAX direct**.

**RAW's core is the coordinate index (tape)**, defined in `json.h`:

```c
typedef struct {
    uint32_t keyval; /* type:4, provided:1, escaped:1, value:26 */
    uint32_t offset;

#define RJSON_TYPE_GET(obj)         ((obj)->keyval & 0xfu)
#define RJSON_PROVIDED_GET(obj)     ((obj)->keyval >> 4 & 0x1u)
#define RJSON_ESCAPED_GET(obj)      ((obj)->keyval >> 5 & 0x1u)
#define RJSON_VALUE_GET(obj)        ((obj)->keyval >> 6 & 0x3ffffffu)
} rjson_object;                 /* 8 bytes */

typedef struct {
    uint32_t size;          /* number of allocated object units */
    uint32_t offset;        /* number of used object units */
    rjson_object *ptr;      /* object head pointer */
    rjson_mem_t mems[2];    /* mems[0] original string; mems[1] edited strings */
} rjson_dom_t;
```

Compared with a "linked tree", it removes four kinds of overhead:

| Linked tree | Coordinate tape |
|--------|-----------|
| 32 bytes + pointer chasing per node | **8 bytes** per item, sequential scan of a contiguous array |
| One allocation per node | One allocation for the whole tape, reused afterwards |
| Strings copied or rewritten in place | Only `(offset, value)` recorded, original string read-only |
| Containers need list head, count, end item | Container item's `value` stores the direct child count, `offset` stores the tape end index, **no end item needed** |

`rjson_parse_common` allocates the tape only on the first round and reuses `size`/`ptr` afterwards; `_rjson_parse_value` writes the tape sequentially, `_rjson_print_format` / `_rjson_print_unformat` read it sequentially — both parsing and printing are **one sequential streaming scan**, with no pointer chasing.

### 7.5 Hot/Cold Splitting and Two-Stage String Parsing

This is the **most typical, and most easily miswritten**, class of optimization in LJSON. The principle is one sentence:

> **Split out the rarely-run part (as a non-`inline` function), and make the frequently-run part smaller and `inline`.**

**Why?** A feature usually has a "fast branch" and a "slow branch" (e.g. strings "with escapes / without escapes", memory "current block fits / need a new block"). Write them as one big function and:

* The function grows and **likely cannot be inlined**, so every call pays function-call overhead;
* The cold branch's code **occupies the hot path's instruction cache (i-cache)**, pushing out the genuinely high-frequency code;
* The cold branch's extra branches **disturb the branch predictor** and hurt register allocation.

Split them apart and the hot branch becomes small enough to `inline`, while the cold branch is "moved out" of the hot path and costs a function call only when actually needed.

**Two ways to write it**

When one feature has hot/cold branches, LJSON splits it in one of these two ways:

**① The complete function is `inline` and contains the hot branch directly; the cold branch is a separate non-`inline` function called by the complete function**

```
Call site ──► [inline] complete function (contains hot branch)
                │
                └─(rare)─► [non-inline] cold branch function
```

**② The hot branch is its own `inline` function; on failure (or "not finished"), it calls the complete function or the cold branch function**

```
Call site ──► [inline] hot branch function ──(failure)──► [non-inline] complete function / cold branch function
```

Way ② is the structure of "two-stage string parsing" in this chapter — the full source analysis follows later in the same section.

**Three instances in LJSON**

| Feature | Hot version (inline, contains hot branch) | Cold version (non-inline, separate function) | Hot version's trait |
|------|------------------------------|------------------------------|--------------|
| Print string | `_json_print_string` | **`_json_print_escape_string`** | The non-escape part of string printing is `inline`; the escape case is a separate function |
| Parse string | `_json_parse_string_quick` | **`_json_parse_string_reuse`** / **`_json_parse_string_rapid`** (or `_json_parse_string`) | The non-escape part of string parsing is `inline`; the escape case is a separate function |
| Parse value (allocate object memory) | `pjson_memory_alloc` | **`pjson_memory_alloc_block`** | Allocating from the current block is the common case; allocating a new block is rare |

**① Print string: non-escape `inline`, escape as a separate function**

```c
/* Hot version: static inline, with the "no escape characters" fast path written directly inside */
static inline int _json_print_string(json_print_t *print_ptr, const char *val,
                                     json_strinfo_t *info, size_t addi_size)
{
    if (likely(!info->escaped)) {          /* ★ hot branch: no escapes, one memcpy does it */
        char *cur = NULL;
        size_t len = info->len;
        _PRINT_PTR_REALLOC(len + 3 + addi_size);
        cur = print_ptr->cur;
        *cur++ = '\"';
        memcpy(cur, val, len);
        cur += len;
        *cur++ = '\"';
        print_ptr->cur = cur;
        return 0;
    }

    /* Cold branch: escape handling (per-character scan, \uXXXX conversion), a separate non-inline function */
    return _json_print_escape_string(print_ptr, val, info, addi_size);
}

/* Cold version: static (non-inline), does not take up the hot path's instruction cache */
static int _json_print_escape_string(json_print_t *print_ptr, const char *val,
                                     json_strinfo_t *info, size_t addi_size)
{
    ...                                    /* 8-way unrolled scan + per-character escaping */
}
```

The vast majority of JSON strings have no escape characters, so `likely(!info->escaped)` almost always hits: the whole print degrades to "add two quotes + one `memcpy`", and the large block of escape-handling code **never enters the hot path**.

**② Parse string: non-escape `inline`, escape handed to the complete function**

```c
/* Hot version: INLINE_ATTR = __attribute__((always_inline)), handles only "closes normally at the first special character" */
INLINE_ATTR
static inline int _json_parse_string_quick(json_parse_t *parse_ptr,
    char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    ...                                    /* 8-way independent-index unrolled scan yields len and c */
    if (likely(c == end_ch)) {              /* ★ hot branch: normal closing */
        *ppstr = ptr;                       /* set the result pointer = success */
        pinfo->escaped = 0;
        pinfo->len = len;
        _UPDATE_PARSE_OFFSET(len);
        return len;                        /* >= 0: fast path completed independently */
    }
    /* Cold branch: hand len as the breakpoint to the full-featured implementation to continue */
    return parse_ptr->parse_string(parse_ptr, len, end_ch, ppstr, pinfo, mgr);
}

/* Cold version: static (non-inline), handles escapes, \uXXXX, file chunk reads, and other complete cases */
static int _json_parse_string_reuse(json_parse_t *parse_ptr, int poffset, ...)
```

Call site (parsing a key in `_json_parse_value_rapid`):

```c
    if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                 &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
        goto err;
    }
```

> Key point: `parse_ptr->parse_string` **works perfectly on its own** — remove the `quick path` entirely and parsing still works, just slower. The fallback happens inside `quick`, so the call site only checks whether the return value is `< 0`.
> In other words **the quick path is purely a performance optimization layer, with correctness backed by the full-featured version**.

**③ Parse value allocation: current-block allocation `inline`, new block as a separate function**

```c
/* Hot version: static inline, most allocations complete inside the current block */
static inline void *pjson_memory_alloc(size_t size, json_mem_mgr_t *mgr)
{
    if (likely((mgr->cur_node->cur - mgr->cur_node->ptr) + size <= mgr->cur_node->size)) {
        void *p = mgr->cur_node->cur;      /* ★ hot branch: just add to the pointer */
        mgr->cur_node->cur += size;
        return p;
    }
    return pjson_memory_alloc_block(size, mgr);   /* cold branch: current block is full */
}

/* Cold version: static (non-inline), malloc a new block and link it in */
static void *pjson_memory_alloc_block(size_t size, json_mem_mgr_t *mgr) { ... }
```

Parsing one JSON allocates thousands of objects, and "the current block still has room" is the overwhelming majority; only when a block is exhausted is a real `malloc` needed. Splitting the latter into a separate function leaves the hot path as one `inline` pointer addition.

**How to choose between the two ways**

| Criterion | Choose ① (complete function inline, cold branch outsourced) | Choose ② (hot branch inline, fall back on failure) |
|----------|:---:|:---:|
| Can the hot branch complete the whole feature independently? | Yes (only the result differs) | No (may "scan halfway and find something wrong") |
| Does the cold branch need the hot branch's intermediate result? | No | Yes (e.g. `len` breakpoint to continue scanning) |
| Typical example | Print string, memory block allocation | Parse string (quick path) |

In one sentence: **use ① when it can be done in one branch, ② when it may "not finish and need finishing"**.

**One-shot dispatch: two implementations of the same feature**

What we just discussed is **hot/cold branch separation inside one implementation**. LJSON has another kind of separation: **two implementations of the same feature** (one optimized for in-memory strings, one supporting file-stream chunk reads), preventing "making the general implementation complex to accommodate the slow scenario, which then slows down the fast scenario".

`json_parse_t` holds three function pointers, chosen **once** in `json_parse_common`; afterwards every call is a direct jump with zero checks:

```c
typedef struct _json_parse_t {
    void (*skip_blank)(struct _json_parse_t *parse_ptr);
    int (*parse_string)(struct _json_parse_t *parse_ptr, int poffset,
        char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr);
    int (*parse_value)(struct _json_parse_t *parse_ptr, json_object **root);
} json_parse_t;
```

| Feature | General version (supports file-stream chunk reads) | In-memory version (all data in memory) |
|------|--------------------------|----------------------|
| Skip whitespace | `_skip_blank` | `_skip_str_blank` (internally goes through `_skip_blank_rapid`) |
| Parse string | `_json_parse_string` | `_json_parse_string_rapid` / `_json_parse_string_reuse` |
| Parse value | `_json_parse_value` | `_json_parse_value_rapid` |

The in-memory version drops the `_get_parse_ptr` check of "is there enough data, should we read another chunk", can take a pointer directly with `parse_ptr->str + offset`, and can be safely `inline`d. One sentence for the two kinds of separation: **hot/cold branches inside one implementation** make the hot branch small enough to inline; **different implementations** keep the slow scenario's (file stream) compatibility logic from slowing down the fast scenario (all in memory).

This is an extension of the "hot/cold splitting" idea **inside a single function**, and the most critical trick in LJSON's string parsing.

**Idea: the vast majority of JSON strings have no escape characters.** So the "no escape" case is pulled out into a small **`always_inline`** function that runs first; only when it fails to complete (meaning escapes, special characters, file boundaries, etc.) does it fall back to the full-featured general version.

```c
INLINE_ATTR                                  /* __attribute__((always_inline)) */
static inline int _json_parse_string_quick(json_parse_t *parse_ptr,
    char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *str = NULL, *bak = NULL, *ptr = NULL;
    char c = '\0';

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    str = parse_ptr->str + parse_ptr->offset;
    bak = str;

    /* ① Scan all the way to the first "special character" (8-way independent-index unrolling) */
#if JSON_MANUAL_LOOP_UNFOLD
    const unsigned char *s = (const unsigned char *)str;
    while (1) {
        if (unlikely(_is_special_char(s[0]))) {         break; }
        if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
        ... /* 8 independent indexes in total */
        s += 8;
    }
    str = (char *)s;
    c = *str++;
#else
    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
    }
#endif

    int len = (int)(str - bak - 1);
    if (likely(c == end_ch))
    {
        /* ② Only after confirming normal closure is a result actually produced */
        if (parse_ptr->reuse_flag) {
            ptr = bak;                                   /* reuse mode: point at the original buffer in place */
        } else {
            if (unlikely((ptr = (char *)_parse_alloc(parse_ptr, len + 1, mgr)) == NULL)) {
                JsonErr("malloc failed!\n");
                return 0;                                /* failure */
            }
            memcpy(ptr, bak, len);
        }
        ptr[len] = '\0';
        *ppstr = ptr;                                    /* ★ set the result pointer */
        pinfo->escaped = 0;
        pinfo->len = len;
        _UPDATE_PARSE_OFFSET(len);
        return len;                                      /* return length (>= 0, success) */
    }

    return parse_ptr->parse_string(parse_ptr, len, end_ch, ppstr, pinfo, mgr);
}
```

**The call site looks like this** (three places in `_json_parse_value_rapid`: key, special-quote key, string value; one is shown here):

```c
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
```

**Understand these lines and you understand the design**

1. The `quick path` **runs first**: 8-way independent-index unrolling scans to the first special character; `len` is the scanned length, `c` is that character.
2. `likely(c == end_ch)` — the vast majority of strings close normally, so the fast path **completes independently**: reuse/copy, set `*ppstr` and `pinfo`, `return len`.
3. Otherwise `return parse_ptr->parse_string(parse_ptr, len, ...)` — **the part already scanned by the fast path is not wasted**; `len` is handed to the complete implementation as a breakpoint to continue scanning.
4. The call site has just one `unlikely(... < 0)` check: it explicitly tells the compiler "failure is rare", moving error handling out of the fall-through path.

**Why is this faster?**

| Benefit | Explanation |
|------|------|
| **Extremely small fast path** | The `quick path` is only "scan + one allocation + one memcpy"; inlined with `always_inline`, there is almost no function boundary |
| **Slow path does not pollute i-cache** | Escape handling, `\uXXXX` to UTF-8 (including `utf16_literal_to_utf8`), file chunk reads, and other complex code live in **separate functions**, not in the hot path's instruction cache |
| **Branch-prediction friendly** | `unlikely` makes the CPU almost always predict the fast path correctly |
| **Zero redundant checks** | The fast path has no "handle escapes" branch at all — not even the check |

**`parse_ptr->parse_string` is fully functional on its own** — this matters:

* It is a **function pointer**, bound in `json_parse_common` by scenario to one of three implementations: `_json_parse_string` (file stream) / `_json_parse_string_rapid` (pool) / `_json_parse_string_reuse` (in-place reuse).
* Even if you remove the `quick path` entirely and only call `parse_ptr->parse_string`, parsing is **fully correct**, just slower.
* On the SAX parse path it is bound to `_json_sax_parse_string`.

In other words: **the `quick path` is purely a performance optimization layer, not a functional layer.** This "fast path first + complete path as fallback" structure guarantees performance optimizations never sacrifice correctness — because correctness is backed by the full-featured version.

**The other two call sites** (special-quote key and string value; only the target field and memory manager differ):

```c
            end_ch = ':';
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
```

```c
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &item->value.vstr, &item->istr, &parse_ptr->mem->str_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
```

The RAW side has a structurally identical `_rjson_parse_string_quick`, whose fast path writes the tape with `RJSON_SET2(item, type, len)` and `item->offset = bak - base`, and on failure hands `len` as a breakpoint to `_rjson_parse_string` to continue scanning. **quick is purely a performance optimization layer, with correctness backed by the full-featured version** — remove quick entirely and parsing is still fully correct.

### 7.6 Local Variables and Register Residency

Moving struct members into local variables is the prerequisite for the compiler to put hot data in registers. `_rjson_parse_value` localizes the whole set of cursors right at the start:

```c
rjson_object *dom_ptr = dom->ptr;
uint32_t dom_size = dom->size;
uint32_t dom_offset = 0;

rjson_mem_t *orig = &dom->mems[0];
const char *base = orig->str;
const char *str = orig->str + orig->offset;
const char *end = orig->str + orig->size;

uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF];
uint32_t *item_array = stack_array;
rjson_object *item = NULL, *parent = NULL;
uint32_t item_offset = 0, parent_offset = 0;
char end_ch = '\0', parent_ch = '\0';
int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;
int len = 0, count = 0;
json_type_t type = JSON_NULL, parent_type = JSON_NULL;
bool retry = true;
```

The main loop then consists entirely of register-resident `str += len + 1;`, `dom_offset++`, `++count`, with no repeated loading of `offset/size/ptr` from the `dom` / `orig` structs. The same technique on the print side is `cur` and `item_count` local to `_json_print_value_format`, and on the RAW print side the local `cur` / `end` / `dom_cnt`.

`print_ptr->cur` is **a struct member, in memory**; `cur` is **a local variable, which the compiler almost always keeps in a register**. A typical operation during printing is `memcpy(cur, "null", 4); cur += 4;`: with the struct member, each write is "read memory → write memory → write back to the member", and the compiler cannot be sure it won't be modified through another pointer (alias analysis); with a local copy, everything advances in a register and is synchronized only when necessary.

`item_array` stores only **uint32_t indexes** (4 bytes/level) rather than parent object pointers, and `count` is also a local register variable: before pushing, the running count is written into the parent container item's `value`; on popping it is read back from the popped parent item, so growth requires no traversal to refresh any pointers.

### 7.7 Scenario Tuning: Probability Layering of Whitespace and Separators

Whitespace handling is the most typical example of "write different implementations for different scenarios". In real JSON, a key is most likely followed by 0 or 1 space, while indentation after a container can be a very long continuous run; using one scanning strategy for both is wasteful.

The layering in `json.c` (in effect when `JSON_PARSE_SKIP_COMMENT` is off):

```c
static inline uint32_t _skip_blank_rapid(const unsigned char *str)
{
    const unsigned char *bak = str;
    uint32_t cnt = 0;
#if JSON_MANUAL_LOOP_UNFOLD
    while (1) {
        if (!IS_BLANK(str[0])) { str += 0; break; }
        if (!IS_BLANK(str[1])) { str += 1; break; }
        ... /* 8 independent indexes in total */
        str += 8;
    }
#endif
    cnt = (uint32_t)(str - bak);
    /* when JSON_PARSE_SKIP_COMMENT is on there is a comment loop here */
    return cnt;
}

static inline uint32_t _skip_small_blank_rapid(const unsigned char *str)
{
    if (!IS_BLANK(str[0]))
        return 0;
    else if (!IS_BLANK(str[1]))
        return 1;
    else
        return _skip_blank_rapid(str + 1) + 1;
}
```

| Call site | What it uses | Rationale |
|--------|--------|------|
| Before/after key and colon, before the value after a colon | `_skip_small_blank_rapid` | Overwhelmingly 0/1 spaces, two register checks return directly |
| After a comma, after a container opens, comment loop | `_skip_blank_rapid` | Indentation runs can be long, 8-way batch is optimal |
| Comment support enabled | A macro maps `_skip_small_blank_rapid` straight to `_skip_blank_rapid` | Comment handling cannot skip the full scan |

Separators are layered by probability in the same way. `next4` in `_rjson_parse_value` puts the highest-probability comma first in the switch, closing brackets follow through fallthrough, and only other characters reach the default that "skips whitespace once and retries":

```c
next4:
    switch (*str) {
    case ',' :
        str += 1;
        str += _skip_blank_rapid((const unsigned char *)str);
#if !JSON_PARSE_LAST_COMMA
        goto next2;
#else
        if (likely(*str != parent_ch))
            goto next2;
        FALLTHROUGH_ATTR;
#endif
    case ']': case '}':
        if (likely(*str == parent_ch)) {
            str += 1;
            RJSON_VALUE_SET(parent, count);
            parent->offset = dom_offset;
            if (likely(item_depth > 0)) { ... goto next4; }
            else break;
        }
        FALLTHROUGH_ATTR;
    default:
        if (likely(retry)) {
            str += _skip_blank_rapid((const unsigned char *)str);
            retry = false;
            goto next4;
        }
        ...
    }
```

`parent_ch` caches the closing character of the current level, and `retry` guarantees "skip whitespace and retry" happens at most once per round. The editable DOM's `_json_parse_value_rapid` uses the same structure. The colon is likewise checked directly with `*str != ':'` before considering whitespace, so the common case passes with one comparison.

### 7.8 Data Decorrelation: Independent Index Unrolling

Sequential-dependent `c = *str++; if (unlikely(_is_special_char(c))) break;` forms a load-compare chain that the CPU cannot parallelize; switching to **mutually independent indexed-index lookups** lets the compiler and out-of-order core issue multiple loads and lookups at once, which is convenient for the compiler to optimize in parallel:

```c
const unsigned char *s = (const unsigned char *)str;
while (1) {
    if (unlikely(_is_special_char(s[0]))) {         break; }
    if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
    if (unlikely(_is_special_char(s[2]))) { s += 2; break; }
    ...
    if (unlikely(_is_special_char(s[7]))) { s += 7; break; }
    s += 8;
}
str = (const char *)s;
```

`_skip_blank_rapid`'s 8-way `IS_BLANK(str[k])` works the same way; behind both `_is_special_char` / `_is_escape_char` is a 256-entry LUT, so the decision and the mapping complete in one lookup. This keeps the "control overhead amortized over 8 bytes" benefit of manual loop unrolling while removing the serial dependency of pointer increments — key to string and indentation scans approaching memory bandwidth.

Note that `INLINE_ATTR` (`__attribute__((always_inline))`) is used only on quick paths, while complete paths stay ordinary `static` functions — code size and i-cache footprint stay under control as well.

### 7.9 Print Hot Path: Local cur + SYNC Macros + 64 Extra Bytes

These are the three most critical tricks on the print side, and they fit together tightly. First the skeleton of `_json_print_value_format`:

```c
static int _json_print_value_format(json_print_t *print_ptr, json_object *json)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *parent = NULL;
    struct json_list *first = NULL;
    const char *brackets[2] = {"[]", "{}"};
    char rbracket = '\0';
    char *cur = print_ptr->cur;                    /* ★① local copy */
    int item_count = print_ptr->item_count;        /* ★① local copy */
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    _PRINT_PTR_REALLOC_SYNC(0);
    goto next2;

next1:
    if (parent->ikey.type == JSON_OBJECT) {
        _PRINT_ADDI_FORMAT_SYNC(print_ptr, item_depth + 1);   /* ★② call that needs syncing */
        if (json->ikey.len) {
            _JSON_PRINT_STRING_SYNC(print_ptr, json->key, &json->ikey);
            memcpy(cur, ":\t", 2); cur += 2;                  /* ★③ no sync, write cur directly */
        } else {
            ...
        }
    }
    ...

next2:
    switch (json->ikey.type) {
    case JSON_NULL:
        memcpy(cur, "null", 4); cur += 4;                     /* ★③ */
        break;
    case JSON_BOOL:
        if (json->value.vnum.vbool) {
            memcpy(cur, "true", 4); cur += 4;
        } else {
            memcpy(cur, "false", 5); cur += 5;
        }
        ...
    }
    ...
    print_ptr->cur = cur;   // store the pointer              /* ★④ write back at the end */
```

**① Why copy `print_ptr->cur` into a local `cur`?**

`print_ptr->cur` is **a struct member, in memory**; `cur` is **a local variable, which the compiler almost always keeps in a register**.

A typical operation during printing is `memcpy(cur, "null", 4); cur += 4;`:

* With `print_ptr->cur`: each write is "read memory → write memory → write back to the member", and the compiler cannot be sure `print_ptr->cur` won't be modified through another pointer (alias analysis), so it may reload repeatedly.
* With `cur`: everything advances in a register, synchronized only when necessary.

Likewise `item_count` is copied into a local variable — it does `++` for every printed object, making it the second hottest data.

**② `_XXX_SYNC` macros: synchronize only around calls that may realloc**

Since `cur` is a copy, calls to functions that internally change `print_ptr->cur` must write back first and read back afterwards. That is what the four `SYNC` macros do:

```c
#define _PRINT_ALLOC_ADDI_SIZE      64

#define _PRINT_PTR_REALLOC_SYNC(nz)             do {                              \
    print_ptr->cur = cur;                                                         \
    print_ptr->item_count = item_count;                                           \
    if (unlikely(GET_BUF_FREE_SIZE(print_ptr) < (nz + _PRINT_ALLOC_ADDI_SIZE)     \
        && print_ptr->realloc(print_ptr, nz + _PRINT_ALLOC_ADDI_SIZE) < 0))       \
        goto err;                                                                 \
    cur = print_ptr->cur;                                                         \
    item_count = print_ptr->item_count;                                           \
} while(0)
```

The four `SYNC` macros (`_PRINT_PTR_REALLOC_SYNC` / `_PRINT_ADDI_FORMAT_SYNC` / `_JSON_PRINT_STRING_SYNC` / `_JSON_PRINT_BINARY_SYNC`) all have the same structure:

```
Write back print_ptr->cur (and item_count)
  → call a function that may realloc
  → read back print_ptr->cur (and item_count)
```

After `realloc` the buffer may have moved entirely, so the pointer **must** be read back — that is exactly what syncing means.

**③ Writes that need no sync: operate directly on `cur`**

Fixed-size small writes like `memcpy(cur, "null", 4); cur += 4;`, `*cur++ = ' '`, `memcpy(cur, ":\t", 2);` rest on the premise "the buffer still has space" (guaranteed by the preceding `SYNC`), so they bypass `print_ptr` entirely and advance only in a register.

**④ `_PRINT_ALLOC_ADDI_SIZE` = 64: allocate 64 extra bytes, earn many check-free writes**

This is the finest point of the section. Notice the `SYNC` macro's condition is not "free space < nz", but:

```c
GET_BUF_FREE_SIZE(print_ptr) < (nz + _PRINT_ALLOC_ADDI_SIZE)     /* nz + 64 */
```

**Meaning: whenever free space falls below 64 bytes, growth is triggered — and growth asks for 64 extra bytes.**

Therefore:

* **After one growth, the buffer has at least 64 bytes of headroom**;
* The next several small writes (`"null"` 4 bytes, `"true"` 4 bytes, `":\t"` 2 bytes, indentation, commas ...) all **hit the "≥ 64 remaining" condition and skip the check and realloc entirely**;
* In other words: **"check on every write" becomes "check once every ~64 bytes"**.

A textbook case of **space for time**:

| Cost | Benefit |
|------|------|
| Ask for **64 extra bytes** on each growth (some may be unused at the end) | Many subsequent writes are **check-free, with no realloc call** |
| Wasted memory ≤ 64 bytes | Dozens of `GET_BUF_FREE_SIZE` comparisons and branches saved |

The number 64 is well chosen: **large enough** (covers the vast majority of consecutive small writes) yet **small enough** (far below the L1 cache line's waste tolerance, and no noticeable waste at the buffer tail).

**The three together**

```
local cur        → writes stay in a register throughout, saving N memory read-modify-writes
SYNC macros      → synchronize only at the 4 call sites that may actually realloc, zero overhead elsewhere
64 extra bytes   → turns "check every time" into "check once every ~64 bytes"
```

This is one direct reason LJSON printing reaches the **8 GB/s class** in compact throughput (see [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files)).

**RAW printing splits capacity checks into hot and cold too**: `rjson_print_common` reserves the whole safe capacity for unformat once before the loop (`L0 + E + 4N + 128`, a statically provable bound), so there is no check inside the loop; format keeps a per-value check because indentation cost grows with the square of the unknown maximum depth, and maintains the `(item_depth + 2)^2` term incrementally via `extra_size`:

```c
/* format: per-value check; extra_size equals 128 + (item_depth + 2)^2 */
size_t need_size = 0, extra_size = 128;
...
/* need_size = key_value + val_value + 128 + (item_depth + 2) * (item_depth + 2); */
need_size = key_value + val_value + extra_size;
if (unlikely((uint32_t)(end - cur) < need_size)) {
    print_ptr->size = print_ptr->size * 3 / 2;
    size_t used = cur - print_ptr->ptr;
    if (print_ptr->size < used + need_size)
        print_ptr->size = used + need_size + print_ptr->plus_size;
    char *new_ptr = (char *)json_realloc(print_ptr->ptr, print_ptr->size);
    ...
    cur = print_ptr->cur;
    end = new_ptr + print_ptr->size;
}
...
case JSON_STRING:
    *cur++ = '"';
    memcpy(cur, val_str, val_value);   /* copy the escaped sequence directly */
    cur += val_value;
    *cur++ = '"';
    break;
```

Everything inside the loop is `memcpy` / `*cur++`, with no per-character escaping and no fallback. Containers are checked for emptiness first (`val_offset == dom_cnt` writes `[]`/`{}` directly, without pushing); only non-empty ones push the parent container index into `item_array` and `continue`; the closing loop relies on `dom_cnt == parent_end`, so no `skip_comma`-style flags are needed. The format and unformat loops are separate and both carry `NOINLINE_ATTR`: without it gcc merges the two, letting formatting-indentation branches pollute the compact-print hot path and costing about **10%** of unformat throughput. Keeping two independent functions extends hot/cold splitting to the compilation-unit level.

### 7.10 Data Structures: The 32-Byte json_object and the 8-Byte rjson_object

```c
typedef struct {
    struct json_list list;   /*  8 bytes: list node */
    char *key;               /*  8 bytes: key (only children of JSON_OBJECT have one) */
    json_strinfo_t ikey;     /*  4 bytes: key information (contains the type!) */
    json_strinfo_t istr;     /*  4 bytes: string/binary value information */
    json_value_t value;      /*  8 bytes: value (union) */
} json_object;               /* 32 bytes total (64-bit systems) */
```

**Why 32 bytes?** (compressed from 40 bytes in v5.0.0, which improved parse speed by 5%~10%)

* **32 is a power of two and exactly half a cache line**: two objects are 64 bytes (1 cache line), four are 128 bytes, aligning with cache lines and common prefetch granularity.
* **Object size directly determines how many nodes fit in cache**: 32 bytes means 25% more nodes in the same cache capacity, significantly reducing cache misses when walking the list.

**The bitfield trick: where is the type hidden?**

```c
typedef struct {
    uint32_t type:4;      /* json object type — the type takes no separate field! */
    uint32_t escaped:1;   /* whether it contains characters needing escaping */
    uint32_t alloced:1;   /* whether it was heap-allocated (used by SAX interfaces) */
    uint32_t len:26;      /* string length, max 67108863 */
} json_strinfo_t;         /* only 4 bytes */
```

The neatest point: **the object's type does not occupy a separate field; it is packed into `ikey`'s 4-bit bitfield**. `ikey` already has to store key information, so borrowing bits for `type` saves the space of an entire enum field. This is one of the keys to shrinking from 40 bytes to 32.

The corresponding access is just reading that bitfield directly, seen everywhere in the source, with no extra function call:

```c
if (json->ikey.type == JSON_STRING) {   /* ★ read the bitfield directly */
    ...
}
```

**The union saves value space**

```c
typedef union {
    json_number_t vnum;    /* bool / int32 / uint32 / int64 / uint64 / double */
    char *vstr;            /* string */
    void *vbin;            /* binary */
    struct json_list head; /* child list head for arrays/objects */
} json_value_t;            /* all 8 bytes */
```

All value types share one 8-byte union — an array node and a double node are **the same size**.

RAW nodes **do not use bitfields**; instead, shift/mask macros operate on integer bit patterns:

```c
#define RJSON_TYPE_GET(obj)         ((obj)->keyval & 0xfu)
#define RJSON_PROVIDED_GET(obj)     ((obj)->keyval >> 4 & 0x1u)
#define RJSON_ESCAPED_GET(obj)      ((obj)->keyval >> 5 & 0x1u)
#define RJSON_VALUE_GET(obj)        ((obj)->keyval >> 6 & 0x3ffffffu)
#define RJSON_TYPE_SET(obj, v)      ((obj)->keyval = ((obj)->keyval & ~0xfu) | (uint32_t)(v))
#define RJSON_VALUE_SET(obj, v)     ((obj)->keyval = ((obj)->keyval & ~(0x3ffffffu << 6)) | ((uint32_t)(v) << 6))
```

Three benefits: one whole write replaces a bitfield read-modify-write; the bit pattern is explicitly defined by shifts, so it **does not depend on C bitfield ordering (LSB/MSB) or the ABI**; `keyval` and `offset` are plain `uint32_t`, with **no endianness assumption** and no implicit little-endian dependency of 8-byte packed writes. `RJSON_SET2` / `RJSON_SET3` combine the most common "type + value" and "type + escaped + value" into one 32-bit store.

By comparison, yyjson's `yyjson_val` is **16 bytes/value**, so a RAW node is half of it; the tape has the same item count as yyjson vals, hence fewer total bytes written.

### 7.11 Linked List Design: A Singly Circular List with O(1) Append

```c
struct json_list {
    struct json_list *next;      /* only one pointer! */
};
```

LJSON manages child objects with a **singly** linked list (rather than cJSON's doubly linked list), so each node takes only 8 bytes. How does it achieve O(1) append?

```c
static inline void json_list_add_tail(struct json_list *list, struct json_list *head)
{
    if (unlikely(json_list_empty(head))) {
        list->next = list;              /* empty list: point at itself */
        head->next = list;
    } else {
        list->next = head->next->next;  /* new node points at the current first */
        head->next->next = list;        /* the predecessor of the old first (i.e. tail) now points at the new node */
        head->next = list;              /* head points at the new tail */
    }
}
```

**Convention: `head->next` points at the tail node, `tail->next` points at the head node.**

| Operation | Complexity | Description |
|------|:------:|------|
| Append to tail | **O(1)** | 99% of operations during parsing, this is the hot path |
| Get first element | **O(1)** | `head->next->next` |
| Get last element | **O(1)** | `head->next` |
| Delete | O(N) (needs the predecessor) | Cold path, acceptable |

**The trade-off is clear**: parsing is "constantly appending", so **append** is made O(1), at the cost of deletion needing a traversal to find the predecessor — and deletion is a low-frequency operation in JSON handling. This is also the "hot/cold splitting" idea expressed in a data structure: **make high-frequency operations fastest and shift the cost onto low-frequency ones**.

### 7.12 Memory Reuse: Bump Pool, Print Buffer and Zero-Allocation Loops

```c
static inline void *pjson_memory_alloc(size_t size, json_mem_mgr_t *mgr)
{
    if (likely((mgr->cur_node->cur - mgr->cur_node->ptr) + size <= mgr->cur_node->size)) {
        void *p = mgr->cur_node->cur;
        mgr->cur_node->cur += size;
        return p;
    }
    return pjson_memory_alloc_block(size, mgr);   /* slow path: request another large block */
}
```

This is the classic **bump allocator**:

* **Fast path**: one subtraction, one comparison, one addition, one assignment — **no function calls, no free list, no boundary tags**.
* The **slow path** triggers only when the current block is exhausted, requesting one large block of `mem_size` (default `JSON_POOL_MEM_SIZE_DEF` = **8192**, specifiable via `obj_mgr.mem_size`).
* `likely()` tells the compiler "the fast path is taken in the overwhelming majority of cases", putting it on the fall-through.

Compare `malloc`: it maintains free lists / bins, handles coalescing and splitting, and may trigger system calls — **tens to hundreds of nanoseconds per call**, while bump allocation is **one or two instructions**.

**This is another "space for time"**: ask for 8192 extra bytes at once (part of which is temporarily unused) in exchange for hundreds or thousands of allocations never entering `malloc`.

**The cost (you must know)**: memory blocks can only be **allocated and freed as a whole**; a single object cannot be freed. Hence they are split into three independent managers by purpose:

```c
typedef struct {
    bool valid;
    json_mem_mgr_t obj_mgr;    /* manages json_object */
    json_mem_mgr_t key_mgr;    /* manages key values */
    json_mem_mgr_t str_mgr;    /* manages JSON_STRING values */
} json_mem_t;
```

> Three rather than one, because `json_object` may have **memory address alignment requirements**; mixing it with variable-length strings in one block would waste space on alignment.

The pool size is estimated from the file size at the start of parsing (another "pre-allocation"):

```c
    if (choice->mem && !choice->mem->valid) {
        pjson_memory_init(choice->mem);
        mem_size = total_size / JSON_PARSE_NUM_DIV_DEF;      /* default: estimate at 1/8 */
        if (mem_size < choice->mem_size)
            mem_size = choice->mem_size;
        choice->mem->obj_mgr.mem_size = mem_size;
        choice->mem->key_mgr.mem_size = mem_size;
        choice->mem->str_mgr.mem_size = mem_size;
    }
```

And `pjson_memory_refresh` makes the pool reusable in loops:

```c
static void _json_mem_refresh(json_mem_mgr_t *mgr)
{
    struct json_list *head = &mgr->head;
    if (!json_list_empty(head)) {
        /* free all blocks except the first */
        ...
        first->cur = first->ptr;     /* write pointer back to block start — next round reuses from zero */
        mgr->cur_node = first;
    }
}
```

**Keep only the first block, reset the write pointer** — that is the whole secret of the zero-heap-allocation mode's loop reuse.

The growth strategy when printing to a string (avoiding both over-growth and frequent growth):

```c
static int _print_str_ptr_realloc(json_print_t *print_ptr, size_t slen)
{
    size_t used = GET_BUF_USED_SIZE(print_ptr);
    size_t len = used + slen + 1;

    /* ① Based on the ratio "objects printed vs estimated total", top up the capacity in one shot */
    while (print_ptr->item_total < print_ptr->item_count) {
        print_ptr->item_total += JSON_PRINT_NUM_PLUS_DEF;       /* default +64 */
        print_ptr->size += print_ptr->plus_size >> 2;
    }
    if (print_ptr->item_total - print_ptr->item_count > print_ptr->item_count) {
        print_ptr->size += print_ptr->size;                    /* plenty remaining → double */
    } else {
        print_ptr->size += (uint64_t)print_ptr->size *
            (print_ptr->item_total - print_ptr->item_count) / print_ptr->item_count;  /* grow precisely by ratio */
    }

    while (print_ptr->size < len)
        print_ptr->size += print_ptr->plus_size;               /* default 8192 */
    ...
}
```

**Design points**

* **Exploit the prior information in `item_total`**: the caller passes the total object count (or computes it with `json_item_total_get`), so the library can estimate the remaining space and **grow to fit in one shot**, instead of reallocating every time it is slightly short.
* **Double when plenty remains (O(1) amortized)**, grow precisely by ratio when little remains (avoid wasting memory).
* Combined with an externally passed `json_print_ptr_t`, the **same buffer can be fully reused across many prints** (the basis of zero-heap-allocation mode).

Counting **all the "pre-allocation / over-allocation" places** in LJSON shows the same idea running through the whole library:

| Location | Reservation strategy | Default | Benefit |
|------|----------|-------:|------------|
| Pool block size | Request one large block | `JSON_POOL_MEM_SIZE_DEF` = 8192 | Hundreds or thousands of allocations avoid malloc |
| Print buffer growth | Geometric growth + estimate by object count | `JSON_PRINT_SIZE_PLUS_DEF` = 8192 | Fewer realloc calls |
| Print hot-path check | Check 64 bytes of extra headroom | `_PRINT_ALLOC_ADDI_SIZE` = 64 | Many small writes are check-free |
| Object stack array | 16 slots ready on the stack | `JSON_ITEM_NUM_PLUS_DEF` = 16 | Shallow JSON needs no heap at all |
| Parse read buffer | Fixed window | `JSON_PARSE_READ_SIZE_DEF` = 8192 | Constant memory + fast-path hits |
| Initial pool estimate | 1/8 of file size | `JSON_PARSE_NUM_DIV_DEF` = 8 | Fewer block growths |

**Reuse memory, reduce page-table handling**: repeatedly allocating/freeing large blocks causes page-table and TLB churn; keeping the same block in the loop yields a measured **40%~60%** throughput gain in high-frequency parse/print loops, and makes latency predictable. RAW takes reuse even further: `rjson_parse_common` keeps `dom->size` / `dom->ptr` and only clears `dom->offset` and `mems[*].offset`; when the tape is short, `_rjson_object_block_realloc` grows by 1.5×; `mems[1]` is a single-block buffer to which edited strings are appended one by one. RAW's twitter tape is about 213 KB at steady state, while yyjson's pool reserves 7.2 MB by the official `yyjson_read_max_memory_usage` (about 12× the input) — measured as throughput per MB of memory budget, the gap is an order of magnitude.

### 7.13 Zero Copy and Coordinates That Do Not Modify the Original String

The core of `_json_parse_string_reuse`, the string parser for reuse mode (mode 3):

```c
    end = parse_ptr->str + parse_ptr->size;
    str = parse_ptr->str + parse_ptr->offset;
    bak = str;
    ptr = str;
    *ppstr = str;              /* ★ point directly at the original buffer, no allocation, no copy */
    str += poffset;

loop1:
    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) goto next1;
        /* manually unrolled 8 times */
        ...
    }

next1:
    switch (c) {
    case '\"':
        {
            len = (int)(str - bak - 1);
            _UPDATE_PARSE_OFFSET(len);
            ptr[len] = '\0';                  /* ★ truncate in place, write the terminator in place */
            pinfo->escaped = escaped != 0;
            pinfo->len = len;
            return len;
        }
```

The corresponding branch in the `quick path` is even simpler (when `parse_ptr->reuse_flag` is true):

```c
            if (parse_ptr->reuse_flag) {
                ptr = bak;                    /* zero copy: point directly at the original position */
            } else {
                ptr = _parse_alloc(parse_ptr, len + 1, mgr);   /* allocate + copy */
                memcpy(ptr, bak, len);
            }
            ptr[len] = '\0';
```

The two ★ are the keys:

1. `*ppstr = str` / `ptr = bak` — the parsed string **points directly into the input buffer**, with no `malloc`, no `memcpy`.
2. `ptr[len] = '\0'` — write the terminator in place, "converting" the original JSON text into a usable C string.

**What is saved**: for every string value, one `malloc` + one `memcpy`. `twitter.json` has a high proportion of string values, which is why mode 2 → mode 3 is another 29% faster.

**The cost (you must know)**: the original buffer is modified in place and **cannot be freed** while json is in use. That is why it is called "reuse", not "copy".

RAW goes further: `_rjson_parse_string_quick` only writes `RJSON_SET2(item, type, len)` and `item->offset = bak - base`, **leaving the original character sequence completely untouched**; when printing, `val_str = dom->mems[RJSON_PROVIDED_GET(val_item)].str + val_offset` takes the slice and `memcpy`s it directly. Edited values are appended to `mems[1]` with `provided=1`, so "changing values" and "read-only original string" hold simultaneously. `mems[0]` does not even require a trailing 0; it is a pure character sequence.

### 7.14 Trading Space for Time: Lookup Tables, Recorded Information and Access Acceleration

LJSON **incidentally** records this metadata into objects during parsing:

| Recorded item | Where | What it saves |
|--------|--------|-----------|
| String length | `info.len` | No `strlen` at print time |
| Whether it contains escape characters | `info.escaped` | No extra scan at print time to decide whether to escape |
| Key hash | `json_item_t.hash` | No recomputing the hash on every lookup |
| Object type | `ikey.type` | No repeated branch decisions at print time |

**The most intuitive effect is on the print path**:

```c
static inline int _json_print_string(json_print_t *print_ptr, const char *val,
                                     json_strinfo_t *info, size_t addi_size)
{
    if (likely(!info->escaped)) {              /* ★ known at parse time: this string has no escapes */
        char *cur = NULL;
        size_t len = info->len;                /* ★ known at parse time: no strlen */
        _PRINT_PTR_REALLOC(len + 3 + addi_size);
        cur = print_ptr->cur;
        *cur++ = '\"';
        memcpy(cur, val, len);                 /* one memcpy does it */
        cur += len;
        *cur++ = '\"';
        print_ptr->cur = cur;
        return 0;
    }

    return _json_print_escape_string(print_ptr, val, info, addi_size);  /* slow path */
}
```

**The vast majority of JSON strings contain no escape characters**, so this `likely` branch almost always hits: the whole print degrades to "add two quotes + one memcpy". A library that does not record `escaped` must scan character by character — printing a 100-byte string costs 100 more checks.

**The hash is likewise computed only once when items are built**:

```c
static inline uint32_t _string_hash_code(const char *str, int len)
{
    int i = 0;
    uint32_t hash = 0;
    if (!len)
        return 0;
    for (i = 0; i < len; ++i)
        hash = (hash << 5) - hash + (uint8_t)str[i];   /* hash * 31 + c */
    return hash;
}
```

> The essence of this section is also "space for time": 4 bytes of `json_strinfo_t` buy away repeated runtime scans.

`json_get_items` extracts all child objects of a `JSON_ARRAY` / `JSON_OBJECT` into a **contiguous array** `json_item_t[]`:

```c
typedef struct {
    uint32_t hash;
    json_object *json;
} json_item_t;

typedef struct {
    uint32_t conflicted:1;    /* whether there is a hash conflict */
    uint32_t reserved:31;
    uint32_t total;           /* array capacity */
    uint32_t count;           /* current count */
    json_item_t *items;
} json_items_t;
```

For `JSON_OBJECT`, it sorts by hash once, after which lookup is **binary**:

```c
static inline void json_object_items_sort(json_items_t *items)
{
    items->conflicted = 0;
    if (items->count > 1) {
        uint32_t i = 0;
        qsort(items->items, items->count, sizeof(json_item_t), _json_hash_cmp);
        for (i = 1; i < items->count; ++i) {
            if (items->items[i-1].hash == items->items[i].hash) {
                items->conflicted = 1;      /* conflict: lookup degrades to linear key comparison */
                break;
            }
        }
    }
}

json_object *json_search_object_item(json_items_t *items, json_string_t *jkey, uint32_t hash)
{
    int left = 0, right = 0, middle = 0, i = 0, count = 0;
    ...
    right = count - 1;
    while (left <= right) {
        middle = (left + right) >> 1;
        if (hash == items->items[middle].hash) {
            if (!items->conflicted)
                return items->items[middle].json;      /* ★ no conflict: direct hit */
            /* conflict: compare key contents linearly within the adjacent same-hash range */
            ...
        }
        if (hash > items->items[middle].hash)
            left = middle + 1;
        else
            right = middle - 1;
    }
    return NULL;
}
```

**Complexity comparison**

| Access method | Array | Object |
|----------|------|------|
| Walk the list one by one (default `json_get_object_item`) | O(N) | O(N) |
| `json_get_items` + `items[i]` | **O(1)** | — |
| `json_get_items` + `json_search_object_item` | — | **O(logN)** (when no hash conflicts) |

The clever bit of the `conflicted` flag: **detect whether hash conflicts exist while sorting**. With no conflicts, lookup returns the middle element directly (O(logN)); only with conflicts does it degrade to linear key comparison. Key hashes in the vast majority of real JSON do not conflict, so the fast path is taken.

This is also an **indexing** optimization: a contiguous array is far more cache friendly than list traversal.

The essence of lookup tables: **for operations with a finite input domain and high computation cost, precompute the results and replace a chain of calculations with one memory access at runtime.**

LJSON uses them extensively in the numeric engine and string handling:

**① Two-digit-to-string table (one lookup yields 2 characters)**

```c
static const char ch_100_lut[200] = {
    '0','0','0','1','0','2', ... '9','8','9','9',
};
```

`ch_100_lut[n<<1]` directly gives the two characters of `00`~`99`. When writing numbers, **one lookup yields two digits**, much faster than "divide by 10, take the remainder, add '0'".

**② Trailing-zero count table (avoid a loop counting trailing zeros)**

```c
static const uint8_t tz_100_lut[100] = {
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0,     /* 00 -> 2 trailing zeros */
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0,     /* 10 -> 1 trailing zero */
    ...
};
```

Generating the shortest representation requires knowing how many trailing zeros there are — one lookup gives it, no loop.

**③ Hex character table**

```c
static const char hex_char_lut[] = {
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
};
```

**④ Escape character table (256 entries, one lookup does "whether to escape + what to escape to")**

```c
static inline char _is_escape_char(uint8_t val)
{
    static const char char_escape_lut[256] = {
        /* '"' -> '"', '\\' -> '\\', '\b' -> 'b', '\t' -> 't', '\n' -> 'n' ... */
        1  , 1  , 1  , 1  , 98 , 116, 110, 118, 102, 114, 1  , 1  , ...
    };
    return char_escape_lut[val];
}
```

This table's return value **kills two birds with one stone**:

* Returns `0` → no escaping needed
* Returns non-zero → escaping needed, and **the return value is the escaped character** (`98`='b', `116`='t', `110`='n', `118`='v', `102`='f', `114`='r')

So one lookup completes both "decide" and "look up the mapping", with **no branches at all**.

> In non-UTF16 builds the entry for byte 0 is `48` (`'0'`), so an embedded NUL prints as `\0`; in UTF16 builds all of 0x00–0x1f return `1` (`ESCAPE_UTF16_VAL`) and take the six-byte `\u00XX` path. Whether the parser accepts `\0` is decided by `JSON_PARSE_NUL_ESCAPE`; see [5.5 Parse Configuration](#55-parse-configuration).
>
> The source even includes the code that generates this table in a comment, so it can be regenerated when the `JSON_PRINT_UTF16_SUPPORT` switch changes.

**⑤ Why "small and refined" matters**

A lookup table's benefit depends on whether it can stay in cache:

| Table size | Effect |
|--------|------|
| ≤ L1 (32~64 KB) | Extremely fast, 1~4 cycles per access |
| > L3 (tens of MB) | **May be slower than direct computation** |

LJSON's tables add up to only a few hundred bytes to a few KB, all fitting in L1. That is also why the `USING_SMALL_LUT` switch exists: **when instruction/data cache is tight, you can proactively switch to small tables** (code section about 5 KB smaller).

**⑥ The other half of access acceleration: prev continued lookup and constant keys**

`json_items` is the "pre-build an index" route; LJSON also offers another route with **zero extra memory**: the `prev` parameter of `json_get_object_item`. Feed back the node found last time and the next lookup continues after it, taking only 1~2 steps on average when field order is fixed, instead of restarting from the list head each round; combined with `DEF_LJSON_STR` / `json_string_info_update`, which compute the key's length, `escaped`, and hash **at compile time or outside the loop**, lookup saves even `strlen` and hash computation.

| Technique | Extra memory | Lookup cost | Applies to |
|------|:--------:|:--------:|------|
| `json_get_items` + hash binary search | Contiguous `json_item_t[]` | O(logN) | Uncertain field order, repeated lookups by key |
| `prev` continued lookup | **0** | 1~2 steps on average | Fixed field order, read once |
| Constant keys (`DEF_LJSON_STR`) | **0** | Skips `strlen` / hash computation | Can stack with both |

On the RAW side the equivalents are `rjson_get_items` / `rjson_search_object_item` / `rjson_string_hash_code`. For the two complete patterns, runnable examples, and the selection table, see [4.7 Two Ways to Speed Up Message Parsing](#47-two-ways-to-speed-up-message-parsing).

### 7.15 Fast Integer Division: Turn Division into Multiplication

On ordinary CPUs, integer division is far slower than integer multiplication (on x86 a `div` instruction may take 20~40 cycles, while multiplication takes only 3~5). So can we turn `N/D` into the multiplication form `((type)N * M) >> K`?

**① Two macros in the source**

```c
#define FAST_DIV100(n)      (((n) * 5243) >> 19)                            /* 0 <= n < 10000 */
#define FAST_DIV10000(n)    ((uint32_t)(((uint64_t)(n) * 109951163) >> 40)) /* 0 <= n < 100000000 */
```

`n / 100` becomes `n * 5243 >> 19`, `n / 10000` becomes `n * 109951163 >> 40`. **One multiplication + one shift** replaces one division.

**② Practical use: integer to string**

```c
int jnum_itoa(int32_t num, char *buffer)
{
    ...
    if (n < 100000000u) {
        uint32_t q0 = n >= 10000u ? FAST_DIV10000(n) : n;
        s += fill_1_4_digits(s, q0, &tz);
        if (n >= 10000u) {
            uint32_t r0 = n - q0 * 10000;
            fill_t_4_digits(s, r0, &tz);
            s += 4;
        }
    } else {
        uint32_t q = (uint32_t)(((uint64_t)n * 1441151881) >> 57);  /* ★ n / 100000000, no division */
        uint32_t r = n - q * 100000000;
        fill_t_8_digits(s, r, &tz);
        s += 8;
    }
}
```

**One 64-bit multiplication + one shift** completes `/ 100000000`.

---

Below are the full derivation, the solving script, and common division tables.

**How it works**

**Case 1: D is a power of two**

```sh
pow(2,K) = D

K = log2(D)
M = 1
```

That is, `N/D` can be written directly as `N >> log2(D)`.

**Case 2: D is not a power of two**

```sh
N/D = (N / pow(2,K)) * (pow(2,K) / D)
    = (N * (pow(2,K) / D)) / pow(2,K)
```

`pow(2,K) / D` is not necessarily divisible, so we need to add a delta to make it divisible; delta is always less than D and greater than or equal to 0.

> Proof by contradiction: if delta were less than 0, then when N happens to be divisible by D, subtracting delta's added value would make the quotient 1 smaller than the true value, so delta cannot be less than 0.

```sh
N/D = (N / pow(2,K)) * ((pow(2,K) + delta) / D)
    = (N / D) * ((pow(2,K) + delta) / pow(2,K))

N/D = (N * M) >> K    ( M = (pow(2,K) + delta) / D )
N/D = (N / D) + ((N * delta) / (D * pow(2,K)))
```

The fractional part of `N / D` is at most `(D - 1) / D`; for the above to hold, the fractional part must be less than 1:

```sh
((D - 1) / D) + ((N * delta) / (D * pow(2,K))) < 1
((N * delta) / (D * pow(2,K))) < (1 / D)
(N * delta) / pow(2,K) < 1
log2(N) + log2(delta) - K < 0
K > log2(N) + log2(delta)
```

To sum up, we get these constraints:

* `K > log2(N)`
* `K <= log2(N) + log2(D - 1) + 1`  : delta's maximum is `D - 1`
* `delta = D - (pow(2,K) % D)`
* `M = (pow(2,K) + delta) / D`
* `N * M < pow(2,bits)`              : bits is the largest integer the computer can represent (64 or 128)

**Given N's range and D's value, K's range can be computed; from a definite K and D you get M.** When the constraints above are met, `N/D` can be replaced by the multiplication form `((type)N * M) >> K`.

That is exactly what "**finite domain**" means: only when N's domain is known can division be safely replaced by multiplication.

**Case 3: D has a common factor of 2^S**

In the constraints above, `N * M` may exceed the largest integer the computer can represent. If D has a common factor of 2^S, `N * M` can be shrunk — i.e. `((type)N * M) >> K` can be written as `((type)(N >> S) * M) >> K`, and the constraints become:

```sh
NS = N >> S
DS = D >> S
K > log2(NS)
K <= log2(NS) + log2(DS - 1) + 1
delta = DS - (pow(2,K) % DS)
M = (pow(2,K) + delta) / DS
NS * M < pow(2,bits)
```

If `((type)(N >> S) * M)` still exceeds the largest representable integer, then N and M have to be decomposed and multiplied separately.

**Python implementation**

```python
import math, sys

max16 = 1<<16
max32 = 1<<32
max64 = 1<<64
max128 = 1<<128
en128 = False

def fast_div(D, maxN, S):
    DS = D >> S
    maxNS = maxN >> S

    logn = math.log(maxNS, 2)
    mink = int(logn) + 1
    maxk = int(logn + math.log(DS - 1, 2)) + 1

    for K in range(mink, maxk + 1):
        delta = DS - (1<<K) % DS
        if delta:
            deltak = int(logn + math.log(delta, 2)) + 1
        else:
            deltak = mink
        if K < deltak:
            continue

        M = ((1<<K) + delta) // DS
        maxV = maxNS * M
        bits = 0
        if maxV >= max128:
            print('%d\t%d\t%d\t%d\t%d\tinf\t: maxinum value (%d) exceeds uint128_t' % (D, maxN, S, M, K, maxV))
            return False
        elif maxV >= max64:
            bits = 128
            if not en128:
                print('%d\t%d\t%d\t%d\t%d\tu%d\t: maxinum value (%d) exceeds uint64_t' % (D, maxN, S, M, K, bits, maxV))
                return False
        elif maxV >= max32:
            bits = 64
        elif maxV >= max16:
            bits = 32
        else:
            bits = 16

        print('%d\t%d\t%d\t%d\t%d\tu%d' % (D, maxN, S, M, K, bits))
        return True
    return False

def get_fast_div(D, maxN):
    logd = math.log(D, 2)
    if logd == int(logd):
        print('%d\tany\t0\t1\t%d\tany' % (D, int(logd)))
        return True

    if fast_div(D, maxN, 0):
        return True

    S = 0
    while D % (2 ** (S + 1)) == 0:
        S += 1
    if not S:
        return False
    return fast_div(D, maxN, S)

def print_div_table():
    for i in range(1, 20):
        for j in range(i+1, 21):
            n = 10 ** j - 1
            d = 10 ** i
            if j == 10:
                get_fast_div(d, max32 - 1)
            if j == 20:
                get_fast_div(d, max64 - 1)
            get_fast_div(d, n)

print('D\tmaxN\tS\tM\tK\ttype')
if len(sys.argv) != 3:
    print_div_table()
else:
    get_fast_div(int(sys.argv[1]), int(sys.argv[2]))
print('#define FAST_DIV(N) ((((type)(N) >> S) * M) >> K)')
```

Run `python3 fastdiv.py` or `python3 fastdiv.py <D> <maxN>`

**Common fast division tables**

**Powers of 10 (maxN = 4294967295)**

| D | maxN | S | M | K | type |
|---|------|---|---|---|------|
| 10 | 4294967295 | 0 | 3435973837 | 35 | u64 |
| 100 | 4294967295 | 0 | 1374389535 | 37 | u64 |
| 1000 | 4294967295 | 0 | 274877907 | 38 | u64 |
| 10000 | 4294967295 | 0 | 3518437209 | 45 | u64 |
| 100000 | 4294967295 | 5 | 175921861 | 39 | u64 |
| 1000000 | 4294967295 | 0 | 1125899907 | 50 | u64 |
| 10000000 | 4294967295 | 0 | 1801439851 | 54 | u64 |
| 100000000 | 4294967295 | 0 | 1441151881 | 57 | u64 |
| 1000000000 | 4294967295 | 9 | 281475 | 39 | u64 |
| 1000000000 | 18446744073709551615 | 9 | 19342813113834067 | 75 | u128 |
| 10000000000 | 18446744073709551615 | 0 | 15845632502852867519 | 97 | u128 |
| 100000000000 | 18446744073709551615 | 0 | 12676506002282294015 | 100 | u128 |
| 1000000000000 | 18446744073709551615 | 0 | 2535301200456458803 | 101 | u128 |
| 10000000000000 | 18446744073709551615 | 13 | 1980704062856609 | 81 | u128 |
| 100000000000000 | 18446744073709551615 | 0 | 811296384146066817 | 106 | u128 |
| 1000000000000000 | 18446744073709551615 | 15 | 633825300114115 | 84 | u128 |
| 10000000000000000 | 18446744073709551615 | 0 | 4153837486827862103 | 115 | u128 |
| 100000000000000000 | 18446744073709551615 | 17 | 101412048018259 | 86 | u128 |
| 1000000000000000000 | 18446744073709551615 | 18 | 81129638414607 | 88 | u128 |

**Powers of 10 (maxN = power of 10 − 1, i.e. the "exact digit count" scenario)**

| D | maxN | S | M | K | type |
|---|------|---|---|---|------|
| 100 | 9999 | 0 | 5243 | 19 | u32 |
| 1000 | 999999 | 0 | 536871 | 29 | u64 |
| 10000 | 99999999 | 0 | 109951163 | 40 | u64 |
| 100000 | 9999999999 | 5 | 175921861 | 39 | u64 |
| 1000000 | 999999999999 | 0 | 1152921504607 | 60 | u128 |
| 10000000 | 99999999999999 | 0 | 59029581035871 | 69 | u128 |
| 100000000 | 9999999999999999 | 0 | 3022314549036573 | 78 | u128 |
| 1000000000 | 999999999999999999 | 0 | 309485009821345069 | 88 | u128 |
| 10000000000 | 18446744073709551615 | 0 | 15845632502852867519 | 97 | u128 |

**Divisor 10, maxN varying step by step (shows the relationship between K and the domain directly)**

| D | maxN | S | M | K | type |
|---|------|---|---|---|------|
| 10 | 99 | 0 | 103 | 10 | u16 |
| 10 | 999 | 0 | 205 | 11 | u32 |
| 10 | 9999 | 0 | 3277 | 15 | u32 |
| 10 | 99999 | 0 | 52429 | 19 | u64 |
| 10 | 999999 | 0 | 838861 | 23 | u64 |
| 10 | 9999999 | 0 | 6710887 | 26 | u64 |
| 10 | 99999999 | 0 | 107374183 | 30 | u64 |
| 10 | 999999999 | 0 | 214748365 | 31 | u64 |
| 10 | 4294967295 | 0 | 3435973837 | 35 | u64 |
| 10 | 9999999999 | 1 | 3435973837 | 34 | u64 |
| 10 | 99999999999 | 0 | 54975581389 | 39 | u128 |
| 10 | 999999999999 | 0 | 879609302221 | 43 | u128 |
| 10 | 9999999999999 | 0 | 7036874417767 | 46 | u128 |
| 10 | 99999999999999 | 0 | 112589990684263 | 50 | u128 |
| 10 | 999999999999999 | 0 | 225179981368525 | 51 | u128 |
| 10 | 9999999999999999 | 0 | 3602879701896397 | 55 | u128 |
| 10 | 99999999999999999 | 0 | 57646075230342349 | 59 | u128 |
| 10 | 999999999999999999 | 0 | 922337203685477581 | 63 | u128 |
| 10 | 9999999999999999999 | 0 | 7378697629483820647 | 66 | u128 |
| 10 | 18446744073709551615 | 0 | 14757395258967641293 | 67 | u128 |

**Common small integer divisors (maxN = 4294967295)**

| D | maxN | S | M | K | type |
|---|------|---|---|---|------|
| 3 | 4294967295 | 0 | 2863311531 | 33 | u64 |
| 5 | 4294967295 | 0 | 3435973837 | 34 | u64 |
| 7 | 4294967295 | 0 | 4908534053 | 35 | u128 |
| 9 | 4294967295 | 0 | 954437177 | 33 | u64 |
| 11 | 4294967295 | 0 | 3123612579 | 35 | u64 |
| 13 | 4294967295 | 0 | 1321528399 | 34 | u64 |
| 15 | 4294967295 | 0 | 2290649225 | 35 | u64 |
| 17 | 4294967295 | 0 | 4042322161 | 36 | u64 |
| 19 | 4294967295 | 0 | 7233629131 | 37 | u128 |
| 21 | 4294967295 | 0 | 6544712071 | 37 | u128 |
| 23 | 4294967295 | 0 | 2987803337 | 36 | u64 |
| 31 | 4294967295 | 0 | 4433514629 | 37 | u128 |

**Powers of 10 (maxN 10× larger than D, the most common "take the high digits" scenario)**

| D | maxN | S | M | K | type |
|---|------|---|---|---|------|
| 10 | 99 | 0 | 103 | 10 | u16 |
| 100 | 999 | 0 | 41 | 12 | u16 |
| 1000 | 9999 | 0 | 8389 | 23 | u32 |
| 10000 | 99999 | 0 | 107375 | 30 | u64 |
| 100000 | 999999 | 0 | 687195 | 36 | u64 |
| 1000000 | 9999999 | 0 | 17592187 | 44 | u64 |
| 10000000 | 99999999 | 0 | 112589991 | 50 | u64 |
| 100000000 | 999999999 | 0 | 720575941 | 56 | u64 |
| 1000000000 | 9999999999 | 9 | 18014399 | 45 | u64 |
| 10000000000 | 99999999999 | 10 | 115292151 | 50 | u64 |
| 100000000000 | 999999999999 | 11 | 184467441 | 53 | u64 |
| 1000000000000 | 9999999999999 | 12 | 1180591621 | 58 | u64 |
| 10000000000000 | 99999999999999 | 0 | 123794003928539 | 90 | u128 |
| 100000000000000 | 999999999999999 | 0 | 198070406285661 | 94 | u128 |
| 1000000000000000 | 9999999999999999 | 0 | 2535301200456459 | 101 | u128 |
| 10000000000000000 | 99999999999999999 | 0 | 32451855365842673 | 108 | u128 |
| 100000000000000000 | 999999999999999999 | 0 | 830767497365572421 | 116 | u128 |
| 1000000000000000000 | 9999999999999999999 | 0 | 1329227995784915873 | 120 | u128 |

### 7.16 Bulk Operations and Portable Fallbacks

**① Number to string: bulk filling in groups of 4/8/16 digits**

```c
static inline void fill_t_4_digits(char *buffer, uint32_t num, int32_t *ptz)
{
    char *s = buffer;

    if (!num) {
        *ptz += 4;
        memset(s, '0', 4);
    } else {
        uint32_t q = FAST_DIV100(num);         /* high two digits */
        uint32_t r = num - q * 100;            /* low two digits */

        *ptz = r ? tz_100_lut[r] : tz_100_lut[q] + 2;
        memcpy(s,     &ch_100_lut[q<<1], 2);  /* one memcpy writes 2 bytes */
        memcpy(s + 2, &ch_100_lut[r<<1], 2);  /* another 2 bytes */
    }
}
```

Note the `memcpy` has a fixed length of 2 — the compiler optimizes it into **one 2-byte store instruction**, more compact than two `*s++ = ...`, with no loop overhead.

Above it are `fill_t_8_digits` (8 digits) and the variable-length versions `fill_1_4_digits` / `fill_1_16_digits` / `fill_1_20_digits`.

**② Print string: move the whole segment in one memcpy**

```c
#define _PRINT_PTR_STRNCAT(str, slen) do {          \
    _PRINT_PTR_REALLOC((slen + 1));                 \
    memcpy(print_ptr->cur, str, slen);              \
    print_ptr->cur += slen;                         \
} while(0)
```

`memcpy` is expanded by the compiler into an optimal `mov` sequence (possibly even vectorized), far faster than byte-by-byte `while (*p) *d++ = *p++`.

**③ Formatting indentation: fill it with one memset**

```c
static inline int _print_addi_format(json_print_t *print_ptr, size_t depth, size_t addi_size)
{
    _PRINT_PTR_REALLOC((depth + 2 + addi_size));
    *print_ptr->cur++ = '\n';
    memset(print_ptr->cur, '\t', depth);      /* one memset writes all indentation tabs */
    print_ptr->cur += depth;
    return 0;
}
```

**④ 128-bit multiplication: use the hardware instruction when available, fall back to pure C**

```c
static inline u64x2_t u128_mul(uint64_t x, uint64_t y)
{
    u64x2_t ret;
#if defined(_MSC_VER)
    ret.lo = _umul128(x, y, &ret.hi);          /* MSVC intrinsic */
#elif USING_U128_CALC
    const u128 p = (u128)x * (u128)y;          /* GCC/Clang __int128 */
    ret.hi = (uint64_t)(p >> 64);
    ret.lo = (uint64_t)p;
#else
    /* Portable fallback: split into 4 32×32 multiplications */
    const uint64_t M32 = 0XFFFFFFFF;
    const uint64_t a = x >> 32, b = x & M32;
    const uint64_t c = y >> 32, d = y & M32;
    ...
#endif
    return ret;
}
```

Note this detail: LJSON uses compiler intrinsics (not SIMD, just integer instructions), but **also provides a pure C fallback implementation**. That is why it "depends on no CPU features" and is still fast — use it when available, degrade when not, with exactly the same behavior.

### 7.17 Branch Prediction, Compile-Time Configuration and Loop Unrolling

**① `likely` / `unlikely`: tell the compiler the probability**

```c
#if defined(__GNUC__) || defined(__clang__)
#define likely(cond)                    __builtin_expect(!!(cond), 1)
#define unlikely(cond)                  __builtin_expect(!!(cond), 0)
#else
#define likely(cond)                    (cond)
#define unlikely(cond)                  (cond)
#endif
```

These appear everywhere in the source, and **each corresponds to an explicit probability judgment**:

| Location | Write-up | Rationale |
|------|------|----------|
| Pool allocation | `likely(enough free space)` | The vast majority of allocations complete inside the current block |
| quick path call site | `unlikely(_json_parse_string_quick(...) < 0)` | The vast majority of strings are completed by the fast path alone |
| Print string | `likely(!info->escaped)` | The vast majority of strings have no escape characters |
| Skip whitespace | `likely(*str)` | The vast majority of positions are not the end of the string |
| Parse escapes | `unlikely(_is_special_char(c))` | The vast majority of characters are not special characters |
| File reading | `likely(offset + read_size <= readed)` | The vast majority of reads hit already-buffered data |
| Print growth | `unlikely(free space < nz)` | The vast majority of writes need no growth |
| List append | `unlikely(json_list_empty(head))` | The list is empty only for the first element |

The compiler uses this to **put high-probability paths on the fall-through**, reducing jumps and instruction-cache waste.

**② Manual loop unrolling: compress 8 checks into 1 boundary check**

The core loop of string parsing:

```c
#if JSON_MANUAL_LOOP_UNFOLD
    const unsigned char *s = (const unsigned char *)str;
    while (1) {
        if (unlikely(_is_special_char(s[0]))) {         break; }
        if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
        ... /* 8 independent indexes in total */
        s += 8;
    }
    str = (char *)s;
    c = *str++;
#else
    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
    }
#endif
```

And the escape scan when printing:

```c
#if JSON_MANUAL_LOOP_UNFOLD
    for ( ; end - str >= 8; str += 8) {      /* 8 at a time, only one boundary check */
        if (unlikely(_is_escape_char(str[0]))) {           goto next; }
        if (unlikely(_is_escape_char(str[1]))) { str += 1; goto next; }
        ... /* 8 independent indexes in total */
    }
#endif
    for ( ; str < end; ++str) {              /* tail: handle the remaining fewer than 8 */
        if (unlikely(_is_escape_char(*str))) goto next;
    }
```

**Benefit**: loop control (compare + jump) drops from "once per character" to "once per 8 characters", and the compiler gets more instruction-scheduling room.

**Note**: this switch is **configurable**, and **defaults to 1 on both gcc and MSVC** (disable it with `-DJSON_MANUAL_LOOP_UNFOLD=0`):

```c
#ifndef JSON_MANUAL_LOOP_UNFOLD
/* Enabling it improves performance on both gcc and MSVC */
#define JSON_MANUAL_LOOP_UNFOLD         1
#endif
```

The source comment says plainly "Enabling it improves performance on both gcc and MSVC". Early builds defaulted to 0 under MSVC (unrolling was slower there at the time — the table in 7.1 records that trace), but recent measurements show gains on both compilers, so it is now enabled everywhere. **That is the engineering attitude: worship no optimization technique, let measurements decide.**

LJSON handles configuration with `#if` rather than a runtime `if`; skipping whitespace, for example:

```c
static inline void _skip_blank(json_parse_t *parse_ptr)
{
    unsigned char *str = NULL;
    int cnt = 0;

    while (_get_parse_ptr(parse_ptr, cnt, 64, (char **)&str)) {
        while (IS_BLANK(*str)) {
            ++str;
            ++cnt;
        }
        if (likely(*str)) {
#if JSON_PARSE_SKIP_COMMENT                 /* ★ decided at compile time: either it exists or it is entirely absent */
            if (unlikely(*str == '/')) {
                if (!_skip_comment(parse_ptr, &cnt))
                    continue;
            }
#endif
            break;
        }
    }
    _UPDATE_PARSE_OFFSET(cnt);
}
```

**This is why LJSON dares to "turn JSON5 off by default"**: when off, comment-related code **is not compiled into the binary at all**, and the hot path has not even one check. You pay only when you turn it on. **Configuration is compiled in, not branched over.**

The same technique also appears in:

| Macro | Effect when off |
|----|--------------|
| `JSON_PARSE_SKIP_COMMENT` | The comment branch generates no code at all |
| `JSON_PARSE_SPECIAL_QUOTES` | Branches for single-quoted/unquoted keys generate no code |
| `JSON_PARSE_SPECIAL_CHAR` | Special-character checks generate no code |
| `JSON_ERROR_PRINT_ENABLE` | All `JsonErr` become the empty statement `do {} while(0)` |
| `JSON_PRINT_UTF16_SUPPORT` | The `\u00XX` escape path and related tables generate no code; the NUL byte uses the `\0` escape instead |
| `JSON_PARSE_NUL_ESCAPE` | No restore branch for the `\0` escape is generated; the parser rejects it as invalid |
| `JSON_MANUAL_LOOP_UNFOLD` | No unrolled version is generated, only the compact loop |
| `JSON_SAX_APIS_SUPPORT` | All SAX-related code is not compiled |
| `USING_SMALL_LUT` | Switch to small lookup tables, code section about 5 KB smaller |

### 7.18 True Streaming: Folding I/O into the Parse/Print Pipeline

**① File parsing: fixed window + memmove compaction**

```c
static int _get_file_parse_ptr(json_parse_t *parse_ptr, int read_offset, size_t read_size, char **sstr)
{
    offset = parse_ptr->offset + read_offset;
    size = (ssize_t)(parse_ptr->readed - offset);

    if (likely(offset + read_size <= parse_ptr->readed)) {
        *sstr = parse_ptr->str + offset;        /* ★ fast path: data is in the read buffer, just hand over a pointer */
    } else if (parse_ptr->read_size == 0) {
        ...                                      /* file fully read */
    } else {
        /* slow path: move unconsumed data to the start of the buffer, then read the next chunk */
        size = (ssize_t)(parse_ptr->readed - parse_ptr->offset);
        if (size && parse_ptr->offset)
            memmove(parse_ptr->str, parse_ptr->str + parse_ptr->offset, size);
        parse_ptr->offset = 0;
        parse_ptr->readed = size;

        if (read_size > parse_ptr->size) {      /* grow if the buffer is too small */
            while (read_size > parse_ptr->size)
                parse_ptr->size += parse_ptr->read_size;
            ...
        }

        size = (ssize_t)(parse_ptr->size - parse_ptr->readed);
        if ((rsize = read(parse_ptr->fd, parse_ptr->str + parse_ptr->readed, size)) != size)
            parse_ptr->read_size = 0;           /* file fully read */
        parse_ptr->readed += rsize < 0 ? 0 : rsize;
        parse_ptr->str[parse_ptr->readed] = '\0';
        ...
    }
    return (int)size;
}
```

Three key points:

* **The fast path dominates**: as long as the needed data is already buffered, it is just one pointer addition — `likely()` tells the compiler this is the norm.
* **The buffer size is fixed** (default `JSON_PARSE_READ_SIZE_DEF` = **8192**) and **unrelated to file size** — this is where "constant-level memory" comes from.
* **`memmove` compaction**: only when the buffer tail is insufficient is the remaining data moved to the front, and usually only a small number of bytes are moved.

**② Printing to a file: write once when the buffer is full**

```c
static int _print_file_ptr_realloc(json_print_t *print_ptr, size_t slen)
{
    size_t len = GET_BUF_USED_SIZE(print_ptr);

    if (len > 0) {
        if (unlikely(len != (size_t)write(print_ptr->fd, print_ptr->ptr, len))) {
            JsonErr("write failed!\n");
            return -1;
        }
        print_ptr->cur = print_ptr->ptr;        /* ★ buffer reset after write, keep reusing */
    }

    len = slen + 1;
    if (print_ptr->size < len) {                /* grow only when one item exceeds the whole buffer */
        while (print_ptr->size < len)
            print_ptr->size += print_ptr->plus_size;
        ...
    }
    return 0;
}
```

**This is the dividing line between "true streaming" and "fake streaming"**:

```
Fake streaming: finish parsing → print into a complete string → one-shot write
True streaming: parse/generate a bit → buffer → write when full → continue (memory stays constant)
```

So a 1 GB JSON can be reformatted with KB-level memory — and in the measurements (citm 1.7 GB), mode 7's "read+parse+format+write" whole flow takes time on the same order as the classic DOM path, while peak memory is only constant-level.

> This also **overlaps CPU computation with disk I/O**: while the next chunk is being parsed, the previous chunk is already being written.

### 7.19 Trading Precision for Speed: The ldouble Compromise

This is LJSON's most controversial point, and the one that best illustrates its engineering philosophy.

**What is the "correct" IEEE-754 approach?**

The standard convention: float-to-string should produce the **shortest representation that round-trips exactly**. This requires 17 decimal digits of precision (16 suffice in some cases), and boundary cases must follow **round-to-even** rules.

**LDOUBLE's approach**

* Adopts **17 decimal digits of precision**
* Boundary handling **pursues the shortest representation**, rather than mechanically applying round-to-even
* Result: **massive performance gain, and agreement with `printf` output within the precision range**

**What does it buy?** Look at the current measurements ([6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files), canada 215 MB):

| Scenario | LJSON RAW mode 8 | cJSON | Gap |
|------|---------------:|------:|-----:|
| canada formatted printing | 102 ms | 5883 ms | **58×** |
| canada compact printing | 74 ms | 5886 ms | **80×** |

`canada.json` is float-heavy geographic data; RAW keeps the original number slices, so printing even skips conversion, while cJSON runs one `sprintf` for every value. The independent benchmark in [6.5 Numeric Conversion Performance](#65-numeric-conversion-performance) also shows `ldouble` is **9.7~86.3×** faster than `snprintf` on Linux and **16.0~392.5×** on Windows.

**Why is this a reasonable trade-off?**

* The vast majority of business scenarios (logs, configs, API messages) care about "reads correctly, small enough", not "does the 17th digit strictly follow some rounding convention".
* Paying a 20× performance penalty for that is not worth it.
* **And the trade-off is reversible**: want standard behavior? `-DJSON_DTOA_ALGORITHM=1`, one compile switch away.

The same philosophy shows up in parse configuration: **turn off JSON5 features that affect the hot path by default, and let those who need them turn them on.** Fast by default, completeness optional — LJSON's consistent way of making trade-offs.

> The one place **not compromised for performance** is **number parsing**: LJSON uses more precise number handling, at the cost of canada parse's lead narrowing from "an order of magnitude" to 20%. **Correctness before benchmark scores — LJSON holds that line.**

> The one place **not compromised for performance** is **number parsing**: the editable DOM uses more precise number handling; RAW keeps the original numbers in the tape, and `rjson_get_number_value` parses them through the numeric engine on access. **Correctness before benchmark scores — LJSON holds that line.**

### 7.20 The Complete Optimization Checklist

| # | Technique | Layer | Source location (example) | Overhead eliminated |
|:--:|----------|:----:|------------------|------------|
| 1 | 8 parse modes × 5 print modes matrix | Framework | `json_parse_common`'s choice dispatch | Waste from scenario/path mismatch |
| 2 | In-house ldouble algorithm | Algorithm | `jnum.c` / `jnum_dtoa` | Slow `sprintf` float conversion |
| 3 | **Hot/cold splitting (one-shot function-pointer dispatch)** | Microarchitecture | `_skip_blank_rapid` / `_json_parse_value_rapid` | "Is there enough data" checks on the hot path |
| 4 | **Two-stage parsing (quick path first)** | Microarchitecture | `_json_parse_string_quick` | i-cache pollution by escape handling |
| 5 | **Local `cur` for printing + `SYNC` macros** | Microarchitecture | `_json_print_value_format` | N memory read-modify-writes |
| 6 | **64 extra bytes** | Space for time | `_PRINT_ALLOC_ADDI_SIZE` | Frequent realloc checks |
| 7 | 32-byte compact object | Memory hierarchy | `json_object` | Cache misses, memory footprint |
| 8 | Bitfield reuse (type packed into ikey) | Micro-optimization | `json_strinfo_t` | 4 bytes/node |
| 9 | Union sharing the value space | Memory hierarchy | `json_value_t` | Space waste across multiple types |
| 10 | Singly circular list (head points at tail) | Data structure | `json_list_add_tail` | 8 bytes/node of a doubly linked list; O(1) append |
| 11 | Bump memory pool | Fewer allocations | `pjson_memory_alloc` | `malloc` call overhead |
| 12 | Three-way memory managers | Memory hierarchy | `json_mem_t` | Alignment waste |
| 13 | Pool refresh and reuse | Fewer allocations | `_json_mem_refresh` | Repeated allocation in loops |
| 14 | On-stack object array | Fewer allocations | `stack_array[JSON_ITEM_NUM_PLUS_DEF]` | Heap allocation for shallow JSON |
| 15 | In-place string reuse | Fewer allocations | `_json_parse_string_reuse` | One malloc + memcpy per string |
| 16 | Cached string length | Space for time | `info.len` | `strlen` at print time |
| 17 | Cached escape flag | Space for time | `info.escaped` | Escape scan at print time |
| 18 | Cached hash + sorting | Space for time | `json_item_t.hash` / `qsort` | O(N) traversal and repeated hashing on lookup |
| 19 | Binary search | Data structure | `json_search_object_item` | O(N) → O(logN) |
| 20 | 2D lookup tables (digits/hex/trailing zeros) | Space for time | `ch_100_lut` / `tz_100_lut` / `hex_char_lut` | Division, remainder, loops |
| 21 | Escape character table (256 entries) | Space for time | `char_escape_lut` | Multi-branch switch |
| 22 | Fast integer division (multiply + shift) | Micro-optimization | `FAST_DIV100` / `FAST_DIV10000` | Integer division instruction |
| 23 | Bulk memcpy / memset | Microarchitecture | `_PRINT_PTR_STRNCAT` / `_print_addi_format` | Byte-by-byte loops |
| 24 | Hardware 128-bit multiplication (with C fallback) | CPU | `u128_mul` | High bits of a 64-bit multiplication |
| 25 | `likely` / `unlikely` | CPU | Whole library | Branch misprediction, instruction layout |
| 26 | Manual loop unrolling (configurable) | CPU | `JSON_MANUAL_LOOP_UNFOLD` | Loop control overhead |
| 27 | True streaming chunked reads | I/O | `_get_file_parse_ptr` | Peak memory, one-shot read |
| 28 | True streaming buffered writes | I/O | `_print_file_ptr_realloc` | Peak memory, one-shot write |
| 29 | Print buffer geometric growth + reuse | Fewer allocations | `_print_str_ptr_realloc` | Frequent realloc |
| 30 | Compile-time config switches | Compiler | `#if JSON_PARSE_xxx` | Runtime checks, dead code size |
| 31 | Inlining and macro wrapping | Compiler | `static inline` / `INLINE_ATTR` | Function call overhead |
| 32 | Error-string sentinel | Micro-optimization | `JSON_PARSE_ERROR_STR "Z"` | Checking whether a pointer is NULL |

> Of these 32 items, none depends on SIMD, none depends on a specific CPU instruction, and none depends on a third-party library.

Additional items introduced by RAW mode (read together with the table above):

| Technique | Layer | Source location | Overhead eliminated |
|----------|:----:|----------|------------|
| Coordinate-index tape (8-byte items, no end items) | Algorithm | `rjson_object` / `_rjson_parse_value` | Pointer chasing, node allocation, end items |
| Shift/mask macros replace bitfields, no endianness dependence | Compiler | `RJSON_TYPE_GET` / `RJSON_SET2` | Bitfield RMW, bit-order/ABI ambiguity, packed writes |
| tape / mems / print buffer reuse | Fewer allocations | `rjson_parse_common` / `_rjson_object_block_realloc` | Repeated allocation in loops, page-table and TLB churn |
| On-stack uint32_t index array | Fewer allocations | `uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF]` | Heap allocation for shallow JSON, pointer refresh on growth |
| Local variables and register residency | Microarchitecture | `dom_ptr/dom_offset/str/count` in `_rjson_parse_value` | Repeated struct member loads, memory RMW |
| Probability layering of whitespace and separators | Microarchitecture | `_skip_small_blank_rapid` / `case ','` in `next4` | Let high-probability short whitespace take the long-run scan |
| Independent index unrolling (data decorrelation) | Microarchitecture | `_is_special_char(s[0..7])`, `IS_BLANK(str[0..7])` | Serial dependency chains, loop control |
| `prev` continued lookup + constant keys | Data structure | `prev` of `json_get_object_item` / `DEF_LJSON_STR` | Restarting from the list head each round, repeated `strlen` and hashing |
| `INLINE_ATTR` / `FALLTHROUGH_ATTR` | Compiler | `_json_parse_string_quick` / `case ','` in `next4` | Function boundary overhead, extra jumps |
| Compile-time configuration (code that does not exist) | Compiler | `JSON_MANUAL_LOOP_UNFOLD` / `JSON_PARSE_NUL_ESCAPE` / `JSON_PARSE_SKIP_COMMENT`, etc. | Runtime switch checks, i-cache for unused branches |
| Empty-container direct output, one-shot total reservation for unformat | Microarchitecture | `val_offset == dom_cnt` / `L0+E+4N+128` in `rjson_print_common` | Pushing empty containers, per-value capacity checks |
| Original number slices (`JSON_RNUM`) | Algorithm | `rjson_get_number_value` parses on demand | Numeric conversion not needed at parse time |
| `NOINLINE_ATTR` keeps the two print loops from being merged | Compiler | `_rjson_print_format` / `_rjson_print_unformat` | Indentation branches polluting the compact-print hot path (~10% throughput) |

> Not one item in the checklist depends on SIMD, on a specific CPU instruction, on a third-party library, or on bit order or endianness.
> **That is the answer to "pure C can be fast too": performance comes from design and trade-offs, not from the instruction set.**

---

## 8. Head-to-Head: LJSON vs yyjson / RapidJSON / cJSON

> Note: the **architectural descriptions** in this chapter correspond to the public implementations of the libraries; **performance numbers** all come from the measured output of [6. Performance Benchmarks](#6-performance-benchmarks), with no speculation.
> Anything without measured backing is marked "—" or described as "no measured data".

### 8.1 At a Glance

| Dimension | **LJSON** | yyjson | RapidJSON | cJSON |
|------|-----------|--------|-----------|-------|
| Language | **C99 / C11** | C99 | **C++ (templates, header-only)** | C89/C99 |
| Third-party dependencies | **0** | 0 | 0 | 0 |
| Needs a C++ compiler | **No** | No | **Yes** | No |
| CPU-feature dependency (SIMD etc.) | **None** | None | Optional (compile-time switch) | None |
| DOM node size | **32 B (editable) / 8 B (RAW)** | 16 B (read-only) / ~24 B (editable) | Larger | Large |
| Number of parse modes | **8** | 2 (read-only / in-situ read-only) | DOM / SAX | 1 |
| Number of print modes | **5** | 1 (fully buffered) | DOM / SAX → string or file | 1 |
| True streaming (parse while reading) | **✅** | ❌ not supported | ❌ (you must feed data yourself) | ❌ not supported |
| True streaming print (write while printing) | **✅** | ❌ | ✅ (`FileWriteStream`) | ❌ |
| Reuse mode editable | **✅ natively editable; RAW semi-editable** | ❌ read-only, needs conversion (doubles memory) | ✅ (in-situ, limited) | — |
| Memory pool / block allocation | **✅** | ✅ (about 12× input reserved) | ✅ (pluggable allocator) | ❌ malloc per node |
| Zero-heap-allocation loop | **✅** | Partial | ❌ | ❌ |
| String terminator | Standard C string; RAW is character-sequence coordinates | in-situ non-standard (4 trailing `\0`) | Standard | Standard |
| Key and value storage | Together | Separately | Together | Together |
| Access acceleration | **`json_items` / `rjson_items`: array O(1), object O(logN)** | Unknown | Member lookup O(N) | O(N) |
| Extended types | **Long integers / hex / binary / JSON5** | Partial | Partial | None |
| JSON5 | **Supported (off by default, can be enabled)** | Partial | ❌ | ❌ |
| Code size and readability | **Clear structure, bilingual comments** | About 20k lines, macro-dense | Larger (templates) | Small |

### 8.2 vs cJSON

**Architectural differences**

cJSON is the most classic C JSON library; its design goals are readability and ease of use, not performance:

* One `malloc` per node, strings always copied
* No memory pool, no in-place reuse, no streaming interface
* Doubly linked list for child nodes (O(1) deletion, but 8 extra bytes per node)

LJSON's interfaces **deliberately reference cJSON** (`json_get_object_item` / `json_get_array_item` / `json_create_xxx` naming and semantics are highly consistent), so migration cost is low.

**Measured gap** ([6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files), in ms, RAW mode 8 vs cJSON)

| Dataset | Parse | Formatted print | Compact print |
|--------|-----:|-----------:|---------:|
| `1000xtwitter.json` (602 MB) | 190 vs **1464** | 202 vs **985** | 150 vs **909** |
| `1000xcitm_catalog.json` (1647 MB) | 456 vs **3324** | 419 vs **1598** | 277 vs **1428** |
| `100xcanada.json` (215 MB) | 102 vs **1851** | 102 vs **5883** | 74 vs **5886** |

* **7.3~18×** faster parsing
* **3.8~80×** faster printing, with the **float-heavy canada gap largest** — the combined benefit of in-house ldouble and RAW's original number slices

**When cJSON is still the right choice**: the project is deeply tied to cJSON, the JSON is tiny and sparse, or you value "extremely few lines of code, readable by everyone" more.

### 8.3 vs RapidJSON

**Architectural differences**

* RapidJSON is a header-only library implemented with **C++ templates** and **requires a C++ compiler**; LJSON is pure C, so it fits into C projects and cross-compiles to environments with no C++ runtime.
* RapidJSON offers DOM and SAX styles with complete functionality; LJSON offers 8 parse modes × 5 print modes, plus **true streaming file handling** and **zero heap allocation**.
* Templates cost larger build artifacts and slower compilation; LJSON is two `.c` files and compiles extremely fast.

**Measured gap** ([6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files), RAW vs RapidJSON, in ms)

| Dataset | Parse | Formatted print | Compact print |
|--------|-----:|-----------:|---------:|
| `1000xtwitter.json` (602 MB) | 190 vs **834** | 202 vs **707** | 150 vs **612** |
| `1000xcitm_catalog.json` (1647 MB) | 456 vs **1373** | 419 vs **1050** | 277 vs **666** |
| `100xcanada.json` (215 MB) | 102 vs **330** | 102 vs **742** | 74 vs **590** |

* **3.0~4.4×** faster parsing
* **2.4~8.0×** faster printing

**When RapidJSON is still the right choice**: the project is already C++, needs Schema validation or a complete UTF-16/32 transcoding system, or you trust its long-term community ecosystem more.

### 8.4 vs yyjson

**Core conclusion**

> **RAW mode lets LJSON win on yyjson's strongest `insitu_pool` path, with nodes half the size and a pool only a few dozenths as large.**
> First commit: LJSON **2019.10**, yyjson **2020.10**.

yyjson makes four aggressive optimizations on the read-only path (architecturally roughly "LJSON's DOM reuse mode + aggressive read-only optimizations"):

1. **Non-standard string terminator**: uses `\0\0\0\0` (4) instead of the standard C string terminator, reducing boundary checks
2. **Macro-unrolled loops**: heavy use of macros to manually unroll parse loops, squeezing the instruction pipeline
3. **Redundant pre-allocation**: allocate one large block (about 12× the input) at once to store the object structures, avoiding frequent realloc
4. **Read-only, not editable**: the parsed structure cannot be modified (hence val can be 16 bytes)

These make yyjson shine in **read-only** scenarios and also draw the boundary of its applicability; the current measured wins and losses are in the table below.

**Measured wins and losses** ([6.2.1 One-Shot Parse and Print Measurements on Huge Files](#621-one-shot-parse-and-print-measurements-on-huge-files) / [6.2.2 Repeated Parse and Print Measurements on Files](#622-repeated-parse-and-print-measurements-on-files), larger speed is better)

| Comparison | LJSON RAW | yyjson `insitu_pool` | Result |
|------|----------:|---------------------:|------|
| Parse `1000xtwitter.json` (huge file) | 3.096 | 2.064 | **LJSON +50%** |
| Parse `100xcanada.json` (huge file, float heavy) | 2.055 | 1.053 | **LJSON +95%** |
| Parse `1000xcitm_catalog.json` (huge file 1647 MB) | 3.528 | pool allocation failed | **LJSON completes, yyjson missing** |
| Parse `twitter.json` / `citm_catalog.json` / `canada.json` (1000 repeats) | 3.717 / 4.458 / 2.511 | 3.584 / 3.797 / 1.311 | **+4% / +17% / +92%** |
| Formatted print `1000xtwitter.json` / `1000xcitm_catalog.json` / `100xcanada.json` (huge files) | 2.912 / 3.839 / 2.055 | 2.086 / 2.599* / 0.586 | **Leads across the board**, canada 3.5× |
| Compact print `twitter.json` / `canada.json` (repeats) | 7.962 / 4.784 | 5.758 / 1.129 | **+38% / 4.2×** |
| Compact print `citm_catalog.json` (repeats) | 9.565 | 10.02 | yyjson about 4% faster (**only loss**) |
| Editable parse `twitter.json` (repeats) | 2.81 (mode 3) | 1.387 (`mut:insitu_pool`) | **LJSON 2.03×** |
| Editable format / unformat (`twitter.json`) | 4.786 / 6.504 | 3.622 / 4.835 | **LJSON faster across the board** |

\* On `1000xcitm_catalog.json` yyjson's pool mode failed; using its fastest available read-only mode (2.599 GB/s) as the reference, RAW is still 48% faster.

**Why these results?**

* **Why RAW parse can win**: tape items are only 8 bytes and contiguous, containers need no end items, strings and numbers only record `(offset, value)` with no copy or numeric conversion, and printing `memcpy`s escaped sequences directly. yyjson's 16-byte val + `repeat16` bulk scan is excellent, but it also has to maintain INSITU rewriting and a 12× reserved pool.
* **Float-heavy gap is largest**: every value in canada is a geographic coordinate; RAW keeps the original numbers and prints the original representation, bypassing dtoa entirely, while yyjson has to convert every number to a string.
* **Why LJSON leads in editable mode**: yyjson's `mut` needs an extra `yyjson_doc_mut_copy` deep copy, doubling memory; LJSON's reuse mode is natively editable, and RAW is semi-editable (change values, not hierarchy).
* **Why yyjson's pool fails on `1000xcitm_catalog.json`**: `yyjson_read_max_memory_usage` estimates about 12× the input, so a 1.7 GB file needs a 20 GB-class reservation and `malloc pool` fails outright; LJSON's tape and true streaming modes decouple memory from file size.
* **The only loss**: citm's compact printing (1000 repeats) is only about 4% slower; this data is dominated by long strings and integers with extremely dense indentation, where yyjson's read-only copy path still has a slight edge in pure-copy form. On the huge-file shape of the same data, RAW compact printing (5.807 GB/s vs 5.566 GB/s for the fastest INSITU read-only mode) is already about 4% ahead.
* **Why does yyjson's read-only mode still win on some shapes?** Four factors: a single mode, aggressive resource use (redundant pre-allocation), non-standard features (4 trailing `\0`, unaligned access), and macro loop unrolling; whereas LJSON supports standard C strings and does not need to "copy one and append 4 zeros at the tail" before parsing standard strings.

**Architectural capability differences (the key to choosing)**

| Capability | LJSON | yyjson |
|------|:------:|:------:|
| True streaming parse (constant memory for GB-scale files) | **✅** | ❌ |
| True streaming print | **✅** | ❌ |
| Reuse mode editable (no conversion) | **✅** | ❌ |
| Standard C string / read-only character sequence | **✅** | ❌ (4 trailing `\0`, INSITU rewrites the input) |
| Memory footprint on huge-file parse | tape decoupled from file size, can be constant | About 12× input reserved |
| Node size | **8 B (RAW) / 32 B (editable)** | 16 B |
| Code readability | High (clear structure, bilingual comments) | Low (about 20k lines, macro-dense) |

**One-sentence summary**

> **yyjson is a sharp scalpel** (focused on extreme read-only parse performance);
> **LJSON is a complete toolbox, and the sharpest tool in it is already faster** (RAW mode).
>
> If you want "read-only, all in memory, extreme parse speed", RAW is now worth trying first;
> if you need **message handling, streaming, editability, low memory on huge files, maintainability**, LJSON has almost no rival.

### 8.5 Decision Tree: Which One Should I Pick?

```
What is your JSON processing need?
│
├─ Data in memory, parsed once, read-only, extreme speed
│     └─ ★ LJSON mode 8 (RAW, measured faster than yyjson insitu_pool across the board)
│
├─ Data in memory, change values but not structure
│     └─ ★ LJSON mode 8 semi-editable interfaces (rjson_set_xxx_value)
│
├─ Data in memory, add/remove/modify nodes
│     └─ ★ LJSON mode 3 (editable reuse, measured 1.7~2.5× faster than yyjson editable mode)
│
├─ High-frequency messaging, parse/print in a loop
│     └─ ★ LJSON mode 8 + RAW print + zero heap allocation (see [4.2 Recommended: The Zero-Heap-Allocation Mode](#42-recommended-the-zero-heap-allocation-mode))
│
├─ File is very large (hundreds of MB ~ GB scale)
│     ├─ Need a DOM tree    → LJSON mode 5 (parse while reading + pool)
│     └─ No DOM tree needed → ★ LJSON mode 7 (constant-level memory for the whole flow)
│
├─ Generate a very large JSON file
│     └─ ★ LJSON SAX → file (generate while writing)
│
├─ Pure C project / no C++ runtime / cross compilation / embedded RTOS
│     └─ ★ LJSON (pure C99, zero dependencies, no SIMD requirement)
│
└─ Need JSON5 / long integers / hex / binary extension
      └─ ★ LJSON (native support)
```

---

## 9. FAQ

**Q1: Is JSON5 supported by default?**
No. The default configuration is **speed first**: the two JSON5 features on the parse hot path (comments `JSON_PARSE_SKIP_COMMENT`, single-quoted/unquoted keys `JSON_PARSE_SPECIAL_QUOTES`) default to **0**. Set them to 1 in `json.c` and rebuild when needed. Note that enabling them reduces parse speed. All configurations apply to DOM / SAX / RAW simultaneously.

**Q2: Which mode should I use for parsing and printing respectively?**
For extreme parsing use **mode 8 (RAW coordinate-index DOM)**, to restructure the tree use **mode 3 (reuse mode)**; for printing, if the data already lives in your business structures use **SAX direct printing**, and if you already have a RAW tape use `rjson_print_format` / `rjson_print_unformat`. See [3.3 Mode Selection Guide](#33-mode-selection-guide).

**Q3: Why isn't LJSON as fast in my program as in the README?**
Check four things first: ① are you using `-O2`; ② are speed-affecting JSON5 switches on (comments, special quotes); ③ did you pick the right mode (mode 1 slowest, RAW fastest); ④ are you reusing `rjson_dom_t` / `json_print_ptr_t`. Also check the timing convention — in the README, modes 4/5/7 times include file I/O.

**Q4: Can I delete a single node in memory-pool mode?**
No. Memory blocks can only be allocated and freed as a whole. To free individually, use mode 1 (classic malloc).

**Q5: Reuse mode modified my original buffer — what do I do?**
That is by design (the cost of zero copy). If you cannot accept it, use mode 2 (`json_fast_parse_str`) to copy one, or use **mode 8 (RAW)** — it does not modify the original character sequence at all.

**Q6: Can I upgrade directly from v3 to v5?**
No. Since v5.0.0 the editable object on 64-bit systems shrank from 40 bytes to 32 bytes, **incompatible with v3.x.x**; update your calling code along with the upgrade.

**Q7: Can I use only the numeric engine?**
Yes. Just compile `jnum.c` and include `jnum.h`; it does not depend on `json.h`.

**Q8: Is `ldouble`'s output the same as `printf`?**
It agrees within the precision range and always outputs the shortest exact representation. For strict standard library behavior, use `-DJSON_DTOA_ALGORITHM=1` to switch to `sprintf`.

**Q9: Is Windows supported?**
Yes. Open `MSC\ljson\ljson.sln` with Visual Studio 2022; MinGW also works. Under MSVC the library automatically turns off manual loop unrolling **in the numeric engine** (`JNUM_MANUAL_LOOP_UNFOLD=0`) and makes `jnum_atoi` and friends non-inline, because measurements showed that is faster; `JSON_MANUAL_LOOP_UNFOLD` in `json.c` is enabled by default on both gcc and MSVC (see [7.17](#717-branch-prediction-compile-time-configuration-and-loop-unrolling)).

**Q10: How large a file can it handle?**
Theoretically there is no limit. The SAX file-stream mode (mode 7) uses **constant-level** memory; RAW's tape is decoupled from file size, and on the 1.7 GB citm_catalog all LJSON modes complete normally while yyjson's pool mode fails allocation due to excessive reservation.

**Q11: Why not use SIMD?**
Once you depend on SIMD, you must write a set of code for every architecture and do CPU feature detection at runtime, reducing portability and maintainability. LJSON's choice: **build performance on algorithms and data structures so it is equally fast on all architectures** — RAW mode's performance proves this path works.

**Q12: How do I speed up parsing of fixed-format messages even more?**
Use [4.7 Two Ways to Speed Up Message Parsing](#47-two-ways-to-speed-up-message-parsing): ① on an array or large object, first extract a contiguous array with `json_get_items` / `rjson_get_items` for O(1) indexing and O(logN) binary lookup by key; ② when field order is fixed, feed the last node into `prev` for continued lookup. The two can be stacked.

**Q13: Where is the full code for the zero-heap-allocation mode?**
In [4.2 Recommended: The Zero-Heap-Allocation Mode](#42-recommended-the-zero-heap-allocation-mode): RAW zero-heap mode is the first choice, reuse zero-heap mode the second; both examples are there.

**Q14: Can RAW mode modify data?**
It can **change values**, but cannot change container values or add/remove nodes. Use `rjson_set_string_value` / `rjson_set_binary_value` / `rjson_set_number_value` / `rjson_set_key`; new values are appended to `mems[1]` as escaped strings. For a fully editable tree, convert with `rjson_to_mutdom` or just use mode 1/2/3. Examples in [4.9 RAW Semi-Editable Interfaces](#49-raw-semi-editable-interfaces).

**Q15: Are RAW interface strings pre-escape or post-escape?**
Except for `rjson_set_tape_string`, whose parameter is a pre-escape string, **all string parameters and results are escaped character sequences**. Character sequences in `mems[0]` may have no trailing 0, while every edited string in `mems[1]` ends with a null character; interfaces that need to scan to the end require a trailing 0 in the parameter, while the rest use the explicit length in `info.len` (e.g. `printf("%.*s", (int)jstr.info.len, jstr.str)`).

**Q16: Is the binary extension type `<len:data>` standard JSON?**
No, it is an LJSON **extension**. It is for scenarios where raw binary data must be carried in one JSON value; standard JSON parsers cannot recognize it, so use it only when interoperating within the LJSON ecosystem.

---

## 10. References and License

**Reference code**

* Referenced the [cJSON](https://github.com/DaveGamble/cJSON) implementation; the `utf16_literal_to_utf8` function comes entirely from cJSON

**Comparison subjects**

* [cJSON](https://github.com/DaveGamble/cJSON)
* [RapidJSON](https://github.com/Tencent/rapidjson)
* [yyjson](https://github.com/ibireme/yyjson)
* [nativejson-benchmark](https://github.com/miloyip/nativejson-benchmark) (source of the test samples)

The comparison programs are in this repository's [benchmark](./benchmark) folder: `json_test.sh` (full mode comparison), `yyjson_test.c`, `rapidjson_test.c`, `cjson_test.c`, `strdup_test.c`, and `benchmark.sh` (numeric engine benchmark).

**Build system**

* [IMAKE / CBuild-ng](https://github.com/lengjingzju/cbuild-ng) (optional, for `make` and cross-compilation install)

**License**

* **MIT** (see `SPDX-License-Identifier: MIT` at the top of the source)

**Contact**

* Phone: +86 18368887550
* wx/qq: 1083936981
* Email: lengjingzju@163.com 3090101217@zju.edu.cn
