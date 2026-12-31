# LJSON

![License](https://img.shields.io/badge/license-MIT-brightgreen.svg) ![Language](https://img.shields.io/badge/language-C99%20%2F%20C11-blue.svg) ![Version](https://img.shields.io/badge/version-v5.1.0-orange.svg) ![Dependencies](https://img.shields.io/badge/dependencies-0-success.svg) ![SIMD](https://img.shields.io/badge/SIMD-not%20required-brightgreen.svg) ![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows%20%7C%20RTOS-lightgrey.svg) ![Modes](https://img.shields.io/badge/parse%20modes-8-blueviolet.svg) ![Print](https://img.shields.io/badge/RAW%20printing-blueviolet.svg)

[English Edition](./README.md)

> **一句话认识 LJSON**
>
> **LJSON 是一个库、两个引擎、两套 DOM、支持 SAX、支持真流式：既是完整支持 JSON5 的全能 JSON 引擎，也是业界最快的数值字符串双向转换引擎；32 字节的可编辑 DOM 与 8 字节的坐标索引 DOM（RAW）各司其职。**
>
> 它用 **纯 C99** 写成、**零第三方依赖**、**不依赖任何 CPU 特性（没有 SIMD、没有内联汇编）**。在 RAW 模式下，它用**只有 yyjson 一半大的节点**，把解析与格式化打印做到了**基本全面超越 yyjson 内存池模式**：既能零堆分配循环，又能真流式处理 GB 级文件，还保持了可维护的纯 C 结构。性能全部来自**算法、数据结构与工程权衡**，而不是靠压榨某一条指令集。

> **为什么是 LJSON：开局先看这十件事**

| # | 卖点 | LJSON 的做法 | 对使用者的意义 |
|:--:|------|------|------|
| 1 | **纯 C99，零依赖** | 只用到 `<string.h>` / `<stdlib.h>` / `<stdio.h>` 等标准头；`jnum.c` 与 `json.c` 两个文件即可编译 | 嵌入式、RTOS、裸机、交叉编译全都能过；编译速度极快 |
| 2 | **不依赖 CPU 特性** | 没有 SIMD、没有内联汇编；用到的编译器内建（`__builtin_clzll`、`_umul128`、`__int128`）全部有可移植的 C 回退实现 | 换架构不改代码，ARM/x86/RISC-V/MIPS 表现一致 |
| 3 | **8 字节坐标 DOM，节点只有 yyjson 一半** | RAW 模式的 `rjson_object` = 8 字节（yyjson 的 `yyjson_val` 是 16 字节），tape 项数与 yyjson val 数相等，写入总字节更少 | 同等数据下 tape 约为输入的几十分之一；twitter 只需约 213 KB，而 yyjson 内存池按官方公式预留约 12 倍输入（7.2 MB） |
| 4 | **RAW 模式基本全面超越 yyjson 内存池** | 在 twitter / citm_catalog / canada 三个样本上，RAW 的解析与格式化打印全面快过 yyjson 最强的 `insitu_pool`，浮点密集样本领先 2~3 倍 | 极限只读路径不再是别人的专利，且 LJSON 仍保持可编辑、真流式、标准 C 字符串 |
| 5 | **8 种解析模式** | 经典 DOM / 内存池 DOM / 复用 DOM / 文件流 DOM / 文件流+内存池 DOM / SAX / SAX 文件流 / **RAW 坐标索引 DOM** | 小消息、大文件、只读扫描、可编辑树、坐标索引，各有最优解 |
| 6 | **5 种打印路径与真流式** | DOM→字符串/文件、SAX→字符串/文件、RAW→字符串（format/unformat）；边读边解析、边打印边写 | 1 GB JSON 也能用 KB 级内存完成格式化转换；RAW 打印每轮一次算足容量、之后全是 memcpy |
| 7 | **可编辑 + 零拷贝兼得** | 复用模式（模式3）原地复用原始字符串并**天然可编辑**（yyjson 需要额外转换一份）；RAW 则是**半可编辑**，改值不动层级 | 既要快又要改数据的场景，LJSON 是少数可行解 |
| 8 | **零堆内存分配** | 首次分配后，循环解析/打印期间库内部**不再进行任何堆分配** | 高频消息收发无内存碎片、无分配抖动、延迟可预测 |
| 9 | **自研 ldouble 数值引擎** | 浮点→字符串耗时约为 `snprintf` 的 **0.25%~10%**；字符串→数值比 `strtod` 快 **2~19 倍** | 浮点密集 JSON（如地理/时序数据）的打印性能直接拉开一个数量级 |
| 10 | **工程可维护性** | 结构清晰、每个接口都有**中英文双语注释**；接口风格参考 cJSON | 能读、能改、能二次开发，不是只能膜拜的黑盒 |

一句话总结：**在任何场景下都能选到接近最优路径，同时在最极端的只读坐标路径上也跑赢以极限性能著称的 yyjson 内存池模式。**

![JSON性能对比图](./image/json_cmp_chart_zh-cn.png)

![JSON性能对比表](./image/json_cmp_table_zh-cn.png)

---

- [1. 项目定位](#1-项目定位)
  - [1.1 双模引擎与两套 DOM](#11-双模引擎与两套-dom)
  - [1.2 "通用最强"的含义](#12-通用最强的含义)
  - [1.3 版本与兼容性](#13-版本与兼容性)
- [2. 主要特性](#2-主要特性)
  - [2.1 JSON 引擎特性](#21-json-引擎特性)
  - [2.2 数值引擎（LDOUBLE）特性](#22-数值引擎ldouble特性)
  - [2.3 支持的数据类型](#23-支持的数据类型)
- [3. 架构：8 种解析模式 × 5 种打印模式矩阵](#3-架构8-种解析模式--5-种打印模式矩阵)
  - [3.1 八种解析模式](#31-八种解析模式)
  - [3.2 五种打印模式](#32-五种打印模式)
  - [3.3 选型建议](#33-选型建议)
  - [3.4 模式组合矩阵](#34-模式组合矩阵)
- [4. 快速上手](#4-快速上手)
  - [4.1 先说接口文档在哪](#41-先说接口文档在哪)
  - [4.2 首选方案：零堆内存分配模式](#42-首选方案零堆内存分配模式)
  - [4.3 最小示例：解析 → 取值 → 打印](#43-最小示例解析--取值--打印)
  - [4.4 RAW 最小示例：解析 → 取值 → 打印](#44-raw-最小示例解析--取值--打印)
  - [4.5 内存池模式与复用模式](#45-内存池模式与复用模式)
  - [4.6 RAW 模式的复用与访问加速](#46-raw-模式的复用与访问加速)
  - [4.7 消息解析的两种加速模式](#47-消息解析的两种加速模式)
  - [4.8 增删改：编辑接口](#48-增删改编辑接口)
  - [4.9 RAW 半可编辑接口](#49-raw-半可编辑接口)
  - [4.10 SAX 解析：回调驱动](#410-sax-解析回调驱动)
  - [4.11 SAX 打印：不建 DOM 直接输出](#411-sax-打印不建-dom-直接输出)
  - [4.12 文件流式解析与打印](#412-文件流式解析与打印)
  - [4.13 数值引擎单独使用](#413-数值引擎单独使用)
  - [4.14 二进制扩展类型](#414-二进制扩展类型)
- [5. 编译与运行](#5-编译与运行)
  - [5.1 编译与安装方法](#51-编译与安装方法)
  - [5.2 编译开关](#52-编译开关)
  - [5.3 运行方法](#53-运行方法)
  - [5.4 调试方法](#54-调试方法)
  - [5.5 解析配置](#55-解析配置)
- [6. 性能测试](#6-性能测试)
  - [6.1 测试说明与环境](#61-测试说明与环境)
  - [6.2 Intel i7-1260P（v5.1.0）](#62-intel-i7-1260pv510)
  - [6.3 ARM Cortex-A53（历史数据，v3 时期）](#63-arm-cortex-a53历史数据v3-时期)
  - [6.4 Intel i7-10700（历史数据，v3 时期）](#64-intel-i7-10700历史数据v3-时期)
  - [6.5 数值转换性能](#65-数值转换性能)
- [7. LJSON 为什么这么快：代码级深度解析](#7-ljson-为什么这么快代码级深度解析)
  - [7.1 方法论：测量 → 分析 → 优化 → 验证](#71-方法论测量--分析--优化--验证)
  - [7.2 优化层次模型：收益从哪里来](#72-优化层次模型收益从哪里来)
  - [7.3 阿姆达尔定律视角：先选路再抠指令](#73-阿姆达尔定律视角先选路再抠指令)
  - [7.4 算法与框架：模式矩阵与坐标索引 tape](#74-算法与框架模式矩阵与坐标索引-tape)
  - [7.5 冷热分离与两阶段字符串解析](#75-冷热分离与两阶段字符串解析)
  - [7.6 局部变量与寄存器驻留](#76-局部变量与寄存器驻留)
  - [7.7 场景针对性：空白与分隔符的概率分层](#77-场景针对性空白与分隔符的概率分层)
  - [7.8 数据去关联：独立索引展开](#78-数据去关联独立索引展开)
  - [7.9 打印热路径：局部 cur + SYNC 宏 + 多分配 64 字节](#79-打印热路径局部-cur--sync-宏--多分配-64-字节)
  - [7.10 数据结构：32 字节 json_object 与 8 字节 rjson_object](#710-数据结构32-字节-json_object-与-8-字节-rjson_object)
  - [7.11 链表设计：O(1) 追加的单向循环链表](#711-链表设计o1-追加的单向循环链表)
  - [7.12 内存复用：bump 池、打印缓冲与零堆分配循环](#712-内存复用bump-池-打印缓冲与零堆分配循环)
  - [7.13 零拷贝与坐标不修改原串](#713-零拷贝与坐标不修改原串)
  - [7.14 空间换时间：查表法、信息记录与访问加速](#714-空间换时间查表法-信息记录与访问加速)
  - [7.15 快速整除：把除法换成乘法](#715-快速整除把除法换成乘法)
  - [7.16 批量操作与可移植回退](#716-批量操作与可移植回退)
  - [7.17 分支预测、编译期配置与循环展开](#717-分支预测-编译期配置与循环展开)
  - [7.18 真流式：把 I/O 压进解析/打印流水线](#718-真流式把-io-压进解析打印流水线)
  - [7.19 精度换效率：ldouble 的取舍](#719-精度换效率ldouble-的取舍)
  - [7.20 优化清单总表](#720-优化清单总表)
- [8. 横向对比：LJSON vs yyjson / RapidJSON / cJSON](#8-横向对比ljson-vs-yyjson--rapidjson--cjson)
  - [8.1 一图看懂](#81-一图看懂)
  - [8.2 vs cJSON](#82-vs-cjson)
  - [8.3 vs RapidJSON](#83-vs-rapidjson)
  - [8.4 vs yyjson](#84-vs-yyjson)
  - [8.5 决策树：我该选哪个](#85-决策树我该选哪个)
- [9. 常见问题（FAQ）](#9-常见问题faq)
- [10. 参考与许可](#10-参考与许可)

---

## 1. 项目定位

### 1.1 双模引擎与两套 DOM

LJSON 在一个仓库里提供了两套可以独立使用、也可以深度协同的引擎：

| 引擎 | 源码 | 头文件 | 职责 | 能不能单独用 |
|------|------|--------|------|:------------:|
| **JSON 引擎** | `json.c` | `json.h` | JSON5 文本的解析与生成：DOM / SAX / RAW 三范式、真流式文件 I/O、内存池、原地复用、零堆分配、`json_items` / `rjson_items` 访问加速 | ✅ |
| **数值引擎（jnum）** | `jnum.c` | `jnum.h` | 数值 ↔ 字符串双向高速转换：整数 / 长整数 / 十六进制 / 双精度浮点，自研 **ldouble** 算法 | ✅ 只编 `jnum.c` 即可 |

JSON 引擎内部有两套 DOM 表示：

| DOM | 节点 | 定位 | 数据模型 |
|-----|------|------|----------|
| **可编辑 DOM** | `json_object`，32 字节 | 通用、可增删改查、链表树 | 值原地保存，字符串是标准 C 字符串 |
| **坐标索引 DOM（RAW）** | `rjson_object`，8 字节 | 极速解析/打印、半可编辑、零拷贝 | 连续 tape 数组 + 原始字符序列的 `(offset, value)` 坐标 |

**两者的协同点**：JSON 打印时每一个数字都要经过"数值 → 字符串"转换。LJSON 没有用 `sprintf`，而是让打印路径直接调用自研的 `jnum_dtoa`；RAW 模式打印二进制扩展头 `<len:data>` 则调用 `jnum_itoa`。这一个决定，就是浮点密集数据（如 `canada.json`）上打印性能比 cJSON 快一个数量级的直接原因。

### 1.2 "通用最强"的含义

LJSON 的定位是**通用 JSON 库**，不是跑分专用库。它的目标函数里同时有五个变量：

```
性能  +  内存占用  +  可编辑性  +  流式能力  +  可维护性
```

这解释了它和"极限派"库的分野：

* **极限派**（如 yyjson 的只读模式）：把某一个点做到极致，代价是**放弃流式、放弃原地可编辑、放弃标准 C 字符串、放弃代码可读性**，并按约 12 倍输入预留内存池。
* **LJSON**：提供完整的模式矩阵，让每种场景都能匹配最接近最优的路径；RAW 模式用**更小的节点、更少的内存、同样的纯 C 写法**在这条极限路径上完成反超，同时不牺牲上述任何一项能力。

用一句话概括它的架构哲学：

> **没有绝对最优的模式，只有最合适的模式。**
> 与其把所有场景都塞进一种实现里妥协，不如把选择权交给使用者 —— 但要保证每一种选择都不慢。

### 1.3 版本与兼容性

* 当前版本：**v5.1.0**（`JSON_VERSION` = `0x050100`）
* 诞生时间：**2019 年 10 月**
* **重要兼容性说明**：64 位操作系统上，从 **v5.0.0** 开始，可编辑 JSON 对象由 **40 字节**压缩到 **32 字节**，解析速度提升 **5%~10%**，**与 v3.x.x 版本不兼容**。从 v3 升级到 v5 时请一并更新调用代码。v5.1.0 版本新增 RAW 模式，由 `JSON_RAW_APIS_SUPPORT` 控制，默认开启。

---

## 2. 主要特性

### 2.1 JSON 引擎特性

**① RAW 模式基本全面超越 yyjson 内存池**

在 `1000xtwitter.json`（602 MB）、`1000xcitm_catalog.json`（1647 MB）、`100xcanada.json`（215 MB）三个样本，以及三份原始文件的 1000 次重复解析/打印上：

* RAW 解析速度 **2.055~3.528 GB/s**（大文件）与 **2.511~4.458 GB/s**（重复口径），对比 yyjson 最强的 `insitu_pool` 全面领先：twitter 重复解析 +4%、citm +17%、canada **+92%**；大文件上 canada 快 **95%**、twitter 快 **50%**、citm 快 **2.4 倍**。
* RAW 格式化打印在三个样本上全部领先，浮点密集的 canada 约 **3.5 倍**；压缩打印在 canada 快 **2.8~4.2 倍**，twitter 快 **13~38%**，citm 的 1000 次重复口径仅慢约 **4%**（大文件口径已反超约 **4%**）。
* RAW 的节点是 **8 字节**，只有 yyjson `yyjson_val`（16 字节）的一半；twitter 的 tape 约 213 KB，而 yyjson 内存池按官方 `yyjson_read_max_memory_usage` 预留约 7.2 MB。在 1.7 GB 大文件上，yyjson 池模式因 `malloc pool` 失败而缺测，LJSON RAW 与其他模式全部完成。

完整数据与分析见 [6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测)、[6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)与 [8. 横向对比](#8-横向对比ljson-vs-yyjson--rapidjson--cjson)。

**② 完整 JSON5 支持（默认关闭以保证速度，按需开启）**

支持十六进制、注释、尾逗号、单引号/无引号键、字符串内特殊字符、`NaN`/`Infinity` 等现代 JSON 特性。

> ⚠️ **重要**：部分 JSON5 特性会显著影响解析热路径，**默认配置是关闭的**（以速度优先）。需要时在 `json.c` 中把对应宏置 1 重新编译即可，详见 [5.5 解析配置](#55-解析配置)。
> 其中 `JSON_PARSE_SKIP_COMMENT`（注释）与 `JSON_PARSE_SPECIAL_QUOTES`（单引号/无引号键）**默认关闭且对速度影响最大**。

**③ 真流式文件处理**

* 解析：**边读文件边解析**，不是读完再解析
* 打印：**边打印边写文件**，不是打印完再写
* SAX + 文件流配合，内存占用降为**常数级**：即使 1 GB 的 JSON 文件，也能用 KB 级内存完成格式化转换

**④ 多层次内存管理**

| 层次 | 做法 | 收益 |
|------|------|------|
| 经典分配 | `malloc` / `free` 逐节点 | 通用、可单独释放 |
| 内存池 | 大块内存 bump 分配 | 无碎片、分配近乎零成本 |
| 字符串原地复用 | 直接把原始缓冲区当作键与字符串的存储点 | 零拷贝，省一次 memcpy 与一次 malloc |
| 坐标 tape 复用 | `rjson_dom_t` 的 `size/ptr/offset` 与 `mems` 保留复用 | 每轮 0 次堆分配、无页表抖动 |
| 零堆分配循环 | 首次分配后持续复用 | 循环期间库内零 `malloc`，延迟可预测 |

**⑤ 内存复用（三重含义）**

1. **原始数据直接作为键和字符串的存储点**（原地复用）
2. **多次解析和打印时一直复用同一块内存**，库内部都无需进行堆内存分配
3. **RAW 的编辑值追加进 `mems[1]`**，原始字符序列保持只读，编辑与解析共用一块单块缓冲

反复申请/释放大块内存会带来页表与 TLB 抖动；把同一块内存留在循环里复用，实测在高频循环解析/打印场景可带来 **40%~60%** 的吞吐提升。

**⑥ 扩展数据类型**

除标准 JSON 类型外，还支持：长整型（64 位）、十六进制数、**二进制数据扩展（格式 `<len:data>`）**、RAW 专用 `JSON_RNUM` / `JSON_KEY`。

**⑦ 紧凑对象**

可编辑 DOM 的 `json_object` 为 **32 字节**（v5.0.0 起），RAW 的 `rjson_object` 只有 **8 字节**（v5.1.0 起）：一个 `uint32_t keyval`（移位掩码存放 type/provided/escaped/value）+ 一个 `uint32_t offset`。详见 [7.10 数据结构](#710-数据结构32-字节-json_object-与-8-字节-rjson_object)。

**⑧ 开发者友好**

* 接口参考 [cJSON](https://github.com/DaveGamble/cJSON) 设计，迁移成本极低
* 纯 C 实现，无第三方库依赖
* 支持 gcc / clang / MSVC 等多种编译器，x86 / ARM / RISC-V 等多种架构
* 每个接口都有**中英文双语注释**，RAW 段明确说明"转义后字符串 / 尾 0"的口径
* C11 `_Generic` 泛型接口 + C++ 重载接口，一套 API 通吃所有类型

### 2.2 数值引擎（LDOUBLE）特性

**字符串 → 数值（atod）**

* 在 v5.0.6 基准的单用例中比标准库 `strtod` 快 **2~19 倍**（分组均值 **4~18 倍**）

**数值 → 字符串（dtoa）**

* 耗时约为 `snprintf` 的 **0.25%~10%**，单用例快 **10~390 倍**；分组均值 Linux **12~59 倍**、Windows **20~268 倍**
* 拥有 **17 位精度**，且**始终输出最短精确表示**
* A~J 每个分组均值都快于 **grisu2**（**1.4~4.1 倍**，单用例最高 **16.7 倍**）；少数 Linux 单用例略慢
* A~J 每个分组均值都快于 **dragonbox**（**1.2~1.7 倍**，单用例最高 **3.1 倍**）；少数单用例略慢

> 注：LDOUBLE 为追求性能，边界处理追求**最短表示**而非机械的偶数舍入，不完全符合 IEEE-754 的严格往返约定。若你的场景需要标准库行为，编译时指定 `-DJSON_DTOA_ALGORITHM=1` 即可切回 `sprintf`。

> 完整分组数据与六子图见 [6.5 数值转换性能](#65-数值转换性能)。

### 2.3 支持的数据类型

`json.h` 中定义的 `json_type_t`：

| 类型 | 含义 | 对应的值成员 | 备注 |
|------|------|--------------|------|
| `JSON_NULL` | null | — | 无值成员 |
| `JSON_BOOL` | true / false | `vnum.vbool` | |
| `JSON_INT` | 32 位有符号整数 | `vnum.vint` | |
| `JSON_HEX` | 32 位无符号十六进制 | `vnum.vhex` | 扩展类型，打印带 `0x` 前缀 |
| `JSON_LINT` | 64 位有符号长整数 | `vnum.vlint` | 扩展类型 |
| `JSON_LHEX` | 64 位无符号长十六进制 | `vnum.vlhex` | 扩展类型，打印带 `0x` 前缀 |
| `JSON_DOUBLE` | 双精度浮点 | `vnum.vdbl` | ldouble 算法转换 |
| `JSON_STRING` | 字符串 | `vstr` + `istr` | 带长度与转义标记 |
| `JSON_BINARY` | 二进制数据 | `vbin` + `istr` | 扩展类型，格式 `<len:data>` |
| `JSON_ARRAY` | 数组 | `value.head` | 链表头 |
| `JSON_OBJECT` | 对象 | `value.head` | 链表头 |

数值引擎侧 `jnum.h` 中的 `jnum_type_t` 与之一一对应（`JNUM_NULL` / `JNUM_BOOL` / `JNUM_INT` / `JNUM_HEX` / `JNUM_LINT` / `JNUM_LHEX` / `JNUM_DOUBLE`）。

---

## 3. 架构：8 种解析模式 × 5 种打印模式矩阵

LJSON 的核心设计是**模式矩阵**：可编辑 DOM、SAX、RAW 三套范式，解析 8 种模式，打印按"输出目标 × 是否格式化"组合。理解这张矩阵，就理解了 LJSON 的全部。

### 3.1 八种解析模式

| 模式 | 名称 | 核心 API | 内存行为 | 可编辑 | 典型场景 |
|:----:|------|----------|----------|:------:|----------|
| **1** | DOM 经典模式 | `json_parse_str` | `malloc`/`free`，逐节点分配 | ✅ | 通用、小 JSON、需要随意增删节点 |
| **2** | DOM 内存池模式 | `json_fast_parse_str` | 大块内存池 bump 分配，无碎片 | ✅ | 中大型 JSON，追求低分配开销 |
| **3** | **DOM 复用模式** ⭐ | `json_reuse_parse_str` | 内存池 + 字符串**原地复用**（零拷贝） | ✅ | **高频解析、消息总线、既快又要改** |
| **4** | DOM 文件流模式 | `json_parse_file` | 边读边解析，`malloc` 分配 | ✅ | 大文件，避免一次性读入 |
| **5** | DOM 文件流 + 内存池 | `json_fast_parse_file` | 边读边解析 + 内存池 | ✅ | 大文件 + 低分配开销 |
| **6** | SAX 模式 | `json_sax_parse_str` | 回调驱动，不构建完整树 | — | 只需抽取/转换，内存敏感 |
| **7** | **SAX 文件流模式** ⭐ | `json_sax_parse_file` | 边读边解析 + 回调 | — | **GB 级文件的常数级内存处理** |
| **8** | **RAW 坐标索引 DOM** ⭐ | `rjson_parse_str` / `rjson_parse_common` | 8 字节 tape + 原始字符序列坐标，零拷贝、零堆复用 | 半可编辑 | **极速解析 / 转发、坐标随机访问、只读扫描** |

**八个模式的本质差别，只有四个正交开关**

不要被八个模式吓到，前七个模式的差别只来自三个正交的开关，模式 8 再多加一维"DOM 表示"：

```
┌─ 是否构建 DOM 树？ ─ DOM（1/2/3/4/5）     vs SAX（6/7）
├─ 内存从哪来？ ────── malloc（1/4）        vs 内存池（2/3/5）
└─ 数据从哪读？ ────── 内存字符串（1/2/3/6） vs  文件流（4/5/7）

┌─ DOM 表示 ───── 可编辑链表树（1/2/3/4/5） vs 坐标 tape（8） vs 不建树（6/7）
├─ 内存从哪来？ ── malloc（1/4）  vs 内存池（2/3/5） vs tape 复用（8）
├─ 字符串从哪来？─ 复制（1/2/4/5） vs 原地复用（3） vs 只读坐标（8）
└─ 数据从哪读？ ── 内存字符串（1/2/3/6/8） vs 文件流（4/5/7）
```

* **DOM vs SAX**：DOM 把整棵 JSON 树建出来，可以随意增删改查；SAX 只在回调里把事件交给你，不建树、内存常数级，但拿不到"整棵树"。
* **malloc vs 内存池**：内存池一次分配大块内存，之后内部 bump 分配（指针加一下就完事），**无法单独释放某个节点**，但可以一次性全部释放。
* **字符串 vs 文件流**：文件流是**真流式**，边读边解析，不需要先把整个文件读进内存。
* **链表树 vs 坐标 tape**：链表树是 32 字节节点 + 指针，便于改结构；tape 是连续 8 字节项数组，便于顺序扫描与按偏移随机访问，cache 友好、分配一次即可复用。
* **malloc vs 内存池 vs tape 复用**：内存池一次分配大块后 bump 分配；tape 连 `size`/`ptr` 都保留，重新解析只清 `offset`，循环期间**没有任何堆分配**。

**模式 3（复用模式）为什么特殊？**

它是唯一同时做到这三件事的模式：

1. 使用内存池（分配近乎零成本）
2. 字符串**原地复用**原始缓冲区（零拷贝，省一次 memcpy + 一次 malloc）
3. **保持可编辑**（yyjson 的复用模式是只读的，要编辑必须再转换一份，内存翻倍）

代价是：**原始 buffer 会被就地修改**，且在 json 使用期间不能释放。这也是它成为高频消息处理首选的原因。模式 8 出现后，不需要改结构的场景改用 RAW 更合适，但"既快又要改结构"的场景仍然是模式 3 的主场。

**模式 8（RAW）为什么特殊？**

1. `rjson_parse_common` 只建**坐标系**：每个 tape 项记录类型、长度/标志、以及指向原始字符序列的 `offset`，**不修改原始字符串**。
2. 容器项不写额外的 end 项：`value` 存直接子节点数，`offset` 存该容器在 tape 中的结束下标；打印按 `dom_cnt == parent_end` 闭合。
3. 字符串保存的是**转义后的字符序列**，打印时直接 `"` + `memcpy` 切片 + `"`，不需要逐字符转义。
4. 数字不解析成二进制数值，保存原文切片（`JSON_RNUM` 的长度），获取时再由 `rjson_get_number_value` 解析；`nan`/`inf`/`-inf` 用 `jnum_flag` 留在 `value` 里。
5. 半可编辑：`rjson_set_string_value` / `rjson_set_binary_value` / `rjson_set_number_value` / `rjson_set_key` 把转义后的新值追加到 `mems[1]` 并置 `provided=1`，**可以改变值，不能增删节点或改变容器层级**。

### 3.2 五种打印模式

**五种打印模式**

- DOM从json结构树打印到字符串
- DOM从json结构树流式打印到文件（边打印边写文件）
- SAX直接从数据打印到字符串
- SAX直接从数据流式打印到文件（边打印边写文件）
- DOM从raw tape结构树打印到字符串

五种打印路径的一览（通用接口 / 特化接口 / 输出目标）：

| 打印路径 | 通用接口 | 特化接口 | 输出目标 |
|----------|----------|----------|----------|
| DOM → 字符串 | `json_print_common` | `json_print_format` / `json_print_unformat` | 字符串 |
| DOM → 文件（真流式） | `json_print_common` | `json_fprint_format` / `json_fprint_unformat` | 文件 |
| SAX → 字符串 | `json_sax_print_start` + `json_sax_print_value` + `json_sax_print_finish` | `json_sax_print_format_start` / `json_sax_print_unformat_start` | 字符串 |
| SAX → 文件（真流式） | 同上 | `json_sax_fprint_format_start` / `json_sax_fprint_unformat_start` | 文件 |
| **RAW → 字符串** | **`rjson_print_common`** | **`rjson_print_format` / `rjson_print_unformat`** | 字符串 |

`json_print_choice_t` 里用 `format_flag`、`path`、`item_total`、`ptr` 一次性选好路径；四个 start 都是语法糖。

**DOM 打印通用接口是 `json_print_common(json, json_print_choice_t *choice);` ，4个特化接口如下**

| 模式 | DOM 打印 API | 说明 |
|:----:|--------------|------|
| DOM → 字符串（格式化） | `json_print_format(json, item_total, &len, ptr)` | 标准序列化 |
| DOM → 字符串（压缩） | `json_print_unformat(json, item_total, &len, ptr)` | 压缩输出 |
| DOM → 文件（格式化，**真流式**） | `json_fprint_format(json, item_total, path, ptr)` | 边打印边写 |
| DOM → 文件（压缩，**真流式**） | `json_fprint_unformat(json, item_total, path, ptr)` | 边打印边写 |

**SAX 打印公共三件套（SAX 的打印模式共用）**

| 阶段 | API | 作用 |
|------|-----|------|
| 开始 | `json_sax_print_start(json_print_choice_t *choice)` | 通用启动接口，通过 `choice` 决定"打印到字符串还是文件、格式化还是压缩" |
| 输出 | `json_sax_print_value(hd, type, jkey, value)` | 通用输出接口，所有类型的值都走它 |
| 结束 | `json_sax_print_finish(hd, length, ptr)` | 收尾，返回字符串（打印到字符串时）或刷新缓冲（打印到文件时） |

**SAX 打印四个特化的 start**

下面 4 个 start 都是 `json_sax_print_start` 的语法糖，只是把 `choice` 里的 `format_flag` 和 `path` 预先填好：

| 模式 | start API | 等价于 |
|:----:|-----------|--------|
| 1 | `json_sax_print_format_start(item_total, ptr)` | `choice.format_flag = true;  choice.path = NULL;` |
| 2 | `json_sax_print_unformat_start(item_total, ptr)` | `choice.format_flag = false; choice.path = NULL;` |
| 3 | `json_sax_fprint_format_start(item_total, path, ptr)` | `choice.format_flag = true;  choice.path = path;` |
| 4 | `json_sax_fprint_unformat_start(item_total, path, ptr)` | `choice.format_flag = false; choice.path = path;` |

> `ptr`（`json_print_ptr_t`）用于**复用打印缓冲**：传入后打印结果会一直复用 `ptr->p`，最后只需 `json_memory_free(ptr->p)` 释放一次。

**第五种：DOM从raw tape结构树打印到字符串**

通用接口是 `rjson_print_common(rjson_dom_t *dom, json_print_choice_t *choice)`，两个特化接口：

| 模式 | RAW 打印 API | 说明 |
|:----:|--------------|------|
| RAW → 字符串（格式化） | `rjson_print_format(dom, &len, ptr)` | 按 tape 顺序格式化输出，带缩进 |
| RAW → 字符串（压缩） | `rjson_print_unformat(dom, &len, ptr)` | 按 tape 顺序压缩输出 |

`rjson_print_common` 按 `choice->format_flag` 走 `_rjson_print_format` / `_rjson_print_unformat` 两套独立的 tape 遍历；`path` 必须为空（RAW 只支持打印到字符串），`item_total` 由 `dom->offset` 自动得到，`ptr` 同样用于复用打印缓冲。

### 3.3 选型建议

**先说结论：**

> **解析：追求极限用模式 8（RAW），要改树结构用模式 3（复用模式）。**
> **打印：数据本来就在业务结构里用 SAX 直打；已有 RAW tape 用 `rjson_print_*`。**

模式 8 在大文件与重复解析口径上都是 LJSON 自家最快的解析路径，且是**零拷贝 + 零堆分配**；模式 3 是唯一同时做到"内存池 + 原地复用 + 原生可编辑"的模式，代价是原始 buffer 会被就地修改、使用期间不能释放。

只有在以下情况才退回别的模式：

| 情况 | 改用 |
|------|------|
| 必须增删节点、长期持有部分子树 | 模式 1 / 3（可编辑 DOM） |
| 必须保留原始 buffer 不被修改 | 模式 2 / 8（字符串复制或只读坐标） |
| 数据来自超大文件，不想一次性读入 | 模式 5（要 DOM）或模式 7（不要 DOM） |
| 只需从超大文件里抽取少量字段 | 模式 7（SAX 回调） |
| 要按 key 反复查、按数组下标随机访问 | 模式 8 的 `rjson_get_items` / `rjson_get_array_item` |

**打印为什么默认 SAX 直打？**

因为 **DOM 是中间产物**。如果你的数据本来就在你自己的结构里（业务对象、数组、查询结果），那么"先建 DOM 再从 DOM 打印"完全是多余的两次转换：

```
❌ 你的数据 → 建 DOM（N 次 malloc + 挂链表）→ 遍历 DOM 打印 → 删 DOM
✅ 你的数据 → SAX 打印（一路写进缓冲区）
```

SAX 打印省掉了整棵 DOM 树的构建与销毁，打印吞吐实测可达 **8 GB/s 级**（见 [6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)）。

只有在以下情况才先建 DOM 再打印：

| 情况 | 改用 |
|------|------|
| 数据本来就是一份 JSON，你要"读进来改一改再输出" | DOM 解析 + DOM 打印 |
| 需要按 key 随机访问、多次修改、反复打印 | DOM 解析 + DOM 打印 |
| 需要格式化一份已有的 JSON 文件 | 模式 5/7 流式，或 `json_fprint_format` |
| 数据本来就是一份 JSON，只读转发或改值 | 模式 8 解析 + `rjson_print_*` |

**推荐组合一：模式 3 解析 + SAX 打印 + 零堆分配**

LJSON 为"高频消息收发"场景准备的经典答案，特点是：

* 解析复用内存池 `mem`，打印复用 `json_print_ptr_t` 的 `p`
* 循环期间**库内部零堆分配**
* 访问用 `json_get_items` 加速，且 `json_items_t` 也一直复用

**强烈推荐的组合：模式 8 解析 + RAW 打印 + 零堆分配**

这是 LJSON 为"高频消息收发与转发"场景准备的标准答案，完整代码见 [4.2 首选方案：零堆内存分配模式](#42-首选方案零堆内存分配模式)：`rjson_dom_t` 与 `json_print_ptr_t` 都只初始化一次，循环期间**库内部零堆分配**。

### 3.4 模式组合矩阵

| 场景 | 解析 | 打印 | 内存特征 |
|------|:----:|:----:|----------|
| 小消息高频收发 / 转发（推荐） | 8 | `rjson_print_unformat` | 零堆分配，tape 约 213 KB 量级 |
| 小消息高频收发（要改树） | 3 | SAX→字符串 | 零堆分配，常数内存 |
| 小消息高频收发（写文件） | 3 | SAX→文件 | 零堆分配 + 真流式写 |
| 常规业务 JSON | 1 或 2 | DOM→字符串 | 一次性，简单 |
| 大文件格式化（要 DOM） | 5 | DOM→文件 | 流式读 + 流式写 |
| 大文件格式化（不要 DOM） | 7 | SAX→文件 | **常数级内存** |
| 大文件抽取字段 | 7 | 自定义（回调里处理） | **常数级内存** |
| 生成超大 JSON | — | SAX→文件 | 边生成边写 |
| JSON 转 JSON（过滤/改写） | 7 或 8 | SAX→文件 / `rjson_print_*` | 解析与打印在一条流水线上 |

> `json_test.c` 中模式 7 的实现是"SAX 解析回调里直接 SAX 打印"，它能在 1.7 GB 的 `citm_catalog.json` 上用**常数级内存**完成"读 → 解析 → 格式化 → 写"的全过程。

---

## 4. 快速上手

### 4.1 先说接口文档在哪

**完整、权威的接口文档就在两个头文件里 —— [json.h](./json.h) 与 [jnum.h](./jnum.h) ，每一个接口都带有中英文双语注释**（参数含义、返回值、注意事项、使用建议）。可直接阅读，不必另找文档。

再记住这几条命名规律，基本就不用查文档了：

| 前缀 / 后缀 | 含义 | 例子 |
|-------------|------|------|
| `json_` | 经典接口（malloc 分配） | `json_create_int` |
| `pjson_` | 内存池接口（多一个 `json_mem_t *mem` 参数） | `pjson_create_int` |
| `json_create_xxx` | 创建指定类型的对象 | `json_create_double` |
| `json_create_unit(s)` | C11 `_Generic` 泛型版本，不用记类型后缀 | `json_create_unit(3.14)` |
| `json_add_xxx_to_array/object` | 添加指定类型的值 | `json_add_string_to_object` |
| `json_get_xxx_value` | 取指定类型的值 | `json_get_lint_value` |
| `json_sax_print_xxx` | SAX 打印一个值 | `json_sax_print_double` |
| `json_fprint_xxx` | 打印到文件（真流式） | `json_fprint_format` |
| `json_sax_fprint_xxx_start` | SAX 打印到文件（真流式） | `json_sax_fprint_format_start` |

可运行的示例集在 [json_test.c](./json_test.c) ：8 种解析模式的调用方式、SAX 打印的完整流程、复用模式重复解析/打印的写法都在里面。

**几个最容易踩的坑**

| 注意 | 说明 |
|------|------|
| 解析接口的参数是 `char *` 不是 `const char *` | 复用模式会就地修改 buffer （其他模式不会），不能传字符串常量 |
| 内存池模式不能逐个 `json_del_object` | 只能 `pjson_memory_free(&mem)` 整体释放 |
| 复用模式下原始 buffer 使用期间不能释放 | 字符串直接指向原始 buffer |
| `json_string_t` 的 `info` 要填 | 用 `json_string_info_update()` 自动填 `len` / `escaped` |
| 打印缓冲可以复用 | 传入 `json_print_ptr_t *ptr`，最后只释放一次 `ptr->p` |
| `jnum_xxx` 的 buffer 至少 27 字节 | 头文件注释中有明确说明 |
| 每一层嵌套都要独立的 `json_items_t` | 不能共用一个 |

---

RAW 段的接口文档同样在 [json.h](./json.h) 里，以 `rjson_` 为前缀，每个接口都有中英文双语注释。段首统一说明：**除 `rjson_set_tape_string` 的参数是转义前字符串外，所有字符串参数与结果都是转义后的字符序列**；`mems[0]` 中的字符序列可能没有尾 0，`mems[1]` 中每个编辑字符串都以空字符结尾；需要扫描到字符串末尾的接口要求参数带尾 0，其余按 `info.len` 明确长度。

可运行的示例集在 [json_test.c](./json_test.c)；对比测试程序在 [benchmark](./benchmark) 文件夹，包含 `json_test.sh`、`yyjson_test.c`、`rapidjson_test.c`、`cjson_test.c`、`strdup_test.c` 与 `benchmark.sh`。

---

### 4.2 首选方案：零堆内存分配模式

**如果不需要增删节点、改结构，使用 RAW 的零堆内存分配模式（首选）；否则使用 reuse 的零堆内存分配模式（次选）。**

它们的共同特点是：只在第一次处理时分配内存，**后续处理中库内部不再进行任何堆内存分配** —— 循环期间没有内存碎片、没有分配抖动、延迟可预测。

**首选：RAW 的零堆内存分配模式**

RAW 模式不修改原始字符序列，只建立 8 字节一项的 tape 坐标系；重新解析时保留 `dom->size` / `dom->ptr`，只把 `dom->offset` 清零。打印侧用 `json_print_ptr_t` 复用缓冲。下面这段写法已按最新接口验证：

```c
#include <string.h>
#include "json.h"

/* 不需要增删节点、改结构时的首选：RAW 零堆模式 */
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
        /* ptr.p 即本轮输出，下一轮继续复用 */
    }

    json_memory_free(ptr.p);
    rjson_dom_free(&dom);
    return 0;
}
```

三个关键点：

1. `rjson_parse_common` 里 `if (!dom->size)` 与 `if (!dom->ptr)` 只在首轮为真；之后保留 `size`/`ptr`，只清 `dom->offset`、`orig->offset`、`extra->offset`。
2. tape 容量不够时 `_rjson_object_block_realloc` 按 1.5 倍增长，达到稳态后再不扩容；`mems[1]` 同样按块增长并复用。
3. `json_print_ptr_t ptr` 整轮复用，`rjson_print_format` / `rjson_print_unformat` 把结果写回 `ptr.p`，最后释放一次。

实测在这套口径下，twitter 的 1000 次重复解析跑到 **3.717 GB/s**、格式化打印 **5.075 GB/s**、压缩打印 **7.962 GB/s**（见 [6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)），且循环期间库内零堆分配。

**次选：reuse 的零堆内存分配模式**


**如果你的场景是"小 JSON 循环解析打印"（高频消息收发、RPC、网关转发），请直接用这一节的写法，不要先看别的。**

它的特点是：LJSON 只在第一次处理时分配内存，**后续处理中库内部不再进行任何堆内存分配** —— 循环期间没有内存碎片、没有分配抖动、延迟可预测。

**四条规则**

* 解析存储 json 对象一直复用内存池 `mem`
* 解析存储字符串值复用原始字符串（即原始字符串会被修改，且使用 json 过程中不能释放）
* 获取 `JSON_ARRAY` / `JSON_OBJECT` 下的对象可使用 `json_get_items` 加速，可一直复用此对象内存（每个级别都要有单独的 `json_items_t`）
* 打印一直复用 `json_print_ptr_t` 的成员 `p`

```c
size_t len = 0;

// 初始化只做一次(解析)
json_mem_t mem;
pjson_memory_init(&mem);
/* obj_mgr需要设置合适的值以便一个内存块可以存下所有的object, 如果是不复用原始字符串，其它2个mgr也需要设置 */
mem.valid = true;
mem.obj_mgr.mem_size = max_data_size;

// 解析加速复用items
json_items_t items;
memset(&items, 0, sizeof(items));

// 初始化只做一次(打印)
json_print_ptr_t ptr = {PRINT_BUF_LEN, 0};

// 业务循环
while (1) {
    /* ---- 接收消息JSON解析 ---- */
    json_object *json = json_reuse_parse_str(buf, &len, &mem);
        // 获取某JSON_ARRAY下的所有数据
        if (json_get_items(array, &items) < 0)
            return -1;
        for (size_t i = 0; i < items.count; ++i) {
            ids.push_back(json_get_lint_value(items.items[i].json));
        }

    /* ----- 业务处理逻辑 ---- */

    /* ---- 发送消息JSON打印 ----*/
    json_sax_print_hd hd = json_sax_print_unformat_start(100, &ptr); // 开始打印(复用ptr)
    json_sax_print_object(hd, NULL, JSON_SAX_START); // 顶层左花括号
        // 打印某JSON_OBJECT下的数据
        json_sax_print_string(hd, &key, sval);
        // 打印某JSON_ARRAY下的所有数据
        json_sax_print_array(hd, &key, JSON_SAX_START);
        for (const auto &v : ids) {
            json_sax_print_lint(hd, NULL, v);
        }
        json_sax_print_array(hd, NULL, JSON_SAX_FINISH);
    ret |= json_sax_print_object(hd, NULL, JSON_SAX_FINISH); // 顶层右花括号
    json_sax_print_finish(hd, len, &ptr) // 结束打印，生成的字符串位于ptr.p或返回值

    /* ----- JSON内存池处理 ---- */
    // 不再需要json结构，只保留第一个链表节点
    pjson_memory_refresh(&mem);
}

// 销毁资源只做一次(解析)
json_free_items(&items);
pjson_memory_free(&mem);

// 销毁资源只做一次(打印)
json_memory_free(ptr.p);
```

**这段代码为什么能做到零堆分配？三个关键点**

1. **`mem.valid = true` + `obj_mgr.mem_size`**：告诉 LJSON"内存池已经有可用内存，且一个块就能装下所有 object"。这样解析时走 bump 分配（指针加法），永远不会触发新的 `malloc`。
2. **`pjson_memory_refresh(&mem)`**：每轮循环结束时调用，它**只保留第一个内存块节点**、释放其余块，并把写指针重置回块首 —— 于是下一轮又从同一块内存的开头开始分配。
3. **`json_print_ptr_t ptr`**：打印缓冲整轮复用，`json_sax_print_finish(hd, len, &ptr)` 会把结果字符串写回 `ptr.p`，下次循环继续使用。

实测在这套模式下，twitter 样本的吞吐是 **2.71 GB/s 解析、5.18 GB/s 压缩打印**（[6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)中的历史复用口径），且循环期间库内零堆分配。

> 注：`PRINT_BUF_LEN` 是你自己定义的初始打印缓冲大小（例如 `#define PRINT_BUF_LEN 4096`）。缓冲不够时 LJSON 会自动扩容并更新 `ptr.p`，不必担心溢出。
>
> 这套写法背后的三个机制分别在 [7.12 内存复用：bump 池、打印缓冲与零堆分配循环](#712-内存复用bump-池打印缓冲与零堆分配循环)、[7.13 零拷贝与坐标不修改原串](#713-零拷贝与坐标不修改原串) 中有源码级解析。


> 注：`PRINT_BUF_LEN` 是你自己定义的初始打印缓冲大小（例如 `#define PRINT_BUF_LEN 4096`）。缓冲不够时 LJSON 会自动扩容并更新 `ptr.p`，不必担心溢出。

---

### 4.3 最小示例：解析 → 取值 → 打印


```c
#include <stdio.h>
#include "json.h"

int main(void)
{
    /* 注意：解析接口会就地使用这段 buffer，所以必须是可写的 char[]，不能是字符串常量 */
    char text[] = "{\"Name\":\"LJSON\",\"Year\":2019,\"Score\":9.9,"
                  "\"Tags\":[\"fast\",\"stream\",\"json5\"]}";
    size_t len = 0;
    char *out = NULL;

    /* 1. 解析：模式1 经典 DOM */
    json_object *root = json_parse_str(text, sizeof(text) - 1);
    if (!root) {
        printf("parse failed!\n");
        return -1;
    }

    /* 2. 取值：按 key 取对象成员 */
    json_object *name = json_get_object_item(root, "Name", NULL);
    json_object *year = json_get_object_item(root, "Year", NULL);
    json_object *score = json_get_object_item(root, "Score", NULL);

    printf("Name  = %s\n", name->value.vstr);
    printf("Year  = %d\n", json_get_int_value(year));
    printf("Score = %g\n", json_get_double_value(score));

    /* 3. 取数组：按下标取元素 */
    json_object *tags = json_get_object_item(root, "Tags", NULL);
    int i, n = json_get_array_size(tags);
    printf("Tags  = [");
    for (i = 0; i < n; ++i) {
        json_object *item = json_get_array_item(tags, i, NULL);
        printf("%s\"%s\"", i ? ", " : "", item->value.vstr);
    }
    printf("]\n");

    /* 4. 打印：DOM -> 格式化字符串 */
    out = json_print_format(root, json_item_total_get(root), &len, NULL);
    printf("format   (%zu bytes):\n%s\n", len, out);
    json_memory_free(out);

    /* 5. 打印：DOM -> 压缩字符串 */
    out = json_print_unformat(root, json_item_total_get(root), &len, NULL);
    printf("unformat (%zu bytes):\n%s\n", len, out);
    json_memory_free(out);

    /* 6. 释放整棵树 */
    json_del_object(root);
    return 0;
}
```


### 4.4 RAW 最小示例：解析 → 取值 → 打印

RAW 的原始字符串是**只读**的，不需要可写 `char[]`，也不要求尾 0（由 `size` 明确长度）：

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

    /* 传参和结果都是值的那个 item */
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

`rjson_dom_free` 只释放 `rjson_parse_common` 分配的 tape 与 `mems[1]`，原始字符串缓冲由调用方管理。

### 4.5 内存池模式与复用模式


把 `json_parse_str` 换成 `json_fast_parse_str`（模式2）或 `json_reuse_parse_str`（模式3）即可，差别只在多传一个 `json_mem_t`：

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

    /* 假设 data/size 已经装好了一份 JSON 文本（需可写） */

    pjson_memory_init(&mem);          /* 初始化只做一次 */

    /* 模式2：内存池模式 —— 字符串会被复制一份，原始 buffer 不被修改 */
    json = json_fast_parse_str(data, size, &mem);

    /* 模式3：复用模式 —— 字符串原地复用原始 buffer（会被修改！），且可编辑 */
    /* mem.valid = true;                 标记已有可用内存 */
    /* mem.obj_mgr.mem_size = size;      让一个内存块能装下所有 object */
    /* json = json_reuse_parse_str(data, size, &mem); */

    if (!json) {
        printf("parse failed!\n");
        pjson_memory_free(&mem);
        return -1;
    }

    /* 用内存池统计已分配的对象数，可以作为打印时的 item_total，省一次递归统计 */
    int item_total = pjson_memory_statistics(&mem.obj_mgr) / (int)sizeof(json_object);
    size_t len = 0;
    char *out = json_print_format(json, item_total, &len, NULL);
    printf("%s\n", out);
    json_memory_free(out);

    /* 内存池模式不能逐个 json_del_object，只能整体释放 */
    pjson_memory_free(&mem);
    return 0;
}
```

> ⚠️ 内存池 / 复用模式下**不要**对单个节点调用 `json_del_object`，只能 `pjson_memory_free(&mem)` 整体释放。
> 复用模式下原始 buffer 会被就地修改，且在 json 使用期间**不能释放**。


### 4.6 RAW 模式的复用与访问加速

RAW 也有自己的一套复用结构 `rjson_dom_t` 与访问加速结构 `rjson_items_t`（`hash` + `rjson_object *json`）。下面这段写法按最新接口验证过：连续三轮解析同一份文本，tape 与 items 都只分配一次并反复复用：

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
        /* RAW 字符串是按 info.len 定长的字符序列，不一定有尾 0 */
        printf("round %d: size=%d, item0=%.*s\n", i,
               rjson_get_array_size(tags), (int)jstr.info.len, jstr.str);
    }

    rjson_free_items(&items);
    rjson_dom_free(&dom);
    return 0;
}
```

要点：

* `rjson_parse_str` 内部会设置 `mems[0].str` / `mems[0].size` 并清零 `mems[0].offset`；重新解析时 `dom->size` / `dom->ptr` 保留复用。
* `rjson_get_items` 对数组抽成连续数组，下标 O(1)；对对象按哈希 `qsort` 一次，之后 `rjson_search_object_item` 二分 O(logN)，配合 `rjson_string_hash_code` 计算哈希。
* 用之前清零 `rjson_items_t`，用完后 `rjson_free_items`；**每一层嵌套需要独立的 items**。


### 4.7 消息解析的两种加速模式

处理"请求/响应消息"这类**结构固定、字段固定顺序**的 JSON 时，LJSON 提供两种加速手段。它们来自实际生产项目，可以直接照搬。

#### 4.7.1 基础：把键字符串常量化

先做一个小优化：**把所有的键定义成静态 `json_string_t`，长度在编译期写死**，避免每次查找都算一次 `strlen`。

```cpp
/* 用宏把 key 的名字和长度一次性写死 */
#define DEF_LJSON_STR(name, size)  json_string_t JmixerMsgStr::name = \
        {.str = const_cast<char *>(#name), .info = { .escaped = 0, .len = size }}

DEF_LJSON_STR(id, 2);
DEF_LJSON_STR(cid, 3);
DEF_LJSON_STR(pack_ms, 7);
DEF_LJSON_STR(samp_rate, 9);
/* 值与名字不一致时用带值的版本 */
#define DEF_LJSON_STR_VAL(name, val, size)  json_string_t JmixerMsgStr::name = \
        {.str = const_cast<char *>(val), .info = { .escaped = 0, .len = size }}
DEF_LJSON_STR_VAL(g711a, "G.711A", 6);
```

之后所有查找都用 `JmixerMsgStr::pack_ms.str`，既不用字符串字面量、也不用 `strlen`。

#### 4.7.2 加速模式一：先获取 items，再批量访问

**适用**：数据体里含 `JSON_ARRAY`（数组）或成员较多的 `JSON_OBJECT`，且要**遍历**或**按 key 反复查找**。

`json_get_items` 把某个 `JSON_ARRAY` / `JSON_OBJECT` 下的所有子对象一次性抽成**连续数组** `items`：

* 数组（`JSON_ARRAY`）：按下标 **O(1)** 访问，比 `json_get_array_item` 的 O(N) 快
* 对象（`JSON_OBJECT`）：按 key 哈希**二分查找 O(logN)**（内部会 `qsort` 并标记 hash 冲突）

真实案例 —— 解析"混音列表"（含数组 + 数组里套对象）：

```cpp
int JmixerMsgMixer::parse(json_object *json, json_items_t *items)
{
    json_object *item = NULL, *sub = NULL;

    /* ① 普通字段照常用 json_get_object_item */
    item = json_get_object_item(json, JmixerMsgStr::cid.str, NULL);
    if (!item)
        return -1;
    cid = static_cast<uint32_t>(json_get_lint_value(item));
    if (cid == 0)
        return -1;

    /* ② 遇到数组：先 get_items，再按下标 O(1) 遍历 */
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

    /* ③ 数组里套对象：对 items->items[i].json 再按 key 取 */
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

**三个要点**

1. `items` 由**调用方提供并复用**（通常定义在循环外，或作为 `json_items_t items[2]` 数组按层传递），容量够就不再分配 —— 这是它能在零堆分配模式里使用的原因。
2. **每一层嵌套需要独立的 `json_items_t`**。上面的例子因为同一时刻只用一层，所以复用同一个 `items`；若两层要同时持有（如 `JVmixerMsgLinkParam` 里 `idxs` 和 `crops` 两个数组），就要传 `items[2]`。
3. 用之前先 `memset(&items, 0, sizeof(items))`，用完全部之后 `json_free_items(&items)` （如果items是json_items_t数组，每个数组元素都要单独调用）。

**对象场景按 key 二分查找**：

```c
json_string_t jkey = {0};
jkey.str = (char *)"Name";
json_string_info_update(&jkey);                     /* 自动填 info.len / info.escaped */
uint32_t hash = json_string_hash_code(&jkey);
json_object *found = json_search_object_item(&items, &jkey, hash);
```

#### 4.7.3 加速模式二：预填 prev，接续查找

**适用**：字段**按固定顺序出现**、只需**顺序取一遍**的对象。`json_get_object_item` 的第三个参数 `prev` 是"上一次找到的节点"，传入后查找**从 prev 之后开始**，而不是每次从头扫。

真实案例 —— 解析"区域参数"（`x` → `y` → `w` → `h` 顺序固定）：

```cpp
int JVmixerMsgArea::parse(json_object *json)
{
    json_object *item = NULL, *prev = NULL;

    item = json_get_object_item(json, JVmixerMsgStr::x.str, &prev);
    if (!item)
        return -1;
    x = static_cast<uint16_t>(json_get_int_value(item));

    prev = item; /* ★ 把这次的结果作为下次的起点 */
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

**为什么这样更快？**

```
不传 prev：每次都从链表头开始  →  O(N) + O(N) + O(N) + O(N) = O(4N)
传   prev：从上次位置接着找    →  平均只需走 1~2 步       ≈ O(N)
```

对有几十个字段的对象，这是**数倍**的差距，而且字段越多收益越大。

> ⚠️ **前提**：字段必须按代码里的顺序出现在 JSON 中。
> 如果某个 key 出现在 `prev` **之前**，`json_get_object_item` 会绕回链表头继续找一圈（不会漏，但也不会快）。
> 所以**字段顺序不确定时，改用 4.7.2 加速模式一的 `json_get_items` + 二分查找**。

#### 4.7.4 两种模式怎么选

| 场景 | 推荐 | 理由 |
|------|------|------|
| 要遍历数组全部元素 | **模式一（items）** | 下标 O(1)，且连续数组 cache 友好 |
| 字段多、顺序固定、只取一遍 | **模式二（prev）** | 接续查找，几乎不走链表 |
| 字段多、顺序不固定、按 key 反复查 | **模式一（items + 二分）** | O(logN)，与顺序无关 |
| 数组里套对象，逐个按 key 取 | **两者结合** | items 拿到元素，再按 key 取 |
| 只在循环外解析一次、字段很少 | 直接 `json_get_object_item(json, key, NULL)` | 不必优化 |

**两者可以叠加**：先看数组用 items，再在元素内按固定顺序用 prev。


> RAW 侧对应的加速接口是 `rjson_get_items` / `rjson_free_items` / `rjson_search_object_item` / `rjson_string_hash_code`，用法与上面两种模式完全一致，只是类型换成 `rjson_items_t` 与 `rjson_object *`。

### 4.8 增删改：编辑接口


```c
#include <stdio.h>
#include <string.h>
#include "json.h"

/* 建议参考 `4.7.1 基础：把键字符串常量化` 将 key 常量化而不是每次 `set_str` 计算 */
static void set_str(json_string_t *js, char *s)
{
    js->info.len = 0; /* 必须先清零len，否则update不会计算 */
    js->str = s;
    json_string_info_update(js); /* 填 len 和 escaped 标记 */
}

int main(void)
{
    json_object *root = json_create_object();

    /* 添加各种类型的值 */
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

    /* 添加一个数组 */
    set_str(&jkey, (char *)"Hobby");
    json_object *hobby = json_add_array_to_object(root, &jkey);
    json_string_t h1, h2;
    set_str(&h1, (char *)"Reading");
    set_str(&h2, (char *)"Walking");
    json_add_string_to_array(hobby, &h1);
    json_add_string_to_array(hobby, &h2);

    /* 修改 */
    json_object *age = json_get_object_item(root, "Age", NULL);
    json_set_int_value(age, 31);

    /* 删除（按 key / 按序号） */
    json_del_item_from_object(root, "Score");
    json_del_item_from_array(hobby, 0);

    /* 替换 */
    json_object *newage = json_create_int(32);
    set_str(&jkey, (char *)"NewAge");  /* 默认没有开启空键支持，所以替换前要先设置 */
    json_set_key(newage, &jkey);
    json_replace_item_in_object(root, newage);

    /* 深拷贝 */
    json_object *copy = json_deepcopy(root);

    /* C11 泛型写法（或 C++ 重载写法），一行搞定，不用记类型后缀 */
    set_str(&jkey, (char *)"Generic");
    json_object_append(root, &jkey, 3.14159); /* 自动识别为 double */

    size_t len = 0;
    char *out = json_print_format(root, json_item_total_get(root), &len, NULL);
    printf("%s\n", out);

    json_memory_free(out);
    json_del_object(copy);
    json_del_object(root);
    return 0;
}
```


### 4.9 RAW 半可编辑接口

RAW 可以**改值**，**不可以改容器的值（会改变层级），不可以增删节点**。所有编辑接口的传参与结果都是**值的那个 item**，唯一例外是 `rjson_set_key`（传参是值 item，改的是它前面的 KEY 项）。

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

    jstr.str = (char *)"Yuanbao";   /* 转义后的字符串 */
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

主要接口一览：

| 类别 | 接口 |
|------|------|
| 字符串 | `rjson_get_string_value`、`rjson_set_string_value`、`rjson_set_key`、`rjson_set_tape_string`（唯一接收转义前字符串） |
| 二进制 | `rjson_get_binary_value`、`rjson_set_binary_value` |
| 数字 | `rjson_get_number_value` / `rjson_set_number_value` 及 `rjson_get_xxx_value` / `rjson_set_xxx_value` / `rjson_set_number` 派生 inline |
| 容器 | `rjson_get_array_size` / `rjson_get_object_size`、`rjson_get_array_item` / `rjson_get_object_item` |
| 访问加速 | `rjson_get_items` / `rjson_free_items` / `rjson_search_object_item` |
| 转换 | `rjson_to_mutdom(dom, mem, reuse)`：把坐标 DOM 转成可编辑 DOM，可选经典分配、内存池分配或复用模式 |

编辑值一律以**转义后字符串**追加到 `mems[1]` 并补 `'\0'`，置 `provided=1`；`mems[0]` 中的原始字符序列从不被修改。布尔值留在 item 的 `value` 中，`nan`/`inf`/`-inf` 用 `jnum_flag` 表示，普通数字则生成原文切片字符串，取值时由 `rjson_get_number_value` 再解析成数字。


### 4.10 SAX 解析：回调驱动

SAX 解析不构建 DOM 树，每解析出一个值就回调你一次。适合"从超大文件里抽取字段"或"JSON 转 JSON"。

回调函数参考 [json_test.c](./json_test.c) 的 `_sax_parser_cb` 函数

### 4.11 SAX 打印：不建 DOM 直接输出

这是**推荐的默认打印方式**。数据本来就在你的结构里时，不要先建 DOM。

也可参考 [json_test.c](./json_test.c) 的 `test_json_sax_print` 函数

```c
#include <stdio.h>
#include "json.h"

/* 建议参考 `4.7.1 基础：把键字符串常量化` 将 key 常量化而不是每次 `set_str` 计算 */
static void set_str(json_string_t *js, char *s)
{
    js->info.len = 0; /* 必须先清零len，否则update不会计算 */
    js->str = s;
    json_string_info_update(js); /* 填 len 和 escaped 标记 */
}

int main(void)
{
    json_sax_print_hd hd = NULL;
    json_string_t jkey, jstr;
    size_t len = 0;
    char *out = NULL;

    /* 开始：格式化输出到字符串（第二个参数是预估的对象总数，用于一次性分配够缓冲） */
    hd = json_sax_print_format_start(100, NULL);

    /* 顶层左花括号 */
    json_sax_print_object_start(hd, NULL);

    set_str(&jkey, (char *)"Name");
    set_str(&jstr, (char *)"LengJing");
    json_sax_print_object_item(hd, &jkey, &jstr);

    set_str(&jkey, (char *)"Age");
    json_sax_print_object_item(hd, &jkey, 30);              /* C11 泛型：自动识别 int32 */

    set_str(&jkey, (char *)"Phone");
    set_str(&jstr, (char *)"18368887550");
    json_sax_print_object_item(hd, &jkey, &jstr);

    /* 嵌套数组 */
    set_str(&jkey, (char *)"Hobby");
    json_sax_print_array_start(hd, &jkey);
    set_str(&jstr, (char *)"Reading");
    json_sax_print_array_item(hd, &jstr);
    set_str(&jstr, (char *)"Walking");
    json_sax_print_array_item(hd, &jstr);
    set_str(&jstr, (char *)"Thinking");
    json_sax_print_array_item(hd, &jstr);
    json_sax_print_array_finish(hd);

    /* 顶层右花括号 */
    json_sax_print_object_finish(hd);

    /* 结束：拿到结果字符串 */
    out = json_sax_print_finish(hd, &len, NULL);
    printf("%s\n", out);
    json_memory_free(out);

    return 0;
}
```

**打印到文件（真流式）**只需把 start 换成 `json_sax_fprint_format_start`：

```c
/* 边生成边写文件，不需要先把整个字符串攒在内存里 */
hd = json_sax_fprint_format_start(100, "out.json", NULL);
/* ... 同样的一系列 json_sax_print_xxx ... */
json_sax_print_finish(hd, NULL, NULL);
```

### 4.12 文件流式解析与打印

```c
#include "json.h"

int main(void)
{
    json_object *json = NULL;
    json_mem_t mem;

    /* 模式5：DOM 文件流 + 内存池，边读边解析 + 池分配 */
    pjson_memory_init(&mem);
    json = json_fast_parse_file("big.json", &mem);

    /* 模式2 之外的文件流打印：边打印边写文件 */
    int item_total = pjson_memory_statistics(&mem.obj_mgr) / (int)sizeof(json_object);
    json_fprint_format(json, item_total, "out.format.json", NULL);

    pjson_memory_free(&mem);
    return 0;
}
```

> 真流式的价值：1.7 GB 的 `citm_catalog.json` 用模式 7 完成"读+解析+格式化+写"只需 **2946 ms**，且**峰值内存是常数级**。

### 4.13 数值引擎单独使用

`jnum.h` 可以不依赖 `json.h` 单独使用，是一个独立的数值转换库：

```c
#include <stdio.h>
#include "jnum.h"

int main(void)
{
    char buf[32];        /* 文档建议至少 27 字节 */
    int len;

    /* 数值 -> 字符串 */
    len = jnum_dtoa(3.14159265358979, buf);   printf("dtoa : %s (%d)\n", buf, len);
    len = jnum_itoa(-123456, buf);            printf("itoa : %s (%d)\n", buf, len);
    len = jnum_ltoa(1234567890123LL, buf);    printf("ltoa : %s (%d)\n", buf, len);
    len = jnum_htoa(0xDEADBEEF, buf);         printf("htoa : %s (%d)\n", buf, len);
    len = jnum_lhtoa(0x123456789ABCDEFULL, buf); printf("lhtoa: %s (%d)\n", buf, len);

    /* 字符串 -> 数值（v5.0.6 基准中 jnum_atod 比 strtod 快 2~19 倍） */
    printf("atod : %g\n", jnum_atod("3.14159265358979"));
    printf("atoi : %d\n", jnum_atoi("-123456"));
    printf("atol : %lld\n", (long long)jnum_atol("1234567890123"));
    printf("atoh : %u\n", jnum_atoh("0xDEADBEEF"));

    /* 需要知道解析出的类型时用 jnum_parse */
    jnum_type_t type;
    jnum_value_t value;
    int used = jnum_parse("  0x1F", &type, &value);   /* 自动跳过前导空白 */
    printf("type=%d, hex=0x%X, used=%d\n", type, value.vhex, used);

    return 0;
}
```

### 4.14 二进制扩展类型

LJSON 支持二进制数据扩展，文本格式为 `<len:data>`（例如 `<8:\x01\x02...>`）：

```c
#include <string.h>
#include "json.h"
#include <stdio.h>
#include "json.h"

int main(void)
{
    unsigned int raw[8] = {1, 2, 3, 4, 5, 6, 7, 8};

    /* 构造 */
    json_binary_t jbin;
    jbin.bin = raw;
    jbin.info.len = sizeof(raw);
    json_object *bin = json_create_binary(&jbin);

    /* 读取 */
    json_binary_t out;
    json_get_binary_value(bin, &out);
    printf("len = %u\n", out.info.len);

    /* 作为对象成员打印出来会是 <8:...> 的形式 */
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

RAW 打印二进制扩展头时由 `jnum_itoa(val_value, cur)` 现场生成 `<len:` 部分，数据部分直接 `memcpy` 切片，不需要先格式化整段字符串。

---

## 5. 编译与运行

### 5.1 编译与安装方法

**① 直接编译（最省事，两个 .c 文件即可）**

```sh
gcc -o ljson json.c jnum.c json_test.c -O2 -ffunction-sections -fdata-sections -W -Wall
```

如果只要数值引擎：

```sh
gcc -o jnum_test jnum.c jnum_test.c -O2 -W -Wall
```

**② [IMAKE](https://github.com/lengjingzju/cbuild-ng) 编译 + 安装**

```sh
make O=<编译输出目录> && make O=<编译输出目录> DESTDIR=<安装目录> install
```

> `install` 目标会把编译产物（库文件与 `json.h` / `jnum.h` 头文件）安装到 `DESTDIR` 指定的目录，
> 方便其它工程直接 `#include <json.h>` 并链接。

**③ 交叉编译 + 安装**

```sh
make O=<编译输出目录> CROSS_COMPILE=<交叉编译器前缀> && make O=<编译输出目录> DESTDIR=<安装目录> install
```

例如 ARM 交叉编译：

```sh
make O=obj-arm CROSS_COMPILE=arm-linux-gnueabihf- && make O=obj-arm DESTDIR=./install-arm install
```

**④ Windows（MSVC）**

使用 `Visual Studio 2022` 打开 `MSC\ljson\ljson.sln` 直接构建。

> 注：`jnum.c` 中的 `JNUM_MANUAL_LOOP_UNFOLD` 在 MSVC 下默认置 **0**（数值引擎的手工展开在 MSVC 上反而变慢），
> `jnum.h` 中的 `jnum_atoi` 等函数在 MSVC 下也不使用 `inline`（MSVC 使用 inline 后性能下降）。这些都是库内部自动处理的。
> 与之不同，`json.c` 的 `JSON_MANUAL_LOOP_UNFOLD` 现在在 **gcc 与 MSVC 下都默认为 1**（最新实测在两个编译器上展开均有提升），详见 [7.17 分支预测、编译期配置与循环展开](#717-分支预测-编译期配置与循环展开)。

对比测试程序位于 `benchmark`：

```sh
gcc -O2 -std=gnu99 -Isrc -o yyjson benchmark/yyjson_test.c src/yyjson.c  # yyjson
g++ -o rapidjson benchmark/rapidjson_test.c -Iinclude -O2
gcc -o cjson benchmark/cjson_test.c cJSON.c -O2
gcc -o strdup benchmark/strdup_test.c -O2
./benchmark/json_test.sh <json文件>
```

### 5.2 编译开关

**① 选择浮点数转字符串算法**

```sh
gcc -DJSON_DTOA_ALGORITHM=n ...      # 或 make DTOA=n
```

| n | 算法 | 说明 |
|:-:|------|------|
| **0** | **ldouble（自研，默认）** | 最快，17 位精度，始终最短精确表示 |
| 1 | C 标准库 `sprintf`（`%1.16g`） | 最慢，但行为完全标准 |
| 2 | 个人优化的 grisu2 | Google 的经典算法 |
| 3 | 个人优化的 dragonbox | 比 grisu2 更快的新算法 |

**② 选择大查找表或小查找表**

```sh
gcc -DUSING_SMALL_LUT=n ...          # 或 make SMALL=n
```

| n | 说明 |
|:-:|------|
| **0** | 大查找表（默认），速度可能更快一些 |
| 1 | 小查找表，代码段小约 **5 KB** |

> 小查找表适合指令缓存紧张或固件体积敏感的嵌入式场景。

**③ 头文件里的功能开关（默认均为 1）**

| 宏 | 默认值 | 说明 |
|----|:------:|------|
| `JSON_SAX_APIS_SUPPORT` | 1 | SAX 解析/打印接口整体编译 |
| `JSON_RAW_APIS_SUPPORT` | 1 | RAW 坐标索引 DOM 接口整体编译（含 `JSON_RNUM` / `JSON_KEY` 类型） |

### 5.3 运行方法

```sh
./ljson <json文件名> <测试序号1-8>          # 测试各种解析模式和打印模式
./ljson <json文件名> <测试序号1-3> diswr    # 不生成输出文件
./ljson <json文件名> <测试次数大于8>        # 模式3（复用模式）重复解析指定次
./ljson <json文件名> <测试次数大于8> print  # 复用打印模式，重复从 DOM 打印成字符串
./ljson <json文件名> <测试次数大于8>:raw        # RAW 模式重复解析指定次
./ljson <json文件名> <测试次数大于8>:raw print # RAW 模式重复 format/unformat
./yyjson <json文件名> <1-4>[:mut]          # yyjson 四种读配置，可选转可编辑 DOM
./yyjson <json文件名> <次数>:mut:insitu_pool [print]
```

对应关系：

| 参数 | 调用的 API | 模式 |
|------|-----------|:----:|
| `1` | `json_parse_str()` | DOM 经典模式 |
| `2` | `json_fast_parse_str()` | DOM 内存池模式 |
| `3` | `json_reuse_parse_str()` | DOM 复用模式 |
| `4` | `json_parse_file()` | DOM 文件流模式 |
| `5` | `json_fast_parse_file()` | DOM 文件流 + 内存池 |
| `6` | `json_sax_parse_str()` | SAX 模式 |
| `7` | `json_sax_parse_file()` | SAX 文件流模式 |
| `8` | `rjson_parse_str()` | **RAW 坐标索引 DOM** |
| `>8` | 模式3 + `pjson_memory_refresh()` 循环 | 复用模式重复解析 |
| `>8 print` | `json_print_format/unformat()` 循环 | 复用模式重复打印 |
| `>8:raw` / `>8:raw print` | `rjson_parse_str()` / `rjson_print_format/unformat()` 循环 | RAW 零堆循环 |

`yyjson` 侧四个模式：`1` default（复制输入 + 动态 allocator）、`2` insitu（`YYJSON_READ_INSITU` + 动态 allocator）、`3` pool（固定池 + 复制输入）、`4` insitu_pool（固定池 + INSITU，0 分配/轮）；`:mut` 后缀表示再用 `yyjson_doc_mut_copy` 转成可编辑 DOM。`benchmark/json_test.sh` 就是按这些模式跑完整对照。

### 5.4 调试方法

设置 `json.c` 中的 `JSON_ERROR_PRINT_ENABLE` 为 `1` 后重新编译，解析/打印出错时会打印出错的函数名、行号以及出错位置附近的文本，便于定位非法 JSON。

也可在编译时直接指定：

```sh
gcc -DJSON_ERROR_PRINT_ENABLE=1 -o ljson json.c jnum.c json_test.c -O2 -W -Wall
```

### 5.5 解析配置

以下宏位于 **`json.c`** 中，下表列出的是**源码中的默认值**：

| 宏 | 默认值 | 说明 | JSON5 |
|----|:------:|------|:------:|
| `JSON_PARSE_SKIP_COMMENT` | **0** | 是否允许 C 风格单行/多行注释 | ✅ |
| `JSON_PARSE_LAST_COMMA` | 1 | 是否允许数组/对象最后一个元素带尾逗号 | ✅ |
| `JSON_PARSE_EMPTY_KEY` | 0 | 是否允许键为空字符串 | ❌ |
| `JSON_PARSE_SPECIAL_CHAR` | 1 | 是否允许字符串中有特殊字符（如换行符） | ✅ |
| `JSON_PARSE_NUL_ESCAPE` | 1 | 是否接受 `\0` 转义（打印侧为内嵌 0 字符生成的转义），置 0 恢复拒绝该转义的旧行为 | ❌ |
| `JSON_PARSE_SPECIAL_QUOTES` | **0** | 是否允许单引号字符串/键、无引号键 | ✅ |
| `JSON_PARSE_HEX_NUM` | 1 | 是否允许十六进制数（如 `0xFF`） | ✅ |
| `JSON_PARSE_SPECIAL_NUM` | 1 | 是否允许特殊数字：`+99` `.1234` `10.` `001` 等 | ✅ |
| `JSON_PARSE_SPECIAL_DOUBLE` | 1 | 是否允许 `NaN` `Infinity` `-Infinity` | ✅ |
| `JSON_PARSE_SINGLE_VALUE` | 1 | 是否允许不以数组/对象开头的 JSON 值 | ❌ |
| `JSON_PARSE_FINISHED_CHAR` | 0 | 解析完成后是否忽略尾部字符检查 | ❌ |
| `JSON_ERROR_PRINT_ENABLE` | 0 | 是否打印错误信息 | — |

配套的行为开关（同样在 `json.c`）：

| 宏 | 默认值 | 说明 |
|----|:------:|------|
| `JSON_DTOA_ALGORITHM` | 0 | 浮点转字符串算法（见 5.2） |
| `JSON_MANUAL_LOOP_UNFOLD` | 1 | 是否手工展开解析/打印循环（gcc 与 MSVC 实测均有提升） |
| `JSON_PRINT_UTF16_SUPPORT` | 0 | 打印时是否把控制字符转成 `\u00XX`；关闭时 0 字符写成 `\0` 转义 |
| `JSON_PARSE_NUL_ESCAPE` | 1 | 解析侧是否接受 `\0` 转义并还原成真正的 0 字符（见下文） |
| `USING_SMALL_LUT` | 0 | 数值引擎是否用小查找表 |

> **关于 0 字符与 `\0` 转义（语法/字面量边界）**
>
> `\u0000` 解析进 DOM 后是真正的 0 字节。默认 `JSON_PRINT_UTF16_SUPPORT=0` 时，`char_escape_lut` 对 0 字节返回 `48`（`'0'`），打印侧把它写成两字符的 `\0` 转义，输出不再含内嵌 NUL（`strlen(out)` 与返回的 `len` 一致）；解析侧由 `JSON_PARSE_NUL_ESCAPE=1` 接受 `\0` 并还原成 0 字节，**parse → print → parse 在库内完整往返、内容不丢**。
> 把 `JSON_PARSE_NUL_ESCAPE` 置 **0** 即回到旧的严格行为：解析侧按非法转义拒绝 `\0`，此时与默认打印侧不再配套。`JSON_PRINT_UTF16_SUPPORT=1` 时 0~0x1f 统一输出标准 `\u0000` 形式的 `\u00XX`，不受该开关影响。
> 注意 `\0` 不是标准 JSON 转义，且关闭 UTF16 时其余 C0 控制字符仍原样输出，所以**默认输出不保证是严格 RFC 8259 文本**；需要严格文本请开启 `JSON_PRINT_UTF16_SUPPORT`。另外 `json_string_info_get` 遵守 C 字符串契约（扫描在第一个 0 字符处停止），长度感知的内容由调用方显式填写 `info.len`，打印侧按 `len` 使用而非 `strlen`。

> **关于 JSON5 的默认策略（重要）**
>
> LJSON **完整支持 JSON5**，但默认配置是**速度优先**：
>
> * 位于解析热路径、代价较高的两条 JSON5 特性 —— **注释**（`JSON_PARSE_SKIP_COMMENT`）与**单引号/无引号键**（`JSON_PARSE_SPECIAL_QUOTES`）—— **默认为 0（关闭）**，因为它们会让每次取字符都多一次判断。
> * 其余对热路径影响很小的 JSON5 特性（尾逗号、特殊字符、十六进制、特殊数字、`NaN`/`Infinity`）**默认为 1（开启）**。
>
> 需要完整的 JSON5 / 宽松解析时，把对应宏置 `1` 重新编译即可。**开启注释与特殊引号会显著影响解析速度**，这是有意的设计取舍。

> **关于合规性**
>
> 如果需要 100% 符合 [nativejson-benchmark](https://github.com/miloyip/nativejson-benchmark) 的严格校验，请把 `JSON_PARSE_EMPTY_KEY` 置 **1**，其它值全部置 **0**；其中 `JSON_PARSE_NUL_ESCAPE=0` 负责拒绝非标准的 `\0` 转义。

> 所有解析配置对**可编辑 DOM、SAX、RAW 三套范式同时生效**。

---

## 6. 性能测试

### 6.1 测试说明与环境

**测试样本**

样本来自 [nativejson-benchmark](https://github.com/miloyip/nativejson-benchmark) 项目。为了压测大文件场景，做了重复拼接放大：

| 样本 | 原始大小 | 放大后 | 数据特征 |
|------|---------:|-------:|----------|
| `twitter.json` | 631,514 B（617 KB） | ×1000 = **602 MB** | 字符串 + 整数密集，中等嵌套 |
| `citm_catalog.json` | 1,727,204 B（1687 KB） | ×1000 = **1647 MB** | 多层嵌套对象、缩进密集 |
| `canada.json` | 2,251,051 B（2198 KB） | ×100 = **215 MB** | **浮点密集**（地理坐标） |

**测试脚本与程序**

[benchmark/json_test.sh](./benchmark/json_test.sh) 依次跑 `./ljson` 的 1~3、8、4~7 模式，`./yyjson` 的 1~4 与 `1:mut`~`4:mut`，再跑 `rapidjson` / `cjson` / `strdup`。[6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测) 与 [6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测) 的表格取多次独立测试中的**每格最优值**（最小耗时 / 对应最大速度）。

对照程序统一 `-O2`、默认选项编译（完整编译与安装方法见 [5.1 编译与安装方法](#51-编译与安装方法)）：

**对比库的编译（`-O2`，默认选项）**

```sh
gcc -o cjson cjson_test.c cJSON.c -O2               # cJSON
g++ -o rapidjson rapidjson_test.c -Iinclude -O2     # RapidJSON
gcc -o yyjson yyjson_test.c src/yyjson.c -Isrc -O2  # yyjson
gcc -o strdup strdup_test.c -O2                     # strdup和strlen
```

**计时口径（读数据前必须看清楚）**

| 模式 | 输出项 | 含义 |
|:----:|--------|------|
| DOM 1 / 2 / 3、RAW 8 | `read` 与 `parse` 分开 | `parse` **不含**文件读取时间 |
| DOM 1 / 2 / 3、RAW 8 | `format` / `unformat` | 打印到字符串的时间，**不含**写文件 |
| DOM 4 / 5 | `read+parse` | 边读边解析，无法拆分，**含**读取 |
| DOM 4 / 5 | `format+write` / `unformat+write` | 边打印边写，**含**写文件 |
| SAX 6 | `parse+format` | 解析与格式化在同一条流水线上 |
| SAX 7 | `read+parse+format+write` | 全流程一条流水线，**含读与写** |
| `strdup` | `strdup` / `strlen` | **内存带宽基线** |

速度口径与 `json_test.c` / `yyjson_test.c` 一致：`speed = 输入字节数 / (1.024^3 × 总耗时)`，单位 GB/s，分子一律用**原始输入文件大小**；耗时表取最小（表3 显示为最优耗时的整数毫秒），表4 速度直接取日志中的最优实测值原样（个别为 4 位小数），表2 速度按最小耗时换算并保留 3 位小数。

**对照组的 yyjson 模式**

* `1` default / `2` insitu / `3` pool / `4` insitu_pool（固定池 + INSITU，0 分配/轮）
* `[unm]`：只读模式；`[mut]`：由 `yyjson_doc_mut_copy` 转成可编辑 DOM
* yyjson 内存池模式中**分配 pool 没有计入解析时间**；而 LJSON reuse 与 raw 是第一次解析分配内存，计入了时间

### 6.2 Intel i7-1260P（v5.1.0）

> 测试平台: PC | CPU: Intel i7-1260P | OS: Debian 13 (VMWare) | LJSON v5.1.0

本节是当前版本的**主基准**，下面两个子节分别回答两个问题：

* [6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测)：把文件放大到 602 MB ~ 1647 MB，看**单次**解析、打印的极限吞吐与内存行为；
* [6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)：同一份小文件重复 1000 次，看**高频循环**下的零堆分配与延迟稳定性。

两张表组都按"三个文件 × parse / format / unformat 三小列"组织，并同时给出耗时与速度，方便直接横向比较 LJSON 各模式与 cJSON / RapidJSON / yyjson。[6.3 ARM Cortex-A53（历史数据，v3 时期）](#63-arm-cortex-a53历史数据v3-时期) 与 [6.4 Intel i7-10700（历史数据，v3 时期）](#64-intel-i7-10700历史数据v3-时期) 两节是 v3 时期在其它平台上的历史数据，仅作长期表现的参考，**不代表当前版本**。

#### 6.2.1 超大文件一次性解析打印实测

表1、表2 按文件分三大列，括号内为总大小。每列下分 parse / format / unformat 三小列；MB 按 1.024 进制换算，与速度公式口径一致。

**表1：耗时（ms，越小越好）**

<table>
  <thead>
    <tr><th rowspan="2">模式</th><th colspan="3">1000xtwitter.json(602MB)</th><th colspan="3">1000xcitm_catalog.json(1647MB)</th><th colspan="3">100xcanada.json(215MB)</th></tr>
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
    <tr><td>`yyjson [unm] 3`</td><td>402</td><td>283</td><td>173</td><td>失败</td><td>失败</td><td>失败</td><td>240</td><td>360</td><td>210</td></tr>
    <tr><td>`yyjson [unm] 4`</td><td>285</td><td>282</td><td>170</td><td>失败</td><td>失败</td><td>失败</td><td>199</td><td>369</td><td>213</td></tr>
    <tr><td>`yyjson [mut] 1`</td><td>752</td><td>307</td><td>202</td><td>1778</td><td>676</td><td>371</td><td>362</td><td>365</td><td>226</td></tr>
    <tr><td>`yyjson [mut] 2`</td><td>764</td><td>301</td><td>206</td><td>1771</td><td>652</td><td>355</td><td>359</td><td>372</td><td>229</td></tr>
    <tr><td>`yyjson [mut] 3`</td><td>761</td><td>306</td><td>213</td><td>失败</td><td>失败</td><td>失败</td><td>367</td><td>369</td><td>228</td></tr>
    <tr><td>`yyjson [mut] 4`</td><td>622</td><td>301</td><td>203</td><td>失败</td><td>失败</td><td>失败</td><td>321</td><td>370</td><td>231</td></tr>
    <tr><td>`rapidjson [dom]`</td><td>834</td><td>707</td><td>612</td><td>1373</td><td>1050</td><td>666</td><td>330</td><td>742</td><td>590</td></tr>
    <tr><td>`cjson [dom]`</td><td>1464</td><td>985</td><td>909</td><td>3324</td><td>1598</td><td>1428</td><td>1851</td><td>5883</td><td>5886</td></tr>
    <tr><td>`strdup [str]`</td><td colspan="2">157</td><td>—</td><td colspan="2">418</td><td>—</td><td colspan="2">53</td><td>—</td></tr>
  </tbody>
</table>


**表2：速度（GB/s，越大越好）**

<table>
  <thead>
    <tr><th rowspan="2">模式</th><th colspan="3">1000xtwitter.json(602MB)</th><th colspan="3">1000xcitm_catalog.json(1647MB)</th><th colspan="3">100xcanada.json(215MB)</th></tr>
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

**特殊模式说明**

* `ljson [dom] 4` / `ljson [dom] 5` 是文件流模式，三列依次为 read+parse、format+write、unformat+write 的组合耗时（含文件 I/O），不是单纯的解析/打印；表2 的速度也按组合耗时计算。
* `ljson [sax] 6` 的解析列和格式化打印列（`colspan="2"`）合并，填 parse+format（解析同时 SAX 格式化），非格式化列为空。
* `ljson [sax] 7` 的解析列和格式化打印列（`colspan="2"`）合并，填 read+parse+format+write 全流程合并值；非格式化列为空。
* `strdup [str]` 行的解析列填的是 strdup 耗时，作为纯内存复制的参考基线，并非解析；无打印数据。`yyjson [unm] 3` / `4` 与 `yyjson [mut] 3` / `4` 在 `1000xcitm_catalog.json` 上 pool 分配失败（`malloc pool (978842826) failed!` / `malloc pool (3546604120) failed!`），表1 记「失败」、表2 记「—」；另两个文件数据正常。「—」表示该模式没有该阶段的独立数据。

**怎么读这两张表**

* **RAW（模式 8）解析全面领先**：`1000xtwitter.json` **3.096**、`1000xcitm_catalog.json` **3.528**、`100xcanada.json` **2.055 GB/s**。对比 yyjson 最强的 `insitu_pool`，twitter 快 **50%**（3.096 vs 2.064）、canada 快 **95%**（2.055 vs 1.053）；`1000xcitm_catalog.json` 上 yyjson 池模式直接分配失败，而 RAW 用 456 ms 完成解析，比 yyjson 可用的最快只读模式（1109 ms）快 **2.4 倍**。
* **RAW 格式化打印全面领先**：`1000xtwitter.json` **2.912**（vs 2.086，+40%）、`1000xcitm_catalog.json` **3.839**（vs 2.599，+48%）、`100xcanada.json` **2.055**（vs 0.586，**3.5 倍**）。压缩打印 `1000xtwitter.json` **3.921**、`1000xcitm_catalog.json` **5.807**、`100xcanada.json` **2.833**，对比 yyjson 最快的只读模式分别 +13%、+4%、**2.8 倍**（`1000xcitm_catalog.json` 列 yyjson 最快的 INSITU 只读模式为 5.566 GB/s，RAW 的 5.807 反超约 **4%**；这一口径原有的小幅落后已消除）。
* **RAW 相对自家可编辑 DOM**：解析比模式 3 快 **1.53~2.48 倍**，打印快 **1.1~3.1 倍**；这正是"坐标 tape + 只读原串 + 顺序打印"换来的收益。
* **流式不是用时间换内存**：模式 7 多做了一步写文件，总耗时却与"读+解析+格式化（不写）"的经典 DOM 方案基本相当，而内存从 GB 级降到 KB 级。
* **内存带宽视角**：`strdup` 把 602 MB 复制一遍要 157 ms（3.746 GB/s），RAW 完整解析只需 190 ms（3.096 GB/s）—— **解析全部 JSON 语义的代价，约为"把数据原样复制一遍"的 1.2 倍**。

#### 6.2.2 文件重复解析打印实测

表3、表4 按文件分三大列，括号内为文件大小；均重复解析/打印 1000 次。

`./ljson xxx.json 1000` 与 `./yyjson xxx.json 1000:mut:insitu_pool` 原理和作用基本一致（可编辑 DOM 口径）；`./ljson xxx.json 1000:raw` 与 `./yyjson xxx.json 1000:insitu_pool` 原理和作用基本一致（坐标 / 不可变 DOM 口径）。

**表3：耗时（ms，越小越好）**

<table>
  <thead>
    <tr><th rowspan="2">模式</th><th colspan="3">twitter.json(617KB)</th><th colspan="3">citm_catalog.json(1687KB)</th><th colspan="3">canada.json(2198KB)</th></tr>
    <tr><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th></tr>
  </thead>
  <tbody>
    <tr><td>`ljson 1000 (reuse)`</td><td>209</td><td>123</td><td>90</td><td>524</td><td>265</td><td>188</td><td>2426</td><td>2145</td><td>2025</td></tr>
    <tr><td>`ljson 1000:raw`</td><td>158</td><td>116</td><td>74</td><td>361</td><td>286</td><td>168</td><td>835</td><td>659</td><td>438</td></tr>
    <tr><td>`yyjson 1000:mut:insitu_pool`</td><td>424</td><td>162</td><td>122</td><td>559</td><td>299</td><td>209</td><td>1924</td><td>2375</td><td>1996</td></tr>
    <tr><td>`yyjson 1000:insitu_pool`</td><td>164</td><td>158</td><td>102</td><td>424</td><td>296</td><td>161</td><td>1600</td><td>2323</td><td>1857</td></tr>
  </tbody>
</table>


**表4：速度（GB/s，越大越好）**

<table>
  <thead>
    <tr><th rowspan="2">模式</th><th colspan="3">twitter.json(617KB)</th><th colspan="3">citm_catalog.json(1687KB)</th><th colspan="3">canada.json(2198KB)</th></tr>
    <tr><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th><th>parse</th><th>format</th><th>unformat</th></tr>
  </thead>
  <tbody>
    <tr><td>`ljson 1000 (reuse)`</td><td>2.81</td><td>4.786</td><td>6.504</td><td>3.07</td><td>6.075</td><td>8.559</td><td>0.8642</td><td>0.9771</td><td>1.035</td></tr>
    <tr><td>`ljson 1000:raw`</td><td>3.717</td><td>5.075</td><td>7.962</td><td>4.458</td><td>5.633</td><td>9.565</td><td>2.511</td><td>3.182</td><td>4.784</td></tr>
    <tr><td>`yyjson 1000:mut:insitu_pool`</td><td>1.387</td><td>3.622</td><td>4.835</td><td>2.877</td><td>5.384</td><td>7.707</td><td>1.09</td><td>0.8828</td><td>1.05</td></tr>
    <tr><td>`yyjson 1000:insitu_pool`</td><td>3.584</td><td>3.717</td><td>5.758</td><td>3.797</td><td>5.436</td><td>10.02</td><td>1.311</td><td>0.9024</td><td>1.129</td></tr>
  </tbody>
</table>

**怎么读这两张表**

* **RAW 解析全面超越 yyjson `insitu_pool`**：`twitter.json` **3.717 vs 3.584**（+4%）、`citm_catalog.json` **4.458 vs 3.797**（+17%）、`canada.json` **2.511 vs 1.311**（**+92%**）。浮点密集的 canada 上快近一倍，因为 RAW 的数字只存原文切片，不需要转成二进制数值。
* **RAW 格式化打印**：`twitter.json` +37%、`citm_catalog.json` +4%、`canada.json` **3.5 倍**；压缩打印 `twitter.json` +38%、`canada.json` **4.2 倍**。唯一落后的格子是 `citm_catalog.json` 的压缩打印（9.565 vs 10.02，慢约 4%）—— yyjson 的只读 copy 路径在 citm 这种以长字符串与整数为主、且高度缩进的数据上仍有微弱优势；而同一数据的大文件口径下 RAW 已反超约 4%。
* **可编辑口径同样领先**：`ljson 1000 (reuse)` 对 `yyjson 1000:mut:insitu_pool`，解析 `twitter.json` **2.03 倍**、`citm_catalog.json` +7%；`twitter.json` / `citm_catalog.json` 的 format / unformat 全部更快，`canada.json` 的 format 快 11%、unformat 基本持平。yyjson 的 `mut` 需要额外深拷贝转换一份数据，LJSON 复用模式原生可编辑。
* **零堆分配的价值**：这组测试的关键不只在"快"，而在于 RAW 与复用模式下循环期间库内部零堆分配，延迟稳定、无抖动 —— 对服务端消息处理比峰值吞吐更重要。


### 6.3 ARM Cortex-A53（历史数据，v3 时期）

> 测试平台: ARM64 开发板 | CPU: ARM Cortex-A53 | OS: Linux-5.15<br>
> 测试结果: LJSON 比 cJSON 解析最快可达 **475%**，打印最快可达 **2836%**；LJSON 比 RapidJSON 解析最快可达 **131%**，打印最快可达 **147%**（耗时含文件读写时间）

![AARCH64-Linux测试结果](image/test_for_aarch64.png)

**简要总结**

* 即使在 Cortex-A53 这种低端内核上，LJSON 相对 cJSON 的优势反而**更大**（打印最多快 28 倍），说明它的优化对弱 CPU 同样有效 —— 省下的都是实打实的指令与内存访问。
* 相对 RapidJSON 也有稳定优势（解析最多快 1.3 倍、打印最多快 1.5 倍）。
* 此组数据**含文件读写时间**，因此百分比被 I/O 摊薄了。

### 6.4 Intel i7-10700（历史数据，v3 时期）

> 测试平台: PC | CPU: Intel i7-10700 | OS: Ubuntu 18.04 (VirtualBox)<br>
> 测试结果: LJSON 比 cJSON 解析最快可达 **560%**，打印最快可达 **3184%**；LJSON 比 RapidJSON 解析最快可达 **75%**，打印最快可达 **133%**（耗时含文件读写时间）

![x86_64-Linux测试结果](image/test_for_x86_64.png)

**简要总结**

* 桌面级 x86 上，相对 cJSON 的打印优势达到 **31 倍**，解析优势 **5.6 倍**。
* 相对 RapidJSON 解析快 75%、打印快 33%（注意此组**含文件读写**，I/O 会摊薄差距）。
* 这组测试还包含了 JsonCpp、nlohmann 等 C++ 库作为对照。

### 6.5 数值转换性能

**测试方法**

```sh
make O=obj
./benchmark/benchmark.sh obj
./benchmark/benchmark.sh obj atod
```

**测试环境**

> 测试平台: PC | CPU: Intel i7-1260P | OS: Debian 13 (VMWare 26H1) | LJSON v5.0.6<br>
> 测试平台: PC | CPU: Intel i7-1260P | OS: Windows 11 (MSVC 2026) | LJSON v5.0.6<br>
> 测试命令(dtoa): `./jnum_test <num> 10000000` # 测试千万次<br>
> 测试命令(atod): `./jnum_test a <num> 10000000` # 测试千万次

![数值字符串转换测试结果](image/test_for_ldouble.png)

**图的计算口径**

* `100% = 1 倍`；`加速比 = 基准耗时 / 算法耗时 × 100%`。上排以 `snprintf` 为基准比较 `ldouble` / `grisu2` / `dragonbox`；中排分别以 `snprintf`、`grisu2`、`dragonbox` 为基准比较 `ldouble`；下排以 `strtod` 为基准比较 `jnum_atod`。
* 每根柱子是同一 A~J 分组内所有单用例加速比的算术平均。分组定义写在图最下方说明里：`d` 为底数有效数字位数（不含前导 0 和小数点），`e` 为输入的十进制指数。
* 原始日志中 `grisu2` / `dragonbox` 行的第二个百分比是 `ldouble 耗时 / 当前算法耗时`；中排将其取倒数，展示 `ldouble` 相对这些算法的加速比。
* 同一排的 Linux / Windows 子图共用同一纵轴比例。上排超过 **80 倍**、中排超过 **5 倍**后，每单位纵轴代表的加速比放大为原先的 10 倍；下排 atod 使用均匀线性刻度。柱子上方标注倍数（字号加倍），纵轴标注百分比，压缩说明放在子图右上角。
* 中排设有共用的 **80 倍虚指上限**，与上排的 80 倍压缩阈值不是一回事：这里是柱高的硬截断，不是刻度比例切换。Windows E 组那根 267.9 倍柱子若按真实高度画，会把 0~5 倍这一主要观察区（ldouble 相对 grisu2 / dragonbox）压扁。因此该柱截断在上限处，柱顶绘断裂标记与向上箭头，真实数值仍照常标注。左右两图比例一致，虚指不影响跨系统比较。

**测试结论**

| 对比 | Linux：单用例 / 分组均值 | Windows：单用例 / 分组均值 |
|------|---------:|---------:|
| `ldouble` vs `snprintf` | `9.7~86.3×` / `12.2~58.9×` | `16.0~392.5×` / `19.9~267.9×` |
| `grisu2` vs `snprintf` | `1.2~65.0×` / `6.7~39.8×` | `1.9~230.8×` / `11.0~175.3×` |
| `dragonbox` vs `snprintf` | `6.8~61.4×` / `9.4~40.0×` | `12.2~241.5×` / `15.0~175.8×` |
| `ldouble` vs `grisu2` | `0.9~16.7×` / `1.4~4.1×` | `1.0~14.3×` / `1.4~3.8× `|
| `ldouble` vs `dragonbox` | `0.9~3.1×` / `1.3~1.7×` | `0.9~2.6×` / `1.2~1.6×` |
| `jnum_atod` vs `strtod` | `2.2~18.9×` / `4.5~15.8×` | `3.4~19.1×` / `4.3~18.0× `|

**图中可以看到的细节**（一张画布、6 个子图：2 列 × 3 行）：

* **上排 — dtoa 相对 `snprintf`**：`ldouble`（蓝）、`grisu2`（橙）、`dragonbox`（绿），每组 3 根紧密柱子。两个系统下 `ldouble` 在全部 10 组都是最高柱。Windows 的 E 组分组均值达 **267.9 倍**（单用例最高 **392.5 倍**），原因是 MSVC 的 `snprintf` 在极端指数上相对更慢。
* **中排 — ldouble 相对其他算法**：每组 3 根柱子分别表示 `ldouble` 相对 `snprintf`、`grisu2`、`dragonbox` 的加速比。分组均值优势最高为相对 `grisu2` **4.1 倍**（Linux E）和相对 `dragonbox` **1.7 倍**（Linux I）；少数单用例略低于 1 倍。Windows E 的超限柱按虚指高度绘制，让 0~5 倍的对比保持可读。
* **下排 — atod 相对 `strtod`**：每组 1 根 `jnum_atod` 柱子。H/I 极小值与非规格数组最强（Linux 分组均值 **14.3~15.8 倍**，Windows **17.4~18.0 倍**），整数 J 组最弱（**4.3~4.5 倍**）。

## 7. LJSON 为什么这么快：代码级深度解析

这一章回答一个问题：**在没有 SIMD、没有内联汇编、纯 C99 的前提下，LJSON 的性能是从哪里来的？**

答案是：**它不是靠某一招"银弹"，而是把二十几种各自只贡献几个百分点的技术，按正确的层次叠加起来；其中最大的一笔，是给 RAW 模式换了整套数据模型。** 下面逐条结合最新源码说明。

阅读建议：先看 [7.2 优化层次模型](#72-优化层次模型收益从哪里来) 与 [7.3 阿姆达尔定律视角](#73-阿姆达尔定律视角先选路再抠指令) 认清收益的层级，再看 [7.4 算法与框架](#74-算法与框架模式矩阵与坐标索引-tape) 到 [7.13 零拷贝](#713-零拷贝与坐标不修改原串) 这些"改结构"的大手笔，最后看 [7.15 快速整除](#715-快速整除把除法换成乘法) 以后的"抠指令"细节；[7.20 优化清单总表](#720-优化清单总表) 可以随时当作索引回查。

### 7.1 方法论：测量 → 分析 → 优化 → 验证


LJSON 的每一项优化都遵循一个闭环，而不是"听说这样快就加上"：

```
   ┌──────────┐    ┌──────────┐    ┌──────────┐    ┌──────────┐
   │  测量    │───►│  分析    │───►│  优化    │───►│  验证    │
   │ Profile  │    │ Analyze  │    │ Optimize │    │  Test    │
   └──────────┘    └──────────┘    └──────────┘    └────┬─────┘
        ▲                                               │
        └─────────────── 未达标则回退 ───────────────────┘
```

**"验证"这一步在 LJSON 里留下了几个真实的痕迹** —— 它们都是"实测后推翻了想当然"的证据：

| 想当然的做法 | 实测结论 | 源码里的处理 |
|--------------|----------|--------------|
| 手工循环展开一定更快 | 早期在 **MSVC 下反而变慢**，最新实测在 gcc 与 MSVC 上**均有提升** | 从 `#if defined(_MSC_VER)` 特判改为两者都默认 `JSON_MANUAL_LOOP_UNFOLD 1`，仍可 `-D...=0` 关闭 |
| JSON5 全开更"完整" | 热路径上**每次取字符多一次判断** | 默认关闭，需要的人自己开 |
| 使用局部变量预先分配更快 | json_sax_print_value 按 _json_print_value_format 同样处理变慢了一点 | 保留2者各自不同的实现 |


**不采用的手段同样是有意取舍**：SIMD、内联汇编、计算型 goto、编译器专属属性（flatten / hot / cold）、端序相关的 8 字节打包写，都不出现在源码里。性能建立在算法、数据结构与标准 C 上，让它对所有架构都一样快、一样可维护。

### 7.2 优化层次模型：收益从哪里来


性能优化的收益是**分层的**，越往上收益越大、越应该先做：

```
收益大 ─────────────────────────────────────────────────► 收益小

  算法/数据结构  ►  空间换时间  ►  精度换效率  ►  内存层次  ►  减少分配  ►  CPU微架构  ►  编译器  ►  微优化
   10x~1000x        2x~100x       2x~50x        2x~10x       1.5x~5x      1.5x~4x     1.1x~2x    <1.1x
```

**LJSON 的每一项技术，都落在明确的层次上：**

| 层次 | 典型收益 | LJSON 的对应技术 | 章节 |
|------|---------:|------------------|:----:|
| **算法 / 框架选择** | 10×~1000× | **8 种解析模式 × 打印模式矩阵**（选对路径）、坐标索引 tape | 7.4 |
| **算法 / 数据结构** | 10×~1000× | 自研 **ldouble** 数值转换算法 | 7.19 |
| **空间换时间** | 2×~100× | 查找表、内存池**预分配冗余**、打印缓冲**多分配 64 字节** | 7.9 7.12 7.14 |
| **精度换效率** | 2×~50× | ldouble 的 17 位精度与最短表示取舍 | 7.19 |
| **内存层次** | 2×~10× | 32 字节 `json_object`、8 字节 `rjson_object`、连续 `json_items` 数组、小查找表 | 7.10 7.14 |
| **减少动态分配** | 1.5×~5× | bump 内存池、原地字符串复用、零堆分配循环 | 7.12 7.13 |
| **CPU 微架构** | 1.5×~4× | `likely/unlikely` 分支预测、手动循环展开、**局部 `cur` 变量**、冷热分离、独立索引展开 | 7.5 7.6 7.8 7.17 |
| **编译器** | 1.1×~2× | 编译期配置开关、`static inline`、`__attribute__((always_inline))`、移位掩码宏 | 7.10 7.17 |
| **微优化** | <1.1× | 位域复用、单次 `memcpy` 定长拷贝、快速整除 | 7.10 7.15 7.16 |

**这张表最重要的信息在最上面两行**：LJSON 最大的性能收益来自**框架层（选对模式）**和**算法层（ldouble）**，而不是底层的微优化。


补充到 RAW 模式后，层次表的最上面两行还多了一项：坐标索引 tape 属于**算法 / 数据结构**层，与模式矩阵、ldouble 并列，是收益最大的一层。

**这张表最重要的信息在最上面两行**：最大的收益来自**框架层（选对模式）**、**数据模型层（tape）**和**算法层（ldouble）**，而不是底层的微优化。

### 7.3 阿姆达尔定律视角：先选路再抠指令


阿姆达尔定律：若某部分占总时间比例 $p$，将其加速 $S$ 倍，整体加速比为

$$Speedup = \frac{1}{(1-p) + p/S}$$

| 热点占比 $p$ | 加速 $S=2$ | 加速 $S=10$ | 加速 $S=\infty$ |
|:---:|:---:|:---:|:---:|
| 10% | 1.05× | 1.09× | 1.11× |
| 50% | 1.33× | 1.82× | 2.0× |
| 90% | 1.82× | 5.26× | **10.0×** |

**结论：优化占比 10% 的代码，即使把它加速到无穷快，整体也只有 11% 的提升。**


这正是 LJSON 优先做"框架、数据模型与内存策略"的原因。实测佐证（twitter 大文件，取自 [6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测) 表1）：

```
模式1 → 模式2：换内存策略（malloc → 内存池）        903 ms → 377 ms   2.4×
模式2 → 模式3：换拷贝策略（复制 → 原地复用）        377 ms → 280 ms   1.35×
模式3 → 模式8：换数据模型（链表树 → 坐标 tape）      280 ms → 190 ms   1.47×
```

三处改动逐步把"每个值的固定框架开销"消掉，累计 **4.75 倍** —— 这就是"先优化占比最大的部分"。

### 7.4 算法与框架：模式矩阵与坐标索引 tape


LJSON 提供的 8 种解析模式 × 打印模式矩阵（见第三章）本身就是最大的一笔性能收益。

**三个正交开关，决定了七个模式**

```
┌─ 是否构建 DOM 树？ ───── DOM（1/2/3/4/5）     vs SAX（6/7）
├─ 内存从哪来？ ────────── malloc（1/4）        vs 内存池（2/3/5）
└─ 数据从哪读？ ────────── 内存字符串（1/2/3/6） vs 文件流（4/5/7）
```

**在哪一层选，就决定了上限在哪**：

| 决策 | 影响的对象 | 量级 |
|------|-----------|------|
| DOM vs SAX | 是否构建整棵树（N 次分配 + N 次挂链） | 数倍 |
| malloc vs 内存池 | 每次分配的成本（百纳秒 vs 一条指令） | 2 倍 |
| 复制 vs 原地复用 | 每个字符串的一次 malloc + memcpy | 30% |
| 文件流 vs 全量读入 | 峰值内存（GB 级 vs KB 级） | 内存降几个数量级 |

**打印侧同理**：数据是"先建 DOM 再打印"还是"SAX 直打"，差的是整棵树的构建与销毁。所以3.3 选型建议给出的默认建议是 —— **解析用模式 3，打印用 SAX 直打**。


**RAW 的核心是坐标索引（tape）**，定义见 `json.h`：

```c
typedef struct {
    uint32_t keyval; /* type:4, provided:1, escaped:1, value:26 */
    uint32_t offset;

#define RJSON_TYPE_GET(obj)         ((obj)->keyval & 0xfu)
#define RJSON_PROVIDED_GET(obj)     ((obj)->keyval >> 4 & 0x1u)
#define RJSON_ESCAPED_GET(obj)      ((obj)->keyval >> 5 & 0x1u)
#define RJSON_VALUE_GET(obj)        ((obj)->keyval >> 6 & 0x3ffffffu)
} rjson_object;                 /* 8 字节 */

typedef struct {
    uint32_t size;          /* 对象分配单元个数 */
    uint32_t offset;        /* 对象已使用单元个数 */
    rjson_object *ptr;      /* 对象头指针 */
    rjson_mem_t mems[2];    /* mems[0] 原始字符串；mems[1] 编辑字符串 */
} rjson_dom_t;
```

它相对"链表树"消除了四类开销：

| 链表树 | 坐标 tape |
|--------|-----------|
| 每节点 32 字节 + 指针追逐 | 每项 **8 字节**，连续数组顺序扫描 |
| 每节点一次分配 | 整块 tape 一次分配、之后复用 |
| 字符串要复制或原地改写 | 只记录 `(offset, value)`，原串只读 |
| 容器要链表头、count、结束项 | 容器项 `value` 存直接子节点数、`offset` 存 tape 结束下标，**不需要 end 项** |

`rjson_parse_common` 只在首轮分配 tape，之后复用 `size`/`ptr`；`_rjson_parse_value` 顺序写 tape，`_rjson_print_format` / `_rjson_print_unformat` 顺序读 tape —— 解析与打印都是**一遍顺序流式扫描**，没有指针追逐。

### 7.5 冷热分离与两阶段字符串解析


这是 LJSON 里**最典型、也最容易写错**的一类优化。原则只有一句话：

> **不经常运行的部分单独分出（做成非 `inline` 的函数），经常运行的部分做得更小并 `inline`。**

**为什么要这样做？** 一个功能往往有"快分支"和"慢分支"两条路（例如字符串"有转义 / 无转义"、内存"当前块够 / 要新开一块"）。如果把它们写成一个大函数：

* 函数体积变大，**很可能无法被内联**，每次调用都要付出函数调用开销；
* 冷分支的代码**占据热路径的指令缓存（i-cache）**，把真正高频执行的代码挤出去；
* 冷分支的额外分支会**干扰分支预测器**，也拖累寄存器的分配。

把它们拆开之后：热分支小到可以 `inline`，冷分支被"挪出"热路径，只在真正需要时才付出一次函数调用的代价。

**两种写法**

同一个功能有热/冷两个分支时，LJSON 用下面两种方式之一来拆：

**① 完整函数 `inline` 且直接包含热分支，冷分支单独实现成一个非 `inline` 的函数，由完整函数调用**

```
调用点 ──► [inline] 完整函数（含热分支）
                │
                └─(罕见)─► [非 inline] 冷分支函数
```

**② 热分支单独做成一个 `inline` 函数，失败（或"没做完"）时，再调用完整函数或冷分支函数**

```
调用点 ──► [inline] 热分支函数 ──(失败)──► [非 inline] 完整函数 / 冷分支函数
```

方式 ② 就是本章"两阶段字符串解析"的结构 —— 同一节后面有完整的源码分析。

**LJSON 里的三处实例**

| 功能 | 热版本（inline，直接含热分支） | 冷版本（非 inline，单独函数） | 热版本的特点 |
|------|------------------------------|------------------------------|--------------|
| 打印字符串 | `_json_print_string` | **`_json_print_escape_string`** | 打印字符串非转义的部分 `inline`，转义的情况单独取出作为函数 |
| 解析字符串 | `_json_parse_string_quick` | **`_json_parse_string_reuse`** / **`_json_parse_string_rapid`**（或 `_json_parse_string`） | 解析字符串非转义的部分 `inline`，转义的情况单独取出作为函数 |
| 解析值（分配对象内存） | `pjson_memory_alloc` | **`pjson_memory_alloc_block`** | 直接从当前内存块分配是大多数情况，再分配一个内存块是少数情况 |

**① 打印字符串：非转义 `inline`，转义单独成函数**

```c
/* 热版本：static inline，直接把"不含转义字符"这条快路径写在里面 */
static inline int _json_print_string(json_print_t *print_ptr, const char *val,
                                     json_strinfo_t *info, size_t addi_size)
{
    if (likely(!info->escaped)) {          /* ★ 热分支：无转义，一次 memcpy 搞定 */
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

    /* 冷分支：转义处理（逐字符扫描、\uXXXX 转换），单独一个非 inline 函数 */
    return _json_print_escape_string(print_ptr, val, info, addi_size);
}

/* 冷版本：static（非 inline），不挤占热路径的指令缓存 */
static int _json_print_escape_string(json_print_t *print_ptr, const char *val,
                                     json_strinfo_t *info, size_t addi_size)
{
    ...                                    /* 8 路展开扫描 + 逐字符转义 */
}
```

绝大多数 JSON 字符串不含转义字符，所以 `likely(!info->escaped)` 几乎总是命中：整个打印退化成"加两个引号 + 一次 `memcpy`"，而转义处理那一大段代码**完全不进入热路径**。

**② 解析字符串：非转义 `inline`，转义交给完整函数**

```c
/* 热版本：INLINE_ATTR = __attribute__((always_inline))，只处理"扫到第一个特殊字符就正常闭合"的情况 */
INLINE_ATTR
static inline int _json_parse_string_quick(json_parse_t *parse_ptr,
    char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    ...                                    /* 8 路独立索引展开扫描，得到 len 与 c */
    if (likely(c == end_ch)) {              /* ★ 热分支：正常闭合 */
        *ppstr = ptr;                       /* 设置结果指针 = 成功 */
        pinfo->escaped = 0;
        pinfo->len = len;
        _UPDATE_PARSE_OFFSET(len);
        return len;                        /* >= 0：快路径独立完成 */
    }
    /* 冷分支：把 len 作为断点交给功能完整的实现续扫 */
    return parse_ptr->parse_string(parse_ptr, len, end_ch, ppstr, pinfo, mgr);
}

/* 冷版本：static（非 inline），处理转义、\uXXXX、文件分块读等完整情况 */
static int _json_parse_string_reuse(json_parse_t *parse_ptr, int poffset, ...)
```

调用点（`_json_parse_value_rapid` 里解析 key）：

```c
    if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                 &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
        goto err;
    }
```

> 关键点：`parse_ptr->parse_string` 单独存在时**功能完全正常** —— 把 `quick 路径` 整个去掉也照样能解析，只是慢。回落由 `quick` 内部完成，调用点只需判断返回值是否 `< 0`。
> 也就是说 **quick 路径 是纯粹的性能优化层，正确性由那个功能完整的版本兜底**。

**③ 解析值时分配对象内存：从当前块分配 `inline`，新开一块单独成函数**

```c
/* 热版本：static inline，绝大多数分配都在当前块内完成 */
static inline void *pjson_memory_alloc(size_t size, json_mem_mgr_t *mgr)
{
    if (likely((mgr->cur_node->cur - mgr->cur_node->ptr) + size <= mgr->cur_node->size)) {
        void *p = mgr->cur_node->cur;      /* ★ 热分支：指针加一下就完事 */
        mgr->cur_node->cur += size;
        return p;
    }
    return pjson_memory_alloc_block(size, mgr);   /* 冷分支：当前块不够了 */
}

/* 冷版本：static（非 inline），malloc 一个新块并挂到链表上 */
static void *pjson_memory_alloc_block(size_t size, json_mem_mgr_t *mgr) { ... }
```

解析一个 JSON 要分配成千上万个对象，其中"当前块还有空间"是绝大多数情况；只有块用尽时才需要真正去 `malloc`。把后者拆成独立函数后，热路径就是一个 `inline` 的指针加法。

**两种方式怎么选**

| 判断依据 | 选 ①（完整函数 inline，冷分支外挂） | 选 ②（热分支 inline，失败后回落） |
|----------|:---:|:---:|
| 热分支能否独立完成整个功能 | 能（只是结果不同） | 不能（可能"扫一半发现不对"） |
| 冷分支是否需要热分支的中间结果 | 不需要 | 需要（如 `len` 断点续扫） |
| 典型例子 | 打印字符串、内存块分配 | 解析字符串（quick 路径） |

一句话：**能在分支里一次做完的用 ①，可能需要"做不完再补"的用 ②。**


**一次性分派：同一功能的两套实现**

上面讲的是**同一实现内部的冷热分支分离**。LJSON 里还有另一类分离：**同一功能的两套实现**（一套为内存字符串优化、一套支持文件流分块读），防止"为了兼容慢场景而让通用实现变复杂，进而拖快慢场景"。

`json_parse_t` 里放着三个函数指针，在 `json_parse_common` 里**一次性选好**，之后每次调用都是直接跳转、零判断：

```c
typedef struct _json_parse_t {
    void (*skip_blank)(struct _json_parse_t *parse_ptr);
    int (*parse_string)(struct _json_parse_t *parse_ptr, int poffset,
        char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr);
    int (*parse_value)(struct _json_parse_t *parse_ptr, json_object **root);
} json_parse_t;
```

| 功能 | 通用版（支持文件流分块读） | 内存版（数据全在内存） |
|------|--------------------------|----------------------|
| 跳过空白 | `_skip_blank` | `_skip_str_blank`（内部走 `_skip_blank_rapid`） |
| 解析字符串 | `_json_parse_string` | `_json_parse_string_rapid` / `_json_parse_string_reuse` |
| 解析值 | `_json_parse_value` | `_json_parse_value_rapid` |

内存版省掉了"数据够不够、要不要再读一块"的 `_get_parse_ptr` 判断，可以直接 `parse_ptr->str + offset` 取指针，还能安全 `inline`。两类分离一句话说清：**同一实现里的冷热分支**让热分支小到能 inline；**不同实现**避免慢场景（文件流）的兼容逻辑把快场景（全内存）拖慢。


这是"冷热分离"思想在**同一个函数内部**的延伸，也是 LJSON 字符串解析最关键的一招。

**思路：绝大多数 JSON 字符串不含转义字符。** 所以把"不含转义"的这种情况单独抽成一个 **`always_inline`** 的小函数，先跑它；只有当它没能完成（说明遇到了转义、特殊字符、文件边界等）时，才回落到功能完整的通用版本。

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

    /* ① 一路扫到第一个"特殊字符"为止（8 路独立索引展开） */
#if JSON_MANUAL_LOOP_UNFOLD
    const unsigned char *s = (const unsigned char *)str;
    while (1) {
        if (unlikely(_is_special_char(s[0]))) {         break; }
        if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
        ... /* 共 8 路独立索引 */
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
        /* ② 只有确认是正常闭合，才真正产出结果 */
        if (parse_ptr->reuse_flag) {
            ptr = bak;                                   /* 复用模式：原地指向原始 buffer */
        } else {
            if (unlikely((ptr = (char *)_parse_alloc(parse_ptr, len + 1, mgr)) == NULL)) {
                JsonErr("malloc failed!\n");
                return 0;                                /* 失败 */
            }
            memcpy(ptr, bak, len);
        }
        ptr[len] = '\0';
        *ppstr = ptr;                                    /* ★ 设置结果指针 */
        pinfo->escaped = 0;
        pinfo->len = len;
        _UPDATE_PARSE_OFFSET(len);
        return len;                                      /* 返回长度（>= 0，成功） */
    }

    return parse_ptr->parse_string(parse_ptr, len, end_ch, ppstr, pinfo, mgr);
}
```

**调用点长这样**（`_json_parse_value_rapid` 里解析 key、特殊引号 key、字符串值，共三处；这里给出其中一处）：

```c
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
```

**读懂这几行，就读懂了这个设计**

1. `quick 路径` **先跑**：8 路独立索引展开扫到第一个特殊字符，`len` 是已扫过的长度，`c` 是那个字符。
2. `likely(c == end_ch)` —— 绝大多数字符串正常闭合，快路径**独立完成**：复用/复制、设置 `*ppstr` 与 `pinfo`，`return len`。
3. 否则 `return parse_ptr->parse_string(parse_ptr, len, ...)` —— **快速路径已经扫过的部分不白扫**，`len` 作为断点交给完整实现续扫。
4. 调用点只有一个 `unlikely(... < 0)` 判断：明确告诉编译器"失败是罕见的"，把错误处理代码挪到 fall-through 之外。

**为什么这样更快？**

| 收益 | 说明 |
|------|------|
| **快速路径极致小** | `quick 路径` 只有"扫描 + 一次分配 + 一次 memcpy"，被 `always_inline` 内联后几乎没有函数边界 |
| **慢路径不污染 i-cache** | 转义处理、`\uXXXX` 转 UTF-8（含 `utf16_literal_to_utf8`）、文件分块读等复杂代码都在**独立的函数**里，不占热路径的指令缓存 |
| **分支预测友好** | `unlikely` 让 CPU 几乎总是正确预测走快速路径 |
| **零冗余判断** | 快速路径里根本没有"处理转义"的分支，连判断都不做 |

**`parse_ptr->parse_string` 单独存在，功能本身完全正常** —— 这一点很重要：

* 它是一个**函数指针**，在 `json_parse_common` 里按场景绑定到 `_json_parse_string`（文件流）/`_json_parse_string_rapid`（内存池）/`_json_parse_string_reuse`（原地复用）三种实现之一。
* 就算把 `quick 路径` 整个去掉，只调用 `parse_ptr->parse_string`，解析功能也**完全正确**，只是慢一些。
* SAX 解析路径上，它被绑定为 `_json_sax_parse_string`。

也就是说：**`quick 路径` 是纯粹的性能优化层，不是功能层。** 这种"快速路径前置 + 完整路径兜底"的结构，保证了性能优化永远不会牺牲正确性 —— 因为正确性由那个功能完整的版本兜底。


**另外两处调用点**（特殊引号的 key 与字符串值，只是目标字段和内存管理器不同）：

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

RAW 侧是同构的 `_rjson_parse_string_quick`，快路径用 `RJSON_SET2(item, type, len)` 与 `item->offset = bak - base` 写 tape，失败时把 `len` 作为断点交给 `_rjson_parse_string` 续扫。**quick 是纯粹的性能优化层，正确性由那个功能完整的版本兜底** —— 把 quick 整个去掉，解析依然完全正确。

### 7.6 局部变量与寄存器驻留

把结构体成员搬成局部变量，是让编译器把热数据放进寄存器的前提。`_rjson_parse_value` 开头一口气把整组游标局部化：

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

于是主循环全是寄存器里的 `str += len + 1;`、`dom_offset++`、`++count`，不必反复从 `dom` / `orig` 结构体加载 `offset/size/ptr`。同样的手法在打印侧是 `_json_print_value_format` 的局部 `cur` 与 `item_count`，在 RAW 打印侧是局部 `cur` / `end` / `dom_cnt`。

`print_ptr->cur` 是**结构体成员，位于内存**；而 `cur` 是**局部变量，编译器几乎总是把它放在寄存器里**。打印过程中的典型操作是 `memcpy(cur, "null", 4); cur += 4;`：用结构体成员时每次写都是"读内存 → 写内存 → 写回成员"，而且编译器无法确信它不会被别的指针改写（别名分析）；用局部副本则全程在寄存器里推进，只在必要时刻同步一次。

`item_array` 只存 **uint32_t 下标**（4 字节/层）而不是父对象指针，`count` 也是局部寄存器变量：压栈前把运行中计数写进父容器项的 `value`，弹栈时再从弹出来的父项读回，扩容后不需要遍历刷新任何指针。

### 7.7 场景针对性：空白与分隔符的概率分层

空白处理是"按场景写不同的实现"最典型的例子。真实 JSON 里，key 后面大概率是 0 或 1 个空格，容器后的缩进则可能是很长的连续 run；两者用同一套扫描都会浪费。

`json.c` 里的分层（`JSON_PARSE_SKIP_COMMENT` 关闭时生效）：

```c
static inline uint32_t _skip_blank_rapid(const unsigned char *str)
{
    const unsigned char *bak = str;
    uint32_t cnt = 0;
#if JSON_MANUAL_LOOP_UNFOLD
    while (1) {
        if (!IS_BLANK(str[0])) { str += 0; break; }
        if (!IS_BLANK(str[1])) { str += 1; break; }
        ... /* 共 8 路独立索引 */
        str += 8;
    }
#endif
    cnt = (uint32_t)(str - bak);
    /* JSON_PARSE_SKIP_COMMENT 打开时这里有注释回环 */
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

| 调用点 | 用什么 | 依据 |
|--------|--------|------|
| key 与冒号前后、冒号后的值前 | `_skip_small_blank_rapid` | 绝大多数是 0/1 个空格，两次寄存器判断直接返回 |
| 逗号后、容器打开后、注释回环 | `_skip_blank_rapid` | 缩进 run 可能很长，8 路批量最优 |
| 开启注释支持 | 宏把 `_skip_small_blank_rapid` 直接映射到 `_skip_blank_rapid` | 注释处理不能跳过完整扫描 |

分隔符同样是概率分层。`_rjson_parse_value` 的 `next4` 把最高概率的逗号放在 switch 第一个 case，闭合括号 fallthrough 承接，只有其它字符才进"跳一次空白再重试"的 default：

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

`parent_ch` 缓存当前层级的闭合字符，`retry` 保证"跳空白再重试"每轮最多一次。可编辑 DOM 的 `_json_parse_value_rapid` 用同样的结构。冒号也是先直接判 `*str != ':'` 再考虑空白，绝大多数情况一次比较就过。

### 7.8 数据去关联：独立索引展开

顺序依赖的 `c = *str++; if (unlikely(_is_special_char(c))) break;` 串成一条加载-比较链，CPU 无法并行；改成**互不依赖的独立索引查表**，编译器与乱序执行核心可以同时发射多路加载与查表，便于编译器做并行优化：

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

`_skip_blank_rapid` 的 8 路 `IS_BLANK(str[k])` 同理，`_is_special_char` / `_is_escape_char` 背后都是 256 项 LUT，判定与映射一次查表完成。这既保留了手动循环展开"控制开销摊到 8 字节"的收益，又消除了指针自增带来的串行依赖，是字符串与缩进扫描能逼近内存带宽的关键。

注意 `INLINE_ATTR`（`__attribute__((always_inline))`）只用在 quick 路径上，完整路径保持普通 `static` 函数 —— 代码体积与 i-cache 占用同样受控。

### 7.9 打印热路径：局部 cur + SYNC 宏 + 多分配 64 字节


这是打印侧最关键的三招，它们配合得非常紧密。先看 `_json_print_value_format` 的骨架：

```c
static int _json_print_value_format(json_print_t *print_ptr, json_object *json)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *parent = NULL;
    struct json_list *first = NULL;
    const char *brackets[2] = {"[]", "{}"};
    char rbracket = '\0';
    char *cur = print_ptr->cur;                    /* ★① 局部副本 */
    int item_count = print_ptr->item_count;        /* ★① 局部副本 */
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    _PRINT_PTR_REALLOC_SYNC(0);
    goto next2;

next1:
    if (parent->ikey.type == JSON_OBJECT) {
        _PRINT_ADDI_FORMAT_SYNC(print_ptr, item_depth + 1);   /* ★② 需要同步的调用 */
        if (json->ikey.len) {
            _JSON_PRINT_STRING_SYNC(print_ptr, json->key, &json->ikey);
            memcpy(cur, ":\t", 2); cur += 2;                  /* ★③ 无需同步，直接写 cur */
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
    print_ptr->cur = cur;   // store the pointer              /* ★④ 收尾写回 */
```

**① 为什么要把 `print_ptr->cur` 拷贝成局部变量 `cur`？**

`print_ptr->cur` 是**结构体成员，位于内存**；而 `cur` 是**局部变量，编译器几乎总是把它放在寄存器里**。

打印过程中的典型操作是 `memcpy(cur, "null", 4); cur += 4;`：

* 用 `print_ptr->cur`：每次写都是"读内存 → 写内存 → 写回成员"，而且编译器无法确信 `print_ptr->cur` 不会被别的指针改写（别名分析），可能反复重新加载。
* 用 `cur`：全程在寄存器里推进，只在必要时刻同步一次。

同理 `item_count` 也被拷贝成局部变量 —— 它每打印一个对象就 `++`，是第二热的数据。

**② `_XXX_SYNC` 宏：只在"可能 realloc"的调用前后同步**

`cur` 是副本，那么调用那些内部会改 `print_ptr->cur` 的函数时，就必须先写回、再取回。这就是四个 `SYNC` 宏的作用：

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

四个 `SYNC` 宏（`_PRINT_PTR_REALLOC_SYNC` / `_PRINT_ADDI_FORMAT_SYNC` / `_JSON_PRINT_STRING_SYNC` / `_JSON_PRINT_BINARY_SYNC`）结构完全一致：

```
写回 print_ptr->cur（和 item_count）
  → 调用可能 realloc 的函数
  → 取回 print_ptr->cur（和 item_count）
```

`realloc` 之后缓冲区可能整个搬了家，所以**必须**重新取回指针 —— 这正是同步的意义。

**③ 不需要同步的写入：直接操作 `cur`**

像 `memcpy(cur, "null", 4); cur += 4;`、`*cur++ = ' '`、`memcpy(cur, ":\t", 2);` 这类**定长小写入**，因为它们的前提是"缓冲区还有空间"（由前面的 `SYNC` 保证），所以可以完全绕开 `print_ptr`，只在寄存器里推进。

**④ `_PRINT_ALLOC_ADDI_SIZE` = 64：多分配 64 字节，换多次免检查**

这是本节最精华的一处。注意 `SYNC` 宏的判断条件不是"剩余空间 < nz"，而是：

```c
GET_BUF_FREE_SIZE(print_ptr) < (nz + _PRINT_ALLOC_ADDI_SIZE)     /* nz + 64 */
```

**含义：只要剩余空间不足 64 字节，就触发一次扩容；而扩容时会多要 64 字节。**

于是：

* **一次扩容之后，缓冲区至少还有 64 字节的余量**；
* 接下来的若干次小写入（`"null"` 4 字节、`"true"` 4 字节、`":\t"` 2 字节、缩进、逗号……）都**命中"剩余 ≥ 64"这个条件，直接跳过检查与 realloc**；
* 也就是说：**把"每写一次检查一次"变成了"每 64 字节左右才检查一次"。**

这是一次典型的**空间换时间**：

| 代价 | 收益 |
|------|------|
| 每次扩容多要 **64 字节**（可能末尾有些用不上） | 后续多次写入**免检查、免 realloc 调用** |
| 内存浪费 ≤ 64 字节 | 省掉数十次 `GET_BUF_FREE_SIZE` 比较与分支 |

64 这个数字也选得很讲究：**足够大**（能覆盖绝大多数连续小写入），又**足够小**（远小于 L1 cache line 的浪费容忍度，且不会让 buffer 尾部浪费明显）。

**三招合起来的效果**

```
局部 cur        → 写入全程在寄存器，省掉 N 次内存读改写
SYNC 宏         → 只在真正可能 realloc 的 4 个调用点同步，其余零开销
多分配 64 字节  → 把"每次检查"降为"每 ~64 字节检查一次"
```

这就是 LJSON 打印能跑到 **8 GB/s 级**压缩吞吐（见 [6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)）的直接原因之一。


**RAW 打印把容量检查也分了冷热**：`rjson_print_common` 在循环前按 `L0 + E + 4N + 128` 一次性预留 unformat 的整个安全容量（unformat 的总上界可静态证明），循环内不再检查；format 的缩进开销随最大深度平方增长、深度事先未知，仍保留每值检查，并用 `extra_size` 增量维护 `(item_depth + 2)^2` 这一项：

```c
/* format：每值检查，extra_size 等价于 128 + (item_depth + 2)^2 */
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
    memcpy(cur, val_str, val_value);   /* 转义后的序列直接复制 */
    cur += val_value;
    *cur++ = '"';
    break;
```

循环内全部是 `memcpy` / `*cur++`，没有逐字符转义、没有回退。容器先判空（`val_offset == dom_cnt` 直接写 `[]`/`{}`，不压栈），非空才把父容器下标压进 `item_array` 并 `continue`；闭合循环靠 `dom_cnt == parent_end`，不需要 `skip_comma` 之类的标志。format 与 unformat 两套循环各自独立，并都带上 `NOINLINE_ATTR`：不加时 gcc 会把两者归并，让格式化的缩进分支污染压缩打印热路径，实测 unformat 吞吐下降约 **10%**。保持两条独立函数，是"冷热分离"在编译单元层面的延伸。

### 7.10 数据结构：32 字节 json_object 与 8 字节 rjson_object


```c
typedef struct {
    struct json_list list;   /*  8 字节：链表节点 */
    char *key;               /*  8 字节：键（只有 JSON_OBJECT 的子对象才有） */
    json_strinfo_t ikey;     /*  4 字节：键的信息（含类型！） */
    json_strinfo_t istr;     /*  4 字节：字符串/二进制值的信息 */
    json_value_t value;      /*  8 字节：值（union） */
} json_object;               /* 合计 32 字节（64 位系统） */
```

**为什么是 32 字节？**（v5.0.0 从 40 字节压缩而来，解析速度因此提升 5%~10%）

* **32 是 2 的幂，且刚好是半个 cache line**：两个对象 64 字节（1 条 cache line），四个对象 128 字节，与 cache line 和常见预取粒度对齐。
* **对象体积直接决定 cache 能装下多少节点**：32 字节意味着同样的 cache 容量能多放 25% 的节点，遍历链表时的 cache miss 显著减少。

**位域的巧思：类型藏在哪？**

```c
typedef struct {
    uint32_t type:4;      /* json 对象类型 —— 类型不占独立字段！ */
    uint32_t escaped:1;   /* 是否含需要转义的字符 */
    uint32_t alloced:1;   /* 是否在堆中分配（SAX 接口用） */
    uint32_t len:26;      /* 字符串长度，最大 67108863 */
} json_strinfo_t;         /* 只占 4 字节 */
```

最精妙的一点：**对象的类型没有单独占一个字段，而是塞进了 `ikey` 的 4 位位域**。`ikey` 本来就要存键的信息，把 `type` 借位进去，就省掉了整个枚举字段的空间。这是从 40 字节压到 32 字节的关键之一。

相应的取值方式就是直接读这个位域，源码里随处可见，没有额外函数调用：

```c
if (json->ikey.type == JSON_STRING) {   /* ★ 直接读位域 */
    ...
}
```

**union 省值空间**

```c
typedef union {
    json_number_t vnum;    /* bool / int32 / uint32 / int64 / uint64 / double */
    char *vstr;            /* 字符串 */
    void *vbin;            /* 二进制 */
    struct json_list head; /* 数组/对象的子链表头 */
} json_value_t;            /* 都是 8 字节 */
```

所有值类型共用一个 8 字节 union —— 一个数组节点和一个 double 节点**一样大**。


RAW 节点则**不用位域**，改用移位掩码宏操作整数数值位模式：

```c
#define RJSON_TYPE_GET(obj)         ((obj)->keyval & 0xfu)
#define RJSON_PROVIDED_GET(obj)     ((obj)->keyval >> 4 & 0x1u)
#define RJSON_ESCAPED_GET(obj)      ((obj)->keyval >> 5 & 0x1u)
#define RJSON_VALUE_GET(obj)        ((obj)->keyval >> 6 & 0x3ffffffu)
#define RJSON_TYPE_SET(obj, v)      ((obj)->keyval = ((obj)->keyval & ~0xfu) | (uint32_t)(v))
#define RJSON_VALUE_SET(obj, v)     ((obj)->keyval = ((obj)->keyval & ~(0x3ffffffu << 6)) | ((uint32_t)(v) << 6))
```

好处有三：一次整体写取代位域的读-改-写；位模式由移位明确定义，**不依赖 C 位域的位序（LSB/MSB）与 ABI**；`keyval` 与 `offset` 都是普通 `uint32_t`，**没有端序假设**，也没有 8 字节打包写那种隐式小端依赖。`RJSON_SET2` / `RJSON_SET3` 把最常用的"类型 + 值"、"类型 + escaped + 值"合成一次 32 位 store。

对比 yyjson 的 `yyjson_val` 是 **16 字节/value**，RAW 节点只有它的一半；tape 项数与 yyjson val 数相等，写入总字节更少。

### 7.11 链表设计：O(1) 追加的单向循环链表


```c
struct json_list {
    struct json_list *next;      /* 只有一个指针！ */
};
```

LJSON 用**单向**链表管理子对象（而不是 cJSON 那种双向链表），每个节点只占 8 字节。那怎么做到 O(1) 追加？

```c
static inline void json_list_add_tail(struct json_list *list, struct json_list *head)
{
    if (unlikely(json_list_empty(head))) {
        list->next = list;              /* 空表：自己指向自己 */
        head->next = list;
    } else {
        list->next = head->next->next;  /* 新节点指向当前的 first */
        head->next->next = list;        /* 原 first 的前驱（即 tail）改指新节点 */
        head->next = list;              /* head 指向新的 tail */
    }
}
```

**约定：`head->next` 指向尾节点，`tail->next` 指向头节点。**

| 操作 | 复杂度 | 说明 |
|------|:------:|------|
| 追加到尾部 | **O(1)** | 解析时 99% 的操作，这是热路径 |
| 取第一个元素 | **O(1)** | `head->next->next` |
| 取最后一个元素 | **O(1)** | `head->next` |
| 删除 | O(N)（需找前驱） | 冷路径，可接受 |

**取舍很清晰**：解析是"不断往后追加"的过程，所以把**追加**做成 O(1)，代价是删除需要遍历找前驱 —— 而删除在 JSON 处理中是低频操作。这也是"冷热分离"思想在数据结构上的体现：**让高频操作最快，把成本转嫁给低频操作。**


### 7.12 内存复用：bump 池、打印缓冲与零堆分配循环


```c
static inline void *pjson_memory_alloc(size_t size, json_mem_mgr_t *mgr)
{
    if (likely((mgr->cur_node->cur - mgr->cur_node->ptr) + size <= mgr->cur_node->size)) {
        void *p = mgr->cur_node->cur;
        mgr->cur_node->cur += size;
        return p;
    }
    return pjson_memory_alloc_block(size, mgr);   /* 慢路径：再申请一个大块 */
}
```

这就是经典的 **bump allocator（指针碰撞分配器）**：

* **快路径**：一次减法、一次比较、一次加法、一次赋值 —— **没有函数调用、没有空闲链表、没有边界标记**。
* **慢路径**只在当前块用尽时触发，一次申请 `mem_size`（默认 `JSON_POOL_MEM_SIZE_DEF` = **8192**，可由 `obj_mgr.mem_size` 指定）的大块。
* `likely()` 告诉编译器"绝大多数情况下走快路径"，让快路径排在 fall-through 上。

对比 `malloc`：后者要维护空闲链表 / bin、处理合并分割、可能触发系统调用 —— **每次调用几十到几百纳秒**，而 bump 分配是**一两条指令**。

**这也是一处"空间换时间"**：一次性多要 8192 字节（其中一部分暂时用不上），换来成百上千次分配免于进入 `malloc`。

**代价（必须知道）**：内存块只能**统一申请、统一释放**，无法单独释放某个对象。所以它按用途分成三个独立的管理器：

```c
typedef struct {
    bool valid;
    json_mem_mgr_t obj_mgr;    /* 管理 json_object */
    json_mem_mgr_t key_mgr;    /* 管理键值 */
    json_mem_mgr_t str_mgr;    /* 管理 JSON_STRING 的值 */
} json_mem_t;
```

> 分成三个而非一个，是因为 `json_object` 可能有**内存地址对齐要求**，把它和变长的字符串混在一个块里会造成对齐浪费。

内存池的大小在解析开始时按文件大小估算（又一次"预分配"）：

```c
    if (choice->mem && !choice->mem->valid) {
        pjson_memory_init(choice->mem);
        mem_size = total_size / JSON_PARSE_NUM_DIV_DEF;      /* 默认按 1/8 估算 */
        if (mem_size < choice->mem_size)
            mem_size = choice->mem_size;
        choice->mem->obj_mgr.mem_size = mem_size;
        choice->mem->key_mgr.mem_size = mem_size;
        choice->mem->str_mgr.mem_size = mem_size;
    }
```

而 `pjson_memory_refresh` 让内存池可以循环使用：

```c
static void _json_mem_refresh(json_mem_mgr_t *mgr)
{
    struct json_list *head = &mgr->head;
    if (!json_list_empty(head)) {
        /* 释放除第一个块之外的所有块 */
        ...
        first->cur = first->ptr;     /* 写指针回到块首 —— 下一轮从零开始复用 */
        mgr->cur_node = first;
    }
}
```

**只保留第一个块、写指针归零** —— 这就是零堆分配模式循环复用的全部秘密。
打印到字符串时的扩容策略（避免过度扩容，也避免频繁扩容）：

```c
static int _print_str_ptr_realloc(json_print_t *print_ptr, size_t slen)
{
    size_t used = GET_BUF_USED_SIZE(print_ptr);
    size_t len = used + slen + 1;

    /* ① 按"已打印对象数 vs 预估总数"的比例，一次性把容量补到位 */
    while (print_ptr->item_total < print_ptr->item_count) {
        print_ptr->item_total += JSON_PRINT_NUM_PLUS_DEF;       /* 默认 +64 */
        print_ptr->size += print_ptr->plus_size >> 2;
    }
    if (print_ptr->item_total - print_ptr->item_count > print_ptr->item_count) {
        print_ptr->size += print_ptr->size;                    /* 剩余还很多 → 翻倍 */
    } else {
        print_ptr->size += (uint64_t)print_ptr->size *
            (print_ptr->item_total - print_ptr->item_count) / print_ptr->item_count;  /* 按比例精确增长 */
    }

    while (print_ptr->size < len)
        print_ptr->size += print_ptr->plus_size;               /* 默认 8192 */
    ...
}
```

**设计要点**

* **利用 `item_total` 这个先验信息**：调用者传入对象总数（或用 `json_item_total_get` 算出），库就能估算还差多少空间，**一次性扩到位**，而不是每次差一点就 realloc。
* **剩余多时翻倍（O(1) 摊还）**，剩余少时按比例精确增长（避免浪费内存）。
* 配合 `json_print_ptr_t` 外部传入，可以做到**跨多次打印完全复用同一块缓冲**（零堆分配模式的基础）。

统计一下 LJSON 里**所有"预分配 / 多分配"的地方**，可以看到同一套思路贯穿全库：

| 位置 | 预留策略 | 默认值 | 换来的收益 |
|------|----------|-------:|------------|
| 内存池块大小 | 一次申请大块 | `JSON_POOL_MEM_SIZE_DEF` = 8192 | 成百上千次分配免进 malloc |
| 打印缓冲扩容 | 几何增长 + 按对象数预估 | `JSON_PRINT_SIZE_PLUS_DEF` = 8192 | 减少 realloc 次数 |
| 打印热路径检查 | 多检查 64 字节余量 | `_PRINT_ALLOC_ADDI_SIZE` = 64 | 多次小写入免检查 |
| 对象栈数组 | 栈上先备好 16 个 | `JSON_ITEM_NUM_PLUS_DEF` = 16 | 浅层 JSON 完全不用堆 |
| 解析读缓冲 | 固定窗口 | `JSON_PARSE_READ_SIZE_DEF` = 8192 | 常数内存 + 快路径命中 |
| 内存池初始估算 | 按文件大小 1/8 | `JSON_PARSE_NUM_DIV_DEF` = 8 | 减少块扩容次数 |


**复用内存，减少页表处理**：反复申请/释放大块内存会带来页表与 TLB 抖动；把同一块内存留在循环里复用，实测在高频循环解析/打印场景可带来 **40%~60%** 的吞吐提升，同时让延迟变得可预测。RAW 侧把复用做得更彻底：`rjson_parse_common` 保留 `dom->size` / `dom->ptr`，只清 `dom->offset` 与 `mems[*].offset`；tape 不足时 `_rjson_object_block_realloc` 按 1.5 倍增长；`mems[1]` 是单块缓冲，编辑字符串逐个追加。RAW 的 twitter tape 稳态约 213 KB，而 yyjson 内存池按官方 `yyjson_read_max_memory_usage`（约 12 倍输入）预留 7.2 MB —— 按每 MB 内存预算的吞吐算，差距是一个数量级。

### 7.13 零拷贝与坐标不修改原串


复用模式（模式3）的字符串解析 `_json_parse_string_reuse` 的核心：

```c
    end = parse_ptr->str + parse_ptr->size;
    str = parse_ptr->str + parse_ptr->offset;
    bak = str;
    ptr = str;
    *ppstr = str;              /* ★ 直接指向原始 buffer，不分配、不拷贝 */
    str += poffset;

loop1:
    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) goto next1;
        /* 手工展开 8 次 */
        ...
    }

next1:
    switch (c) {
    case '\"':
        {
            len = (int)(str - bak - 1);
            _UPDATE_PARSE_OFFSET(len);
            ptr[len] = '\0';                  /* ★ 就地截断，原地写入结束符 */
            pinfo->escaped = escaped != 0;
            pinfo->len = len;
            return len;
        }
```

而 `quick 路径` 里对应的分支更简洁（`parse_ptr->reuse_flag` 为真时）：

```c
            if (parse_ptr->reuse_flag) {
                ptr = bak;                    /* 零拷贝：直接指向原始位置 */
            } else {
                ptr = _parse_alloc(parse_ptr, len + 1, mgr);   /* 分配 + 拷贝 */
                memcpy(ptr, bak, len);
            }
            ptr[len] = '\0';
```

两个 ★ 是关键：

1. `*ppstr = str` / `ptr = bak` —— 解析出的字符串**直接指向输入 buffer**，没有 `malloc`、没有 `memcpy`。
2. `ptr[len] = '\0'` —— 就地写入结束符，把原始 JSON 文本"改造"成可用的 C 字符串。

**省掉了什么**：对每个字符串值，省掉一次 `malloc` + 一次 `memcpy`。twitter.json 里字符串值占比很高，这就是模式 2 → 模式 3 还能再快 29% 的原因。

**代价（必须知道）**：原始 buffer 会被就地修改，且在 json 使用期间**不能释放**。这也是为什么它叫"复用"而不是"拷贝"。


RAW 走得更远：`_rjson_parse_string_quick` 只写 `RJSON_SET2(item, type, len)` 与 `item->offset = bak - base`，**原始字符序列完全不动**；打印时 `val_str = dom->mems[RJSON_PROVIDED_GET(val_item)].str + val_offset` 取出切片直接 `memcpy`。编辑值追加到 `mems[1]` 并置 `provided=1`，因此"改值"与"原串只读"可以同时成立。`mems[0]` 甚至不要求尾 0，是纯粹的字符序列。

### 7.14 空间换时间：查表法、信息记录与访问加速


LJSON 在解析时就**顺手**把这些元信息记录到对象里：

| 记录项 | 存在哪 | 省掉了什么 |
|--------|--------|-----------|
| 字符串长度 | `info.len` | 打印时不必再调 `strlen` |
| 是否含转义字符 | `info.escaped` | 打印时不必再扫描一遍判断要不要转义 |
| 键的哈希 | `json_item_t.hash` | 查找时不必每次重算哈希 |
| 对象类型 | `ikey.type` | 打印时不必反复判断分支 |

**效果最直观的是打印路径**：

```c
static inline int _json_print_string(json_print_t *print_ptr, const char *val,
                                     json_strinfo_t *info, size_t addi_size)
{
    if (likely(!info->escaped)) {              /* ★ 解析时就知道：这个串没有转义字符 */
        char *cur = NULL;
        size_t len = info->len;                /* ★ 解析时就知道：不用 strlen */
        _PRINT_PTR_REALLOC(len + 3 + addi_size);
        cur = print_ptr->cur;
        *cur++ = '\"';
        memcpy(cur, val, len);                 /* 一次 memcpy 搞定 */
        cur += len;
        *cur++ = '\"';
        print_ptr->cur = cur;
        return 0;
    }

    return _json_print_escape_string(print_ptr, val, info, addi_size);  /* 慢路径 */
}
```

**绝大多数 JSON 字符串不含转义字符**，所以这个 `likely` 分支几乎总是命中：整个打印退化成"加两个引号 + 一次 memcpy"。而如果一个库不记录 `escaped`，它就必须逐字符扫描一遍 —— 打印一个 100 字节的字符串就要多跑 100 次判断。

**哈希也只在建 items 时算一次**：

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

> 这一节的本质也是"空间换时间"：用 `json_strinfo_t` 的 4 个字节，换掉运行时的重复扫描。
`json_get_items` 把 `JSON_ARRAY` / `JSON_OBJECT` 的所有子对象抽成一个**连续数组** `json_item_t[]`：

```c
typedef struct {
    uint32_t hash;
    json_object *json;
} json_item_t;

typedef struct {
    uint32_t conflicted:1;    /* 是否有哈希冲突 */
    uint32_t reserved:31;
    uint32_t total;           /* 数组容量 */
    uint32_t count;           /* 当前数量 */
    json_item_t *items;
} json_items_t;
```

对 `JSON_OBJECT`，会按哈希排序一次，之后查找就是**二分**：

```c
static inline void json_object_items_sort(json_items_t *items)
{
    items->conflicted = 0;
    if (items->count > 1) {
        uint32_t i = 0;
        qsort(items->items, items->count, sizeof(json_item_t), _json_hash_cmp);
        for (i = 1; i < items->count; ++i) {
            if (items->items[i-1].hash == items->items[i].hash) {
                items->conflicted = 1;      /* 有冲突：查找时退化成线性比对 key */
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
                return items->items[middle].json;      /* ★ 无冲突：直接命中 */
            /* 有冲突：在相邻同 hash 区间内线性比对 key 内容 */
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

**复杂度对比**

| 访问方式 | 数组 | 对象 |
|----------|------|------|
| 链表逐个遍历（默认 `json_get_object_item`） | O(N) | O(N) |
| `json_get_items` + `items[i]` | **O(1)** | — |
| `json_get_items` + `json_search_object_item` | — | **O(logN)**（无哈希冲突时） |

`conflicted` 标记的巧思：**排序时顺手检测是否存在哈希冲突**。无冲突时查找直接返回 middle 的元素（O(logN)）；有冲突时才退化到线性比对 key 内容。绝大多数真实 JSON 的 key 哈希不冲突，所以走的是快路径。

同时这也是一次**索引（Indexing）**式优化：连续数组比链表遍历的 cache 友好度高得多。
查表法的本质是：**输入域有限、计算代价高的操作，把结果预先算好，运行时用一次内存访问替代一串计算。**

LJSON 在数值引擎与字符串处理里大量使用：

**① 两位数转字符串表（一次查表出 2 个字符）**

```c
static const char ch_100_lut[200] = {
    '0','0','0','1','0','2', ... '9','8','9','9',
};
```

`ch_100_lut[n<<1]` 直接给出 `00`~`99` 的两个字符。写数字时**一次查表出两位**，比"除 10 取余 + 加 '0'"快得多。

**② 尾零计数表（避免循环统计末尾有多少个 0）**

```c
static const uint8_t tz_100_lut[100] = {
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0,     /* 00 -> 2 个尾零 */
    1, 0, 0, 0, 0, 0, 0, 0, 0, 0,     /* 10 -> 1 个尾零 */
    ...
};
```

生成最短表示时需要知道尾部的零有多少个 —— 查表一次得到，不用循环。

**③ 十六进制字符表**

```c
static const char hex_char_lut[] = {
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
};
```

**④ 转义字符表（256 项，一次查表完成"是否转义 + 转义成什么"）**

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

这张表的返回值**一箭双雕**：

* 返回 `0` → 不需要转义
* 返回非 0 → 需要转义，且**返回值就是转义后的那个字符**（`98`='b'、`116`='t'、`110`='n'、`118`='v'、`102`='f'、`114`='r'）

于是一次查表同时完成了"判断"和"查映射"两件事，且**完全没有分支**。

> 非 UTF16 构建下 0 字节对应的表项是 `48`（`'0'`），内嵌 0 字符因此打印成 `\0`；UTF16 构建下 0~0x1f 全部返回 `1`（`ESCAPE_UTF16_VAL`），走 `\u00XX` 六字节路径。解析侧由 `JSON_PARSE_NUL_ESCAPE` 决定是否接受 `\0`，见 [5.5 解析配置](#55-解析配置)。
>
> 这张表甚至把生成它的代码写在源码注释里，方便 `JSON_PRINT_UTF16_SUPPORT` 开关切换时重新生成。

**⑤ 为什么"小而精"很重要**

查找表的收益取决于它能不能待在 cache 里：

| 表大小 | 效果 |
|--------|------|
| ≤ L1（32~64 KB） | 极快，一次访问 1~4 周期 |
| > L3（数十 MB） | **可能比直接计算更慢** |

LJSON 的这些表加起来只有几百字节到几 KB，全部能装进 L1。这也是 `USING_SMALL_LUT` 开关存在的意义：**指令/数据 cache 紧张的场景，可以主动换用小表**（代码段小约 5 KB）。

**⑥ 访问加速的另一半：prev 接续查找与常量化 key**

`json_items` 是"预先建索引"这条路，LJSON 还提供了另一条**零额外内存**的路：`json_get_object_item` 的 `prev` 参数。把上一次找到的节点填回去，下一次查找从它后面接着走，字段顺序固定时平均只需 1~2 步，不必每轮从链表头重来；配合 `DEF_LJSON_STR` / `json_string_info_update` 把 key 的长度、`escaped` 与哈希**在编译期或循环外算好**，查找时连 `strlen` 和哈希计算都省了。

| 手段 | 额外内存 | 查找代价 | 适用 |
|------|:--------:|:--------:|------|
| `json_get_items` + 哈希二分 | 连续 `json_item_t[]` | O(logN) | 字段顺序不固定、按 key 反复查 |
| `prev` 接续查找 | **0** | 平均 1~2 步 | 字段顺序固定、只取一遍 |
| 常量化 key（`DEF_LJSON_STR`） | **0** | 免去 `strlen` / 哈希计算 | 两者都能叠加 |

RAW 侧对应的是 `rjson_get_items` / `rjson_search_object_item` / `rjson_string_hash_code`。完整的两种写法、可运行示例与选型表见 [4.7 消息解析的两种加速模式](#47-消息解析的两种加速模式)。


### 7.15 快速整除：把除法换成乘法


一般 CPU 的整数除法速度远远慢于整数乘法（x86 上 `div` 指令可能要 20~40 个周期，而乘法只要 3~5 个）。那么能否把 `N/D` 换成乘法形式 `((type)N * M) >> K` 呢？

**① 源码里的两个宏**

```c
#define FAST_DIV100(n)      (((n) * 5243) >> 19)                            /* 0 <= n < 10000 */
#define FAST_DIV10000(n)    ((uint32_t)(((uint64_t)(n) * 109951163) >> 40)) /* 0 <= n < 100000000 */
```

`n / 100` 变成 `n * 5243 >> 19`，`n / 10000` 变成 `n * 109951163 >> 40`。**一次乘法 + 一次移位**替代一次除法。

**② 实际应用：整数转字符串**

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
        uint32_t q = (uint32_t)(((uint64_t)n * 1441151881) >> 57);  /* ★ n / 100000000，无除法 */
        uint32_t r = n - q * 100000000;
        fill_t_8_digits(s, r, &tz);
        s += 8;
    }
}
```

**一次 64 位乘法 + 一次移位**完成 `/ 100000000`。

---

下面是完整的推导、求解脚本与常用除法表。

**实现原理**

**情况一：D 是 2 的整数次方**

```sh
pow(2,K) = D

K = log2(D)
M = 1
```

即 `N/D` 可以直接写成 `N >> log2(D)` 的形式。

**情况二：D 不是 2 的整数次方**

```sh
N/D = (N / pow(2,K)) * (pow(2,K) / D)
    = (N * (pow(2,K) / D)) / pow(2,K)
```

`pow(2,K) / D` 不一定能整除，我们需要加上一个 delta 值使之整除，delta 值一定小于 D 且大于等于 0。

> 反证：如果 delta 小于 0，当 N 刚好被 D 整除时，此时会减去 delta 带来的附加值，整除值就比真正的值小 1，所以 delta 不能小于 0。

```sh
N/D = (N / pow(2,K)) * ((pow(2,K) + delta) / D)
    = (N / D) * ((pow(2,K) + delta) / pow(2,K))

N/D = (N * M) >> K    ( M = (pow(2,K) + delta) / D )
N/D = (N / D) + ((N * delta) / (D * pow(2,K)))
```

`N / D` 的小数部分最大为 `(D - 1) / D`，要保证上述式子成立，则小数部分必须小于 1：

```sh
((D - 1) / D) + ((N * delta) / (D * pow(2,K))) < 1
((N * delta) / (D * pow(2,K))) < (1 / D)
(N * delta) / pow(2,K) < 1
log2(N) + log2(delta) - K < 0
K > log2(N) + log2(delta)
```

综上，得到如下限制条件：

* `K > log2(N)`
* `K <= log2(N) + log2(D - 1) + 1`  ：delta 的最大值为 `D - 1`
* `delta = D - (pow(2,K) % D)`
* `M = (pow(2,K) + delta) / D`
* `N * M < pow(2,bits)`              ：bits 为计算机最大能表示的整数（64 或 128）

**已知 N 的范围和 D 的值，K 的取值范围就可以算出来；从一个确定的 K 和 D 就可以得到 M。** 符合上述限制条件时，`N/D` 就可以换成乘法形式 `((type)N * M) >> K`。

这正是"**有限定义域**"的含义：只有在 N 的取值域已知的前提下，才能把除法安全地换成乘法。

**情况三：D 存在 2 的 S 次方的公因子**

上面的限制条件中 `N * M` 可能超出计算机最大能表示的整数。如果 D 存在 2 的 S 次方的公因子，`N * M` 就可以缩小 —— 即 `((type)N * M) >> K` 可写成 `((type)(N >> S) * M) >> K` 的形式，限制条件相应变为：

```sh
NS = N >> S
DS = D >> S
K > log2(NS)
K <= log2(NS) + log2(DS - 1) + 1
delta = DS - (pow(2,K) % DS)
M = (pow(2,K) + delta) / DS
NS * M < pow(2,bits)
```

如果 `((type)(N >> S) * M)` 还是超出计算机最大能表示的整数，此时只能分解 N 和 M 再相乘了。

**python 实现**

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

运行 `python3 fastdiv.py` 或 `python3 fastdiv.py <D> <maxN>`

**常用快速除法表**

**10 的幂次（maxN = 4294967295）**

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

**10 的幂次（maxN = 10 的幂次 − 1，即"位数刚好"的场景）**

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

**除数 10，按 maxN 逐级变化（可直接看出 K 与定义域的关系）**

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

**常用的小整数除数（maxN = 4294967295）**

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

**10 的幂次（maxN 比 D 大 10 倍，最常见的"取高位"场景）**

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


### 7.16 批量操作与可移植回退


**① 数字转字符串：按 4/8/16 位一组的批量填充**

```c
static inline void fill_t_4_digits(char *buffer, uint32_t num, int32_t *ptz)
{
    char *s = buffer;

    if (!num) {
        *ptz += 4;
        memset(s, '0', 4);
    } else {
        uint32_t q = FAST_DIV100(num);         /* 高两位 */
        uint32_t r = num - q * 100;            /* 低两位 */

        *ptz = r ? tz_100_lut[r] : tz_100_lut[q] + 2;
        memcpy(s,     &ch_100_lut[q<<1], 2);  /* 一次 memcpy 写 2 字节 */
        memcpy(s + 2, &ch_100_lut[r<<1], 2);  /* 再写 2 字节 */
    }
}
```

注意 `memcpy` 固定长度 2 —— 编译器会把它优化成**一条 2 字节的 store 指令**，比两次 `*s++ = ...` 更紧凑，也没有循环开销。

往上还有 `fill_t_8_digits`（8 位），以及变长版本 `fill_1_4_digits` / `fill_1_16_digits` / `fill_1_20_digits`。

**② 打印字符串：一次 memcpy 整段搬运**

```c
#define _PRINT_PTR_STRNCAT(str, slen) do {          \
    _PRINT_PTR_REALLOC((slen + 1));                 \
    memcpy(print_ptr->cur, str, slen);              \
    print_ptr->cur += slen;                         \
} while(0)
```

`memcpy` 会被编译器展开成最优的 `mov` 序列（甚至向量化），远快于逐字节 `while (*p) *d++ = *p++`。

**③ 格式化缩进：memset 一次填满**

```c
static inline int _print_addi_format(json_print_t *print_ptr, size_t depth, size_t addi_size)
{
    _PRINT_PTR_REALLOC((depth + 2 + addi_size));
    *print_ptr->cur++ = '\n';
    memset(print_ptr->cur, '\t', depth);      /* 一次 memset 写完所有缩进的 tab */
    print_ptr->cur += depth;
    return 0;
}
```

**④ 128 位乘法：有硬件指令就用，没有就退回纯 C**

```c
static inline u64x2_t u128_mul(uint64_t x, uint64_t y)
{
    u64x2_t ret;
#if defined(_MSC_VER)
    ret.lo = _umul128(x, y, &ret.hi);          /* MSVC 内建 */
#elif USING_U128_CALC
    const u128 p = (u128)x * (u128)y;          /* GCC/Clang 的 __int128 */
    ret.hi = (uint64_t)(p >> 64);
    ret.lo = (uint64_t)p;
#else
    /* 可移植回退：拆成 4 次 32×32 乘法 */
    const uint64_t M32 = 0XFFFFFFFF;
    const uint64_t a = x >> 32, b = x & M32;
    const uint64_t c = y >> 32, d = y & M32;
    ...
#endif
    return ret;
}
```

注意这个细节：LJSON 用编译器内建（不是 SIMD，只是整数指令），但**同时提供了纯 C 的回退实现**。这就是为什么它"不依赖 CPU 特性"却仍然很快 —— 有就用，没有就退化，行为完全一致。


### 7.17 分支预测、编译期配置与循环展开


**① `likely` / `unlikely`：把概率告诉编译器**

```c
#if defined(__GNUC__) || defined(__clang__)
#define likely(cond)                    __builtin_expect(!!(cond), 1)
#define unlikely(cond)                  __builtin_expect(!!(cond), 0)
#else
#define likely(cond)                    (cond)
#define unlikely(cond)                  (cond)
#endif
```

源码里到处可见，且**每一处都对应一个明确的概率判断**：

| 位置 | 写法 | 判断依据 |
|------|------|----------|
| 内存池分配 | `likely(剩余空间够)` | 绝大多数分配都能在当前块完成 |
| quick 路径 调用点 | `unlikely(_json_parse_string_quick(...) < 0)` | 绝大多数字符串能由快路径独立完成 |
| 打印字符串 | `likely(!info->escaped)` | 绝大多数字符串不含转义字符 |
| 跳过空白 | `likely(*str)` | 绝大多数位置不是字符串末尾 |
| 解析转义 | `unlikely(_is_special_char(c))` | 绝大多数字符不是特殊字符 |
| 文件读取 | `likely(offset + read_size <= readed)` | 绝大多数读取命中已缓冲的数据 |
| 打印扩容 | `unlikely(剩余空间 < nz)` | 绝大多数写入不需要扩容 |
| 链表追加 | `unlikely(json_list_empty(head))` | 只有第一个元素时为空表 |

编译器据此把**高概率路径放在 fall-through 上**，减少跳转与指令 cache 的浪费。

**② 手动循环展开：把 8 次判断压成 1 次边界判断**

字符串解析的核心循环：

```c
#if JSON_MANUAL_LOOP_UNFOLD
    const unsigned char *s = (const unsigned char *)str;
    while (1) {
        if (unlikely(_is_special_char(s[0]))) {         break; }
        if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
        ... /* 共 8 路独立索引 */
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

以及打印时的转义扫描：

```c
#if JSON_MANUAL_LOOP_UNFOLD
    for ( ; end - str >= 8; str += 8) {      /* 8 个一组，只做一次边界判断 */
        if (unlikely(_is_escape_char(str[0]))) {           goto next; }
        if (unlikely(_is_escape_char(str[1]))) { str += 1; goto next; }
        ... /* 共 8 路独立索引 */
    }
#endif
    for ( ; str < end; ++str) {              /* 收尾：处理剩余不足 8 个的部分 */
        if (unlikely(_is_escape_char(*str))) goto next;
    }
```

**收益**：循环控制（比较 + 跳转）从"每字符 1 次"降到"每 8 字符 1 次"，同时给编译器更大的指令调度空间。

**注意**：这个开关是**可配置的**，且 **gcc 与 MSVC 下均默认为 1**（可用 `-DJSON_MANUAL_LOOP_UNFOLD=0` 关闭）：

```c
#ifndef JSON_MANUAL_LOOP_UNFOLD
/* Enabling it improves performance on both gcc and MSVC */
#define JSON_MANUAL_LOOP_UNFOLD         1
#endif
```

源码注释直白地写着 "Enabling it improves performance on both gcc and MSVC"。早期版本曾在 MSVC 下默认置 0（当时实测展开反而变慢，7.1 的表格记下了这段痕迹），最新实测在两个编译器上展开均有提升，因此统一开启。**这就是工程态度：不迷信任何优化手段，用实测决定。**
LJSON 用 `#if` 而不是运行时 `if` 来处理配置，例如跳过空白：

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
#if JSON_PARSE_SKIP_COMMENT                 /* ★ 编译期决定：要么存在，要么彻底不存在 */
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

**这是 LJSON 敢"默认关闭 JSON5"的底气**：关闭时，注释相关的代码**根本不会被编译进二进制**，热路径上连一次判断都没有。开启时才付出代价。**配置是被编译进去的，不是被判断过去的。**

同样的手法还有：

| 宏 | 关闭时的效果 |
|----|--------------|
| `JSON_PARSE_SKIP_COMMENT` | 注释分支完全不生成代码 |
| `JSON_PARSE_SPECIAL_QUOTES` | 单引号/无引号键的分支完全不生成代码 |
| `JSON_PARSE_SPECIAL_CHAR` | 特殊字符检查完全不生成代码 |
| `JSON_ERROR_PRINT_ENABLE` | 所有 `JsonErr` 变成空语句 `do {} while(0)` |
| `JSON_PRINT_UTF16_SUPPORT` | `\u00XX` 转义路径与相关查表不生成代码，0 字符改走 `\0` 转义 |
| `JSON_PARSE_NUL_ESCAPE` | 不生成 `\0` 转义的还原分支，解析时按非法转义拒绝 |
| `JSON_MANUAL_LOOP_UNFOLD` | 不生成展开版本，只保留紧凑循环 |
| `JSON_SAX_APIS_SUPPORT` | SAX 相关代码整体不编译 |
| `USING_SMALL_LUT` | 换用小查找表，代码段小约 5 KB |


### 7.18 真流式：把 I/O 压进解析/打印流水线


**① 文件解析：固定窗口 + memmove 压缩**

```c
static int _get_file_parse_ptr(json_parse_t *parse_ptr, int read_offset, size_t read_size, char **sstr)
{
    offset = parse_ptr->offset + read_offset;
    size = (ssize_t)(parse_ptr->readed - offset);

    if (likely(offset + read_size <= parse_ptr->readed)) {
        *sstr = parse_ptr->str + offset;        /* ★ 快路径：数据在已读缓冲区里，直接给指针 */
    } else if (parse_ptr->read_size == 0) {
        ...                                      /* 文件读完 */
    } else {
        /* 慢路径：把未消费的数据挪到缓冲区开头，再读下一块 */
        size = (ssize_t)(parse_ptr->readed - parse_ptr->offset);
        if (size && parse_ptr->offset)
            memmove(parse_ptr->str, parse_ptr->str + parse_ptr->offset, size);
        parse_ptr->offset = 0;
        parse_ptr->readed = size;

        if (read_size > parse_ptr->size) {      /* 缓冲区不够大就扩容 */
            while (read_size > parse_ptr->size)
                parse_ptr->size += parse_ptr->read_size;
            ...
        }

        size = (ssize_t)(parse_ptr->size - parse_ptr->readed);
        if ((rsize = read(parse_ptr->fd, parse_ptr->str + parse_ptr->readed, size)) != size)
            parse_ptr->read_size = 0;           /* 文件读完 */
        parse_ptr->readed += rsize < 0 ? 0 : rsize;
        parse_ptr->str[parse_ptr->readed] = '\0';
        ...
    }
    return (int)size;
}
```

三个要点：

* **快路径占比极高**：只要所需数据已在缓冲区，就只是一次指针加法 —— `likely()` 明确告诉编译器这是常态。
* **缓冲区大小固定**（默认 `JSON_PARSE_READ_SIZE_DEF` = **8192**），与文件大小**无关** —— 这就是"常数级内存"的来源。
* **`memmove` 压缩**：只在缓冲区尾部不足时才把剩余数据挪到开头，通常挪动的字节数很小。

**② 打印到文件：缓冲满了就写一次**

```c
static int _print_file_ptr_realloc(json_print_t *print_ptr, size_t slen)
{
    size_t len = GET_BUF_USED_SIZE(print_ptr);

    if (len > 0) {
        if (unlikely(len != (size_t)write(print_ptr->fd, print_ptr->ptr, len))) {
            JsonErr("write failed!\n");
            return -1;
        }
        print_ptr->cur = print_ptr->ptr;        /* ★ 写完后缓冲区重置，继续复用 */
    }

    len = slen + 1;
    if (print_ptr->size < len) {                /* 只有当单条数据比整个缓冲区还大时才扩容 */
        while (print_ptr->size < len)
            print_ptr->size += print_ptr->plus_size;
        ...
    }
    return 0;
}
```

**这就是"真流式"与"伪流式"的分界**：

```
伪流式：解析完 → 打印成完整字符串 → 一次性 write
真流式：解析/生成一点 → 缓冲 → 缓冲满就 write → 继续（内存始终是常数）
```

所以 1 GB 的 JSON 也能用 KB 级内存完成格式化转换 —— 而实测（citm 1.7 GB）模式 7 的 "读+解析+格式化+写" 全流程耗时与经典 DOM 方案同量级，峰值内存却只是常数级。

> 这同时也把 **CPU 计算与磁盘 I/O 重叠**了起来：解析下一块数据时，上一块的写入已经在进行。


### 7.19 精度换效率：ldouble 的取舍


这是 LJSON 最具争议、也最能说明其工程哲学的一点。

**IEEE-754 的"正确"做法是什么？**

标准约定：浮点转字符串应该产生**能精确往返（round-trip）**的最短表示。为此需要 17 位十进制精度（某些情况 16 位够用），并且边界情况要按**偶数舍入**规则处理。

**LDOUBLE 的做法**

* 采用 **17 位十进制精度**
* 边界处理**追求最短表示**，而不是机械地做偶数舍入
* 结果是：**性能大幅提升，且与 `printf` 输出在精度范围内一致**


**换来的是什么？** 看当前实测（[6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测)，canada 215 MB）：

| 场景 | LJSON RAW 模式 8 | cJSON | 差距 |
|------|---------------:|------:|-----:|
| canada 格式化打印 | 102 ms | 5883 ms | **58 倍** |
| canada 压缩打印 | 74 ms | 5886 ms | **80 倍** |

canada.json 是浮点密集的地理数据；RAW 保存数字原文切片，打印时连转换都省了，而 cJSON 每个值都要走一次 `sprintf`。[6.5 数值转换性能](#65-数值转换性能) 的独立基准也显示：`ldouble` 相对 `snprintf` 在 Linux 快 **9.7~86.3 倍**、Windows 快 **16.0~392.5 倍**。


**为什么这是合理的取舍？**

* 绝大多数业务场景（日志、配置、接口报文）关心的是"读起来正确、体积够小"，而不是"第 17 位是否严格符合某种舍入约定"。
* 为此付出 20 倍的性能损失，是不划算的。
* **而且这个取舍是可逆的**：想要标准行为就 `-DJSON_DTOA_ALGORITHM=1`，一个编译开关的事。

同样的哲学也体现在 JSON 解析配置上：**默认关掉影响热路径的 JSON5 特性，需要的人自己打开。** 快的默认、可选的完整 —— 这是 LJSON 一贯的取舍方式。

> 唯一"没有为性能妥协"的地方是**数字解析**：LJSON 采用了更精确的数字处理，代价是 canada 解析的领先幅度从"数量级"收敛到 20%。**正确性优先于跑分，这条线 LJSON 守住了。**


> 唯一"没有为性能妥协"的地方是**数字解析**：可编辑 DOM 采用更精确的数字处理；RAW 则把数字原文保留到 tape，取值时由 `rjson_get_number_value` 走数值引擎解析。**正确性优先于跑分，这条线 LJSON 守住了。**

### 7.20 优化清单总表


| # | 优化手段 | 层次 | 源码位置（举例） | 消除的开销 |
|:--:|----------|:----:|------------------|------------|
| 1 | 8 种解析模式 × 5 种打印模式矩阵 | 框架 | `json_parse_common` 的 choice 分发 | 场景与路径不匹配的浪费 |
| 2 | 自研 ldouble 算法 | 算法 | `jnum.c` / `jnum_dtoa` | 慢速的 `sprintf` 浮点转换 |
| 3 | **冷热分离（函数指针一次分派）** | 微架构 | `_skip_blank_rapid` / `_json_parse_value_rapid` | 热路径上的"数据够不够"判断 |
| 4 | **两阶段解析（quick 路径 前置）** | 微架构 | `_json_parse_string_quick` | 转义处理对 i-cache 的污染 |
| 5 | **打印局部 `cur` + `SYNC` 宏** | 微架构 | `_json_print_value_format` | N 次内存读改写 |
| 6 | **多分配 64 字节** | 空间换时间 | `_PRINT_ALLOC_ADDI_SIZE` | 频繁 realloc 检查 |
| 7 | 32 字节紧凑对象 | 内存层次 | `json_object` | cache miss、内存占用 |
| 8 | 位域复用（类型塞进 ikey） | 微优化 | `json_strinfo_t` | 4 字节/节点 |
| 9 | union 共享值空间 | 内存层次 | `json_value_t` | 多类型的空间浪费 |
| 10 | 单向循环链表（head 指向尾） | 数据结构 | `json_list_add_tail` | 双向链表的 8 字节/节点；追加 O(1) |
| 11 | bump 内存池 | 减少分配 | `pjson_memory_alloc` | `malloc` 调用开销 |
| 12 | 三路内存管理器 | 内存层次 | `json_mem_t` | 对齐浪费 |
| 13 | 内存池刷新复用 | 减少分配 | `_json_mem_refresh` | 循环中的重复分配 |
| 14 | 栈上对象数组 | 减少分配 | `stack_array[JSON_ITEM_NUM_PLUS_DEF]` | 浅层 JSON 的堆分配 |
| 15 | 原地字符串复用 | 减少分配 | `_json_parse_string_reuse` | 每个字符串的 malloc + memcpy |
| 16 | 缓存字符串长度 | 空间换时间 | `info.len` | 打印时的 `strlen` |
| 17 | 缓存转义标记 | 空间换时间 | `info.escaped` | 打印时的转义扫描 |
| 18 | 缓存哈希 + 排序 | 空间换时间 | `json_item_t.hash` / `qsort` | 查找时的 O(N) 遍历与重复哈希 |
| 19 | 二分查找 | 数据结构 | `json_search_object_item` | O(N) → O(logN) |
| 20 | 二维查表（数字/十六进制/尾零） | 空间换时间 | `ch_100_lut` / `tz_100_lut` / `hex_char_lut` | 除法、取余、循环 |
| 21 | 转义字符表（256 项） | 空间换时间 | `char_escape_lut` | 多分支 switch |
| 22 | 快速整除（乘法 + 移位） | 微优化 | `FAST_DIV100` / `FAST_DIV10000` | 整数除法指令 |
| 23 | 批量 memcpy / memset | 微架构 | `_PRINT_PTR_STRNCAT` / `_print_addi_format` | 逐字节循环 |
| 24 | 硬件 128 位乘法（含 C 回退） | CPU | `u128_mul` | 64 位乘法的高位计算 |
| 25 | `likely` / `unlikely` | CPU | 全库 | 分支预测失败、指令布局 |
| 26 | 手动循环展开（可配置） | CPU | `JSON_MANUAL_LOOP_UNFOLD` | 循环控制开销 |
| 27 | 真流式分块读 | I/O | `_get_file_parse_ptr` | 峰值内存、一次性读入 |
| 28 | 真流式缓冲写 | I/O | `_print_file_ptr_realloc` | 峰值内存、一次性写出 |
| 29 | 打印缓冲几何增长 + 复用 | 减少分配 | `_print_str_ptr_realloc` | 频繁 realloc |
| 30 | 编译期配置开关 | 编译器 | `#if JSON_PARSE_xxx` | 运行期判断、死代码体积 |
| 31 | 内联与宏封装 | 编译器 | `static inline` / `INLINE_ATTR` | 函数调用开销 |
| 32 | 错误串哨兵 | 微优化 | `JSON_PARSE_ERROR_STR "Z"` | 指针为 NULL 的判断 |

> 这 32 项里，没有一项依赖 SIMD、没有一项依赖特定 CPU 指令、没有一项依赖第三方库。

补充 RAW 模式引入的几项（合并进上表一起看）：

| 优化手段 | 层次 | 源码位置 | 消除的开销 |
|----------|:----:|----------|------------|
| 坐标索引 tape（8 字节项、无 end 项） | 算法 | `rjson_object` / `_rjson_parse_value` | 指针追逐、节点分配、end 项 |
| 移位掩码宏取代位域、无端序依赖 | 编译器 | `RJSON_TYPE_GET` / `RJSON_SET2` | 位域 RMW、位序/ABI 歧义、打包写 |
| tape / mems / 打印缓冲复用 | 减少分配 | `rjson_parse_common` / `_rjson_object_block_realloc` | 循环中重复分配、页表与 TLB 抖动 |
| 栈上 uint32_t 下标数组 | 减少分配 | `uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF]` | 浅层 JSON 的堆分配、扩容刷新指针 |
| 局部变量与寄存器驻留 | 微架构 | `_rjson_parse_value` 的 `dom_ptr/dom_offset/str/count` | 结构体成员反复加载、内存 RMW |
| 空白与分隔符的概率分层 | 微架构 | `_skip_small_blank_rapid` / `next4` 的 `case ','` | 高概率短空白走长 run 扫描 |
| 独立索引展开（数据去关联） | 微架构 | `_is_special_char(s[0..7])`、`IS_BLANK(str[0..7])` | 串行依赖链、循环控制 |
| `prev` 接续查找 + 常量化 key | 数据结构 | `json_get_object_item` 的 `prev` / `DEF_LJSON_STR` | 每轮从链表头重走、`strlen` 与哈希重算 |
| `INLINE_ATTR` / `FALLTHROUGH_ATTR` | 编译器 | `_json_parse_string_quick` / `next4` 的 `case ','` | 函数边界开销、多余跳转 |
| 编译期配置（不存在的代码） | 编译器 | `JSON_MANUAL_LOOP_UNFOLD` / `JSON_PARSE_NUL_ESCAPE` / `JSON_PARSE_SKIP_COMMENT` 等 | 运行期开关判断、未用分支的 i-cache |
| 容器判空直接输出、unformat 一次性预留总容量 | 微架构 | `val_offset == dom_cnt` / `rjson_print_common` 的 `L0+E+4N+128` | 空容器压栈、每值容量检查 |
| 数字原文切片（`JSON_RNUM`） | 算法 | `rjson_get_number_value` 按需解析 | 解析期不需要的数值转换 |
| `NOINLINE_ATTR` 防止两条打印循环被归并 | 编译器 | `_rjson_print_format` / `_rjson_print_unformat` | 缩进分支污染压缩打印热路径（约 10% 吞吐） |

> 清单里没有一项依赖 SIMD、没有一项依赖特定 CPU 指令、没有一项依赖第三方库，也没有一项依赖位序或端序。
> **这就是"纯 C 也能很快"的答案：性能来自设计与取舍，不来自指令集。**

---

## 8. 横向对比：LJSON vs yyjson / RapidJSON / cJSON

> 说明：本章的**架构性描述**与各库的公开实现对应；**性能数字**全部来自 [6. 性能测试](#6-性能测试) 的实测输出，不做推测。
> 凡是没有实测支撑的项，一律标注为"—"或说明"无实测数据"。

### 8.1 一图看懂

| 维度 | **LJSON** | yyjson | RapidJSON | cJSON |
|------|-----------|--------|-----------|-------|
| 语言 | **C99 / C11** | C99 | **C++（模板，header-only）** | C89/C99 |
| 第三方依赖 | **0** | 0 | 0 | 0 |
| 需要 C++ 编译器 | **否** | 否 | **是** | 否 |
| CPU 特性依赖（SIMD 等） | **无** | 无 | 可选（编译期开关） | 无 |
| DOM 节点大小 | **32 B（可编辑）/ 8 B（RAW）** | 16 B（只读）/ 24 B 量级（可编辑） | 较大 | 大 |
| 解析模式数量 | **8** | 2（只读 / 原地只读） | DOM / SAX | 1 |
| 打印模式数量 | **5** | 1（全缓冲） | DOM / SAX → 字符串或文件 | 1 |
| 真流式（边读边解析） | **✅** | ❌ 不支持 | ❌（需自行喂数据） | ❌ 不支持 |
| 真流式打印（边打边写） | **✅** | ❌ | ✅（`FileWriteStream`） | ❌ |
| 复用模式可编辑 | **✅ 原生可编辑；RAW 半可编辑** | ❌ 只读，需转换（内存翻倍） | ✅（in-situ 受限） | — |
| 内存池 / 块分配 | **✅** | ✅（约 12× 输入预留） | ✅（可插拔分配器） | ❌ 每节点 malloc |
| 零堆分配循环 | **✅** | 部分 | ❌ | ❌ |
| 字符串尾 | 标准 C 字符串；RAW 为字符序列坐标 | in-situ 非标准（尾 4 个 `\0`） | 标准 | 标准 |
| 键与值存储 | 一起存储 | 分开存储 | 一起 | 一起 |
| 访问加速 | **`json_items` / `rjson_items`：数组 O(1)、对象 O(logN)** | 未知 | 成员查找 O(N) | O(N) |
| 扩展类型 | **长整数 / 十六进制 / 二进制 / JSON5** | 部分 | 部分 | 无 |
| JSON5 | **支持（默认关闭，可开启）** | 部分 | ❌ | ❌ |
| 代码规模与可读性 | **结构清晰、双语注释** | 约 2 万行，宏密集 | 较大（模板） | 小 |

### 8.2 vs cJSON

**架构差异**

cJSON 是最经典的 C 语言 JSON 库，设计目标是可读性与易用性，性能不是它的重点：

* 每个节点一次 `malloc`，字符串一律复制一份
* 没有内存池、没有原地复用、没有流式接口
* 双向链表管理子节点（删除 O(1)，但每节点多 8 字节）

LJSON 的接口**刻意参考了 cJSON**（`json_get_object_item` / `json_get_array_item` / `json_create_xxx` 等命名与语义高度一致），迁移成本很低。

**实测差距**（[6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测)，单位 ms，RAW 模式 8 vs cJSON）

| 数据集 | 解析 | 格式化打印 | 压缩打印 |
|--------|-----:|-----------:|---------:|
| `1000xtwitter.json`（602 MB） | 190 vs **1464** | 202 vs **985** | 150 vs **909** |
| `1000xcitm_catalog.json`（1647 MB） | 456 vs **3324** | 419 vs **1598** | 277 vs **1428** |
| `100xcanada.json`（215 MB） | 102 vs **1851** | 102 vs **5883** | 74 vs **5886** |

* 解析快 **7.3~18 倍**
* 打印快 **3.8~80 倍**，其中**浮点密集的 canada 差距最大** —— 自研 ldouble 与 RAW 数字原文切片的共同收益

**什么时候仍然选 cJSON**：项目已经深度绑定 cJSON、JSON 很小很稀疏、或者更看重"代码行数极少、人人都能读懂"。

### 8.3 vs RapidJSON

**架构差异**

* RapidJSON 是 **C++ 模板实现**的 header-only 库，**必须用 C++ 编译器**；LJSON 是纯 C，可以进 C 工程、可以交叉编译到没有 C++ 运行时的环境。
* RapidJSON 提供 DOM 与 SAX 两种风格，功能完整；LJSON 提供 8 种解析模式 × 5 种打印模式，并额外提供**真流式文件处理**与**零堆分配**能力。
* 模板带来的代价是编译产物较大、编译较慢；LJSON 是两个 `.c` 文件，编译极快。

**实测差距**（[6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测)，RAW vs RapidJSON，单位 ms）

| 数据集 | 解析 | 格式化打印 | 压缩打印 |
|--------|-----:|-----------:|---------:|
| `1000xtwitter.json`（602 MB） | 190 vs **834** | 202 vs **707** | 150 vs **612** |
| `1000xcitm_catalog.json`（1647 MB） | 456 vs **1373** | 419 vs **1050** | 277 vs **666** |
| `100xcanada.json`（215 MB） | 102 vs **330** | 102 vs **742** | 74 vs **590** |

* 解析快 **3.0~4.4 倍**
* 打印快 **2.4~8.0 倍**

**什么时候仍然选 RapidJSON**：工程已经是 C++、需要 Schema 校验或完整的 UTF-16/32 转码体系、或者更信任它的长期社区生态。

### 8.4 vs yyjson

**核心结论**

> **RAW 模式让 LJSON 在 yyjson 最强的 `insitu_pool` 路径上完成反超，而且节点只有它的一半大、内存池只有它的几十分之一。**
> 首次提交时间：LJSON **2019.10**，yyjson **2020.10**。

yyjson 在只读路径上做了四项激进优化（架构上约等于"LJSON 的 DOM 复用模式 + 激进只读优化"）：

1. **非标准字符串尾部**：用 `\0\0\0\0`（4 个）替代标准 C 字符串尾部，减少边界判断
2. **宏展开循环**：大量使用宏手动展开解析循环，压榨指令流水
3. **预分配冗余内存**：一次性分配大块内存（约 12 倍输入）存储对象结构，避免频繁 realloc
4. **只读不可编辑**：解析后的结构不可修改（因此 val 可以做到 16 字节）

这些手段让 yyjson 在**只读**场景下表现惊艳，也划出了它的适用边界；当前实测胜负关系见下表。

**实测胜负关系**（[6.2.1 超大文件一次性解析打印实测](#621-超大文件一次性解析打印实测) / [6.2.2 文件重复解析打印实测](#622-文件重复解析打印实测)，速度越大越好）

| 口径 | LJSON RAW | yyjson `insitu_pool` | 结果 |
|------|----------:|---------------------:|------|
| 解析 `1000xtwitter.json`（大文件） | 3.096 | 2.064 | **LJSON +50%** |
| 解析 `100xcanada.json`（大文件，浮点密集） | 2.055 | 1.053 | **LJSON +95%** |
| 解析 `1000xcitm_catalog.json`（大文件 1647 MB） | 3.528 | 池分配失败 | **LJSON 完成，yyjson 缺测** |
| 解析 `twitter.json` / `citm_catalog.json` / `canada.json`（1000 次重复） | 3.717 / 4.458 / 2.511 | 3.584 / 3.797 / 1.311 | **+4% / +17% / +92%** |
| 格式化打印 `1000xtwitter.json` / `1000xcitm_catalog.json` / `100xcanada.json`（大文件） | 2.912 / 3.839 / 2.055 | 2.086 / 2.599* / 0.586 | **全面领先**，canada 3.5 倍 |
| 压缩打印 `twitter.json` / `canada.json`（重复） | 7.962 / 4.784 | 5.758 / 1.129 | **+38% / 4.2 倍** |
| 压缩打印 `citm_catalog.json`（重复） | 9.565 | 10.02 | yyjson 快约 4%（**唯一落后项**） |
| 可编辑口径解析 `twitter.json`（重复） | 2.81（模式3） | 1.387（`mut:insitu_pool`） | **LJSON 2.03 倍** |
| 可编辑口径 format / unformat（`twitter.json`） | 4.786 / 6.504 | 3.622 / 4.835 | **LJSON 全面更快** |

\* `1000xcitm_catalog.json` 上 yyjson 池模式失败，用其可用的最快只读模式 2.599 GB/s 作参照，RAW 仍快 48%。

**为什么会是这样的结果？**

* **RAW 解析为什么能反超**：tape 项只有 8 字节且连续、容器不需要 end 项、字符串与数字只记 `(offset, value)` 不做拷贝与数值转换、打印时转义后序列直接 `memcpy`。yyjson 的 16 字节 val + `repeat16` 批量扫描虽然优秀，但还要维护 INSITU 改写与 12× 预留池。
* **浮点密集差距最大**：canada 的每个值都是地理坐标，RAW 保存数字原文、打印原式复制，完全绕开 dtoa；yyjson 需要把每个数值转成字符串。
* **可编辑模式 LJSON 为什么领先**：yyjson 的 `mut` 需要额外 `yyjson_doc_mut_copy` 深拷贝一份，内存翻倍；LJSON 复用模式原生可编辑，RAW 则是半可编辑（改值不动层级）。
* **`1000xcitm_catalog.json` 上 yyjson 池为什么失败**：`yyjson_read_max_memory_usage` 按约 12 倍输入预估，1.7 GB 文件要 20 GB 级预留，`malloc pool` 直接失败；LJSON 的 tape 与真流式模式的内存与文件大小解耦。
* **唯一落后项**：citm 的压缩打印（1000 次重复）仅慢约 4%，这份数据以长字符串与整数为主、缩进极密，yyjson 的只读 copy 路径在这种纯拷贝形态上仍有微弱优势；同一数据的大文件口径下，RAW 压缩打印 5.807 GB/s 对最快的 INSITU 只读 5.566 GB/s 已反超约 4%。
* **yyjson 只读模式为什么在某些形态上仍有优势？** 来自四个因素：模式单一、激进资源使用（预分配冗余内存）、非标准特性（尾后 4 个 `\0`、非对齐访问）、宏循环展开；而 LJSON 支持标准 C 字符串，遇到标准字符串时不需要"先复制一份并在尾部补 4 个 0"再解析。

**架构能力差异（这是选型的关键）**

| 能力 | LJSON | yyjson |
|------|:------:|:------:|
| 真流式解析（GB 级文件常数内存） | **✅** | ❌ |
| 真流式打印 | **✅** | ❌ |
| 复用模式可编辑（无需转换） | **✅** | ❌ |
| 标准 C 字符串 / 只读字符序列 | **✅** | ❌（尾 4 个 `\0`、INSITU 改写输入） |
| 大文件解析内存占用 | tape 与文件大小解耦，可常数级 | 约 12 倍输入预留 |
| 节点大小 | **8 B（RAW）/ 32 B（可编辑）** | 16 B |
| 代码可读性 | 高（结构清晰、双语注释） | 低（约 2 万行，宏密集） |

**一句话总结**

> **yyjson 是一把锋利的手术刀**（专注只读解析的极限性能）；
> **LJSON 是一套完整的工具箱，而且工具箱里最锋利的那一把已经更快**（RAW 模式）。
>
> 如果你要"只读、纯内存、追求极限解析速度"，现在 RAW 同样值得先试；
> 如果你需要**消息处理、流式、可编辑、大文件低内存、可维护**，LJSON 几乎没有对手。

### 8.5 决策树：我该选哪个

```
你的 JSON 处理需求是什么？
│
├─ 数据在内存里，只解析一次，只读，追求极限速度
│     └─ ★ LJSON 模式8（RAW，实测全面快过 yyjson insitu_pool）
│
├─ 数据在内存里，要改值但不改结构
│     └─ ★ LJSON 模式8 半可编辑接口（rjson_set_xxx_value）
│
├─ 数据在内存里，要增删改节点
│     └─ ★ LJSON 模式3（可编辑复用，实测 twitter 上比 yyjson 可编辑模式快 2 倍）
│
├─ 高频消息收发，循环解析/打印
│     └─ ★ LJSON 模式8 + RAW 打印 + 零堆分配（见 [4.2 首选方案：零堆内存分配模式](#42-首选方案零堆内存分配模式)）
│
├─ 文件很大（百 MB ~ GB 级）
│     ├─ 需要 DOM 树        → LJSON 模式5（边读边解析 + 内存池）
│     └─ 不需要 DOM 树      → ★ LJSON 模式7（常数级内存全流程）
│
├─ 要生成很大的 JSON 文件
│     └─ ★ LJSON SAX → 文件（边生成边写）
│
├─ 工程是纯 C / 无 C++ 运行时 / 交叉编译 / 嵌入式 RTOS
│     └─ ★ LJSON（纯 C99，零依赖，无 SIMD 要求）
│
└─ 需要 JSON5 / 长整数 / 十六进制 / 二进制扩展
      └─ ★ LJSON（原生支持）
```

---

## 9. 常见问题（FAQ）

**Q1：JSON5 默认支持吗？**
不默认。默认配置是**速度优先**，位于解析热路径的两条 JSON5 特性（注释 `JSON_PARSE_SKIP_COMMENT`、单引号/无引号键 `JSON_PARSE_SPECIAL_QUOTES`）默认为 **0**。需要时在 `json.c` 中置 1 重新编译。注意开启后解析速度会下降。所有配置对 DOM / SAX / RAW 同时生效。

**Q2：解析和打印分别该用哪个模式？**
解析追求极限用**模式 8（RAW 坐标索引 DOM）**，要改树结构用**模式 3（复用模式）**；打印时数据本来就在业务结构里用 **SAX 直打**，已有 RAW tape 用 `rjson_print_format` / `rjson_print_unformat`。详见 [3.3 选型建议](#33-选型建议)。

**Q3：为什么我的程序里 LJSON 没有 README 上那么快？**
先确认四件事：① 是否用了 `-O2`；② 是否开了影响速度的 JSON5 开关（注释、特殊引号）；③ 是否选对了模式（模式 1 最慢，RAW 最快）；④ 是否复用了 `rjson_dom_t` / `json_print_ptr_t`。另外请核对计时口径 —— README 中模式 4/5/7 的耗时会包含文件读写。

**Q4：内存池模式下能删除单个节点吗？**
不能。内存块只能统一申请、统一释放。需要单独释放请改用模式 1（经典 malloc）。

**Q5：复用模式把我的原始 buffer 改了，怎么办？**
这是设计使然（零拷贝的代价）。如果不能接受，改用模式 2（`json_fast_parse_str`）复制一份，或者用**模式 8（RAW）** —— 它完全不修改原始字符序列。

**Q6：v3 能直接升级到 v5 吗？**
不能。v5.0.0 起 64 位系统上可编辑对象从 40 字节压到 32 字节，与 v3.x.x **不兼容**，升级时需一并更新调用代码。

**Q7：能只用数值引擎吗？**
能。只编译 `jnum.c`，只包含 `jnum.h` 即可，不依赖 `json.h`。

**Q8：`ldouble` 的输出和 `printf` 一样吗？**
在精度范围内一致，且始终输出最短精确表示。若需要严格的标准库行为，用 `-DJSON_DTOA_ALGORITHM=1` 切到 `sprintf`。

**Q9：支持 Windows 吗？**
支持。用 Visual Studio 2022 打开 `MSC\ljson\ljson.sln`；MinGW 也可编译。MSVC 下库会自动关闭**数值引擎**的手工展开（`JNUM_MANUAL_LOOP_UNFOLD=0`）并把 `jnum_atoi` 等改为非 inline，因为实测那样更快；`json.c` 的 `JSON_MANUAL_LOOP_UNFOLD` 则在 gcc 与 MSVC 下都默认开启（见 [7.17](#717-分支预测-编译期配置与循环展开)）。

**Q10：可以处理多大的文件？**
理论上没有上限。SAX 文件流模式（模式 7）的内存占用是**常数级**；RAW 的 tape 与文件大小解耦，1.7 GB 的 citm_catalog 上 LJSON 全部模式正常完成，而 yyjson 内存池模式因预留过大而分配失败。

**Q11：为什么不用 SIMD？**
因为一旦依赖 SIMD，就要为每种架构写一套代码、运行时还要做 CPU 特性探测，可移植性和维护性都会下降。LJSON 的选择是：**把性能建立在算法与数据结构上，让它对所有架构都一样快** —— RAW 模式的性能也证明了这条路走得通。

**Q12：解析固定格式的消息时，怎么再快一点？**
用 [4.7 消息解析的两种加速模式](#47-消息解析的两种加速模式)：① 遇到数组或大对象先 `json_get_items` / `rjson_get_items` 抽成连续数组，下标 O(1)、按 key 二分 O(logN)；② 字段顺序固定时把上一次的节点填进 `prev`，接续查找。两者可以叠加。

**Q13：零堆内存分配模式的完整代码在哪？**
在 [4.2 首选方案：零堆内存分配模式](#42-首选方案零堆内存分配模式)：首选 RAW 零堆模式，次选 reuse 零堆模式，两套示例都在。

**Q14：RAW 模式能改数据吗？**
能**改值**，不能改容器值或增删节点。用 `rjson_set_string_value` / `rjson_set_binary_value` / `rjson_set_number_value` / `rjson_set_key`，新值以转义后字符串追加到 `mems[1]`；需要完整的可编辑树时用 `rjson_to_mutdom` 转换，或直接用模式 1/2/3。示例见 [4.9 RAW 半可编辑接口](#49-raw-半可编辑接口)。

**Q15：RAW 接口的字符串是转义前还是转义后？**
除 `rjson_set_tape_string` 的参数是转义前字符串外，**所有字符串参数与结果都是转义后的字符序列**。`mems[0]` 中的原始字符序列可能没有尾 0，`mems[1]` 中每个编辑字符串都以空字符结尾；需要扫描到末尾的接口要求参数带尾 0，其余按 `info.len` 明确长度（例如 `printf("%.*s", (int)jstr.info.len, jstr.str)`）。

**Q16：二进制扩展类型 `<len:data>` 是标准 JSON 吗？**
不是，它是 LJSON 的**扩展**。用于需要在一个 JSON 值里携带裸二进制数据的场景，标准 JSON 解析器无法识别，只在 LJSON 生态内互通时使用。

---

## 10. 参考与许可

**参考代码**

* 参考了 [cJSON](https://github.com/DaveGamble/cJSON) 的实现，其中 `utf16_literal_to_utf8` 函数完全来自 cJSON

**对比测试对象**

* [cJSON](https://github.com/DaveGamble/cJSON)
* [RapidJSON](https://github.com/Tencent/rapidjson)
* [yyjson](https://github.com/ibireme/yyjson)
* [nativejson-benchmark](https://github.com/miloyip/nativejson-benchmark)（测试样本来源）

对比测试程序位于本仓库 [benchmark](./benchmark) 文件夹：`json_test.sh`（完整模式对照）、`yyjson_test.c`、`rapidjson_test.c`、`cjson_test.c`、`strdup_test.c` 与 `benchmark.sh`（数值引擎基准）。

**构建系统**

* [IMAKE / CBuild-ng](https://github.com/lengjingzju/cbuild-ng)（可选，用于 `make` 与交叉编译安装）

**许可证**

* **MIT**（见源码头部的 `SPDX-License-Identifier: MIT`）

**联系方式**

* Phone: +86 18368887550
* wx/qq: 1083936981
* Email: lengjingzju@163.com 3090101217@zju.edu.cn
