# 15-213/18-213，2012 年秋季学期
# Cache Lab：理解高速缓存存储器（Understanding Cache Memories）

- **布置时间**：2012 年 10 月 2 日（星期二）
- **截止时间**：2012 年 10 月 11 日（星期四）23:59
- **最晚提交时间**：2012 年 10 月 14 日（星期日）23:59

---

## 1 后勤须知（Logistics）

这是一个个人项目。你必须在 64 位 x86-64 机器上运行本实验。

> **特定站点说明（SITE-SPECIFIC）**：在此处插入其他后勤说明，例如如何寻求帮助。

---

## 2 概述（Overview）

本实验将帮助你理解高速缓存存储器（cache memories）对 C 程序性能的影响。

本实验由两部分组成。在第一部分中，你将编写一个小型 C 程序（约 200–300 行）来模拟高速缓存存储器的行为。在第二部分中，你将优化一个小型矩阵转置函数，目标是尽可能减少高速缓存不命中（cache miss）的次数。

---

## 3 下载实验材料（Downloading the assignment）

> **特定站点说明（SITE-SPECIFIC）**：在此处插入一段说明，解释教师如何向学生分发 `cachelab-handout.tar` 文件。

首先将 `cachelab-handout.tar` 复制到你计划用于开展工作的受保护 Linux 目录中。然后执行命令：

```bash
linux> tar xvf cachelab-handout.tar
```

这会创建一个名为 `cachelab-handout` 的目录，其中包含若干文件。你将修改其中的两个文件：`csim.c` 和 `trans.c`。要编译这些文件，请输入：

```bash
linux> make clean
linux> make
```

> **警告（WARNING）**：不要让 Windows 的 WinZip 程序打开你的 `.tar` 文件（许多浏览器默认会自动执行此操作）。相反，请将文件保存到你的 Linux 目录中，并使用 Linux 的 `tar` 程序解压文件。一般来说，在本课程中你**绝不应**使用 Linux 以外的任何平台来修改你的文件。这样做可能会导致数据（以及重要成果！）丢失。

---

## 4 实验说明（Description）

本实验分为两部分。在 Part A 中，你将实现一个高速缓存模拟器；在 Part B 中，你将编写一个针对高速缓存性能进行优化的矩阵转置函数。

### 4.1 参考跟踪文件（Reference Trace Files）

实验分发目录中的 `traces` 子目录包含一组**参考跟踪文件**（reference trace files），我们将使用它们来评估你在 Part A 中编写的高速缓存模拟器的正确性。这些跟踪文件是由一个名为 `valgrind` 的 Linux 程序生成的。例如，在命令行输入：

```bash
linux> valgrind --log-fd=1 --tool=lackey -v --trace-mem=yes ls -l
```

会运行可执行程序 `"ls -l"`，按发生顺序捕获其每一次内存访问的跟踪记录，并将它们打印到标准输出（`stdout`）。

Valgrind 内存跟踪文件的格式如下所示：

```text
I 0400d7d4,8
 M 0421c7f0,4
 L 04f6b868,8
 S 7ff0005c8,8
```

每一行表示一次或两次内存访问。每行的格式为：

```text
[space]operation address,size
```

`operation` 字段表示内存访问的类型：`"I"` 表示指令加载（instruction load），`"L"` 表示数据加载（data load），`"S"` 表示数据存储（data store），`"M"` 表示数据修改（data modify，即一次数据加载后紧跟一次数据存储）。每个 `"I"` 前面**绝不会**有空格；而每个 `"M"`、`"L"` 和 `"S"` 前面**总是**有一个空格。`address` 字段指定了一个 64 位十六进制内存地址。`size` 字段指定了该操作访问的字节数。

### 4.2 Part A：编写高速缓存模拟器（Writing a Cache Simulator）

在 Part A 中，你将在 `csim.c` 中编写一个高速缓存模拟器，它以 valgrind 内存跟踪文件作为输入，模拟高速缓存存储器在该跟踪序列上的命中/不命中行为，并输出总的命中（hits）、不命中（misses）和驱逐（evictions）次数。

我们为你提供了一个**参考高速缓存模拟器**的可执行二进制文件 `csim-ref`，它可以在 valgrind 跟踪文件上模拟任意大小和相联度（associativity）的高速缓存行为。在选择要驱逐的高速缓存行（cache line）时，它使用 LRU（least-recently used，最近最少使用）替换策略。

参考模拟器接受以下命令行参数：

```text
Usage: ./csim-ref [-hv] -s <s> -E <E> -b <b> -t <tracefile>
```

- `-h`：可选的帮助标志，用于打印用法信息
- `-v`：可选的详细输出（verbose）标志，用于显示跟踪信息
- `-s <s>`：组索引位数（Number of set index bits，$S = 2^s$ 为组数）
- `-E <E>`：相联度（Associativity，每组的高速缓存行数）
- `-b <b>`：块偏移位数（Number of block bits，$B = 2^b$ 为块大小）
- `-t <tracefile>`：要重放的 valgrind 跟踪文件名

这些命令行参数基于 CS:APP2e 教材第 597 页中的符号约定（$s$、$E$ 和 $b$）。例如：

```bash
linux> ./csim-ref -s 4 -E 1 -b 4 -t traces/yi.trace
hits:4 misses:5 evictions:3
```

相同示例在详细输出模式（verbose mode）下的输出如下：

```bash
linux> ./csim-ref -v -s 4 -E 1 -b 4 -t traces/yi.trace
L 10,1 miss
M 20,1 miss hit
L 22,1 hit
S 18,1 hit
L 110,1 miss eviction
L 210,1 miss eviction
M 12,1 miss eviction hit
hits:4 misses:5 evictions:3
```

你在 Part A 中的任务是填写 `csim.c` 文件，使其接受相同的命令行参数并产生与参考模拟器完全一致的输出。请注意，该文件目前几乎完全是空的，你需要从头开始编写。

#### Part A 编程规则（Programming Rules for Part A）

- 在 `csim.c` 的文件头部注释中写明你的姓名（name）和登录 ID（loginID）。
- 你的 `csim.c` 文件必须编译时没有任何警告（warnings），才能获得分数。
- 你的模拟器必须对任意的 $s$、$E$ 和 $b$ 都能正确工作。这意味着你需要使用 `malloc` 函数为模拟器的数据结构动态分配存储空间。可输入 `"man malloc"` 查看该函数的相关信息。
- 在本实验中，我们只关心数据高速缓存的性能，因此你的模拟器应忽略所有指令高速缓存访问（以 `"I"` 开头的行）。请记住，`valgrind` 总是将 `"I"` 放在第一列（前面没有空格），而将 `"M"`、`"L"` 和 `"S"` 放在第二列（前面有一个空格）。这有助于你解析跟踪文件。
- 要获得 Part A 的分数，你必须在 `main` 函数的末尾调用 `printSummary` 函数，并传入总的命中、不命中和驱逐次数：

  ```c
  printSummary(hit_count, miss_count, eviction_count);
  ```

- 在本实验中，你可以假设所有内存访问都是正确对齐的，因此单次内存访问绝不会跨越块边界。基于这一假设，你可以忽略 valgrind 跟踪文件中的请求大小（request sizes）。

### 4.3 Part B：优化矩阵转置（Optimizing Matrix Transpose）

在 Part B 中，你将在 `trans.c` 中编写一个转置函数，使其产生的高速缓存不命中次数尽可能少。

设 $A$ 为一个矩阵，$A_{ij}$ 表示第 $i$ 行第 $j$ 列的元素。$A$ 的转置记为 $A^T$，是一个满足 $A_{ij} = A^T_{ji}$ 的矩阵。

为了帮助你入门，我们在 `trans.c` 中提供了一个示例转置函数，它计算 $N \times M$ 矩阵 $A$ 的转置并将结果存入 $M \times N$ 矩阵 $B$ 中：

```c
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
```

这个示例转置函数是正确的，但它效率较低，因为其访问模式会导致相对较多的高速缓存不命中。

你在 Part B 中的任务是编写一个类似的函数，名为 `transpose_submit`，使其在不同大小的矩阵上最小化高速缓存不命中次数：

```c
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N]);
```

**不要更改** `transpose_submit` 函数的描述字符串（`"Transpose submission"`）。自动评测程序会搜索该字符串，以确定将哪一个转置函数作为评分提交。

#### Part B 编程规则（Programming Rules for Part B）

- 在 `trans.c` 的文件头部注释中写明你的姓名（name）和登录 ID（loginID）。
- 你的 `trans.c` 代码必须编译时没有任何警告（warnings），才能获得分数。
- 每个转置函数中最多允许定义 12 个 `int` 类型的局部变量。[^1]
- 不允许通过使用任何 `long` 类型变量，或使用任何位技巧在单个变量中存储多个值，来规避上一条规则。
- 你的转置函数不得使用递归。
- 如果你选择使用辅助函数（helper functions），那么在任何时刻，你的辅助函数与顶层转置函数之间在栈上的局部变量总数不得超过 12 个。例如，如果你的转置函数声明了 8 个变量，然后它调用了一个使用 4 个变量的函数，而该函数又调用了另一个使用 2 个变量的函数，那么此时栈上共有 14 个变量，你就违反了该规则。
- 你的转置函数不得修改数组 `A`。不过，你可以对数组 `B` 的内容做任何操作。
- **严禁**在代码中定义任何数组，或使用任何形式的 `malloc`。

[^1]: 做出这一限制的原因是，我们的测试代码无法统计对栈的访存引用。我们希望你限制对栈的访问，将注意力集中在源数组和目标数组的访问模式上。

---

## 5 评分标准（Evaluation）

本节说明将如何评估你的工作成果。本实验满分为 60 分：

- **Part A**：27 分
- **Part B**：26 分
- **代码风格（Style）**：7 分

### 5.1 Part A 评分标准（Evaluation for Part A）

对于 Part A，我们将使用不同的高速缓存参数和跟踪文件运行你的高速缓存模拟器。共有 8 个测试用例，除最后一个测试用例占 6 分外，其余每个均占 3 分：

```bash
linux> ./csim -s 1 -E 1 -b 1 -t traces/yi2.trace
linux> ./csim -s 4 -E 2 -b 4 -t traces/yi.trace
linux> ./csim -s 2 -E 1 -b 4 -t traces/dave.trace
linux> ./csim -s 2 -E 1 -b 3 -t traces/trans.trace
linux> ./csim -s 2 -E 2 -b 3 -t traces/trans.trace
linux> ./csim -s 2 -E 4 -b 3 -t traces/trans.trace
linux> ./csim -s 5 -E 1 -b 5 -t traces/trans.trace
linux> ./csim -s 5 -E 1 -b 5 -t traces/long.trace
```

你可以使用参考模拟器 `csim-ref` 来获取上述每个测试用例的正确答案。在调试期间，请使用 `-v` 选项查看每一次命中和不命中的详细记录。

对于每个测试用例，输出正确的高速缓存命中、不命中和驱逐次数将获得该用例的满分。你报告的命中次数、不命中次数和驱逐次数各自占该用例分值的 1/3。也就是说，如果某个测试用例占 3 分，而你的模拟器输出的命中次数和不命中次数正确，但报告的驱逐次数错误，那么你将得到 2 分。

### 5.2 Part B 评分标准（Evaluation for Part B）

对于 Part B，我们将在三种不同大小的输出矩阵上评估你的 `transpose_submit` 函数的正确性和性能：

- $32 \times 32$（$M = 32, N = 32$）
- $64 \times 64$（$M = 64, N = 64$）
- $61 \times 67$（$M = 61, N = 67$）

#### 5.2.1 性能评分（26 分）（Performance）

对于每一种矩阵大小，你的 `transpose_submit` 函数的性能评测方式如下：先使用 `valgrind` 提取你的函数的地址访问跟踪序列，然后使用参考模拟器在参数为 $(s = 5, E = 1, b = 5)$ 的高速缓存上重放该跟踪序列。

每种矩阵大小的性能得分会随着不命中次数 $m$ 线性变化，直至达到相应阈值：

- $32 \times 32$：若 $m < 300$ 得 8 分；若 $m > 600$ 得 0 分
- $64 \times 64$：若 $m < 1,300$ 得 8 分；若 $m > 2,000$ 得 0 分
- $61 \times 67$：若 $m < 2,000$ 得 10 分；若 $m > 3,000$ 得 0 分

只有当你的代码在某一种尺寸上保证结果正确时，才能获得该尺寸的性能分数。你的代码只需在这三种尺寸上正确即可，并且可以专门针对这三种尺寸进行优化。特别地，你的函数完全可以显式检查输入尺寸，并为每种情况分别实现专门优化的代码。

### 5.3 代码风格评分（Evaluation for Style）

代码风格占 7 分，将由课程助教手动评定。代码风格指南可在课程网站上查看。

课程助教还会检查你在 Part B 中的代码，看是否存在违规使用的数组或过多的局部变量。

---

## 6 实验指南（Working on the Lab）

### 6.1 Part A 实现指南（Working on Part A）

我们为你提供了一个自动评测程序 `test-csim`，用于在参考跟踪文件上测试你的高速缓存模拟器的正确性。运行测试前请务必先编译你的模拟器：

```text
linux> make
linux> ./test-csim
                        Your simulator     Reference simulator
Points (s,E,b)    Hits  Misses  Evicts    Hits  Misses  Evicts
     3 (1,1,1)       9       8       6       9       8       6  traces/yi2.trace
     3 (4,2,4)       4       5       2       4       5       2  traces/yi.trace
     3 (2,1,4)       2       3       1       2       3       1  traces/dave.trace
     3 (2,1,3)     167      71      67     167      71      67  traces/trans.trace
     3 (2,2,3)     201      37      29     201      37      29  traces/trans.trace
     3 (2,4,3)     212      26      10     212      26      10  traces/trans.trace
     3 (5,1,5)     231       7       0     231       7       0  traces/trans.trace
     6 (5,1,5)  265189   21775   21743  265189   21775   21743  traces/long.trace
    27
```

对于每一项测试，输出都会显示你获得的分数、高速缓存参数、输入的跟踪文件，以及你的模拟器与参考模拟器的结果对比。

以下是进行 Part A 开发的一些提示和建议：

- 在初期调试时，请先使用较小的跟踪文件，例如 `traces/dave.trace`。
- 参考模拟器接受一个可选的 `-v` 参数，用于启用详细输出，显示每次内存访问所引发的命中、不命中和驱逐情况。在你的 `csim.c` 代码中并不强制要求实现这一功能，但我们强烈建议你实现它。这样你就可以直接在参考跟踪文件上将你的模拟器行为与参考模拟器进行逐条对比，从而极大地帮助调试。
- 我们建议你使用 `getopt` 函数来解析命令行参数。你将需要包含以下头文件：

  ```c
  #include <getopt.h>
  #include <stdlib.h>
  #include <unistd.h>
  ```

  详细信息请参见 `"man 3 getopt"`。
- 每次数据加载（`L`）或数据存储（`S`）操作最多只会导致一次高速缓存不命中。数据修改操作（`M`）被视为对同一地址的一次加载后紧跟一次存储。因此，一次 `M` 操作可能导致两次高速缓存命中，或者一次不命中加一次命中，外加可能发生的一次驱逐。
- 如果你希望使用 15-122 课程风格的 C0 契约（contracts），可以包含我们为方便你在分发目录中提供的 `contracts.h`。

### 6.2 Part B 实现指南（Working on Part B）

我们为你提供了一个名为 `test-trans.c` 的自动评测程序，用于测试你已向自动评测器注册的每一个转置函数的正确性和性能。

你可以在 `trans.c` 文件中注册最多 100 个版本的转置函数。每个转置版本的格式如下：

```c
/* Header comment */
char trans_simple_desc[] = "A simple transpose";
void trans_simple(int M, int N, int A[N][M], int B[M][N])
{
    /* your transpose code here */
}
```

通过在 `trans.c` 的 `registerFunctions` 函数中进行如下形式的调用，即可将某个特定的转置函数注册到自动评测程序中：

```c
registerTransFunction(trans_simple, trans_simple_desc);
```

在运行时，自动评测程序会评估每一个已注册的转置函数并打印结果。当然，已注册的函数中必须包含你作为最终得分提交的 `transpose_submit` 函数：

```c
registerTransFunction(transpose_submit, transpose_submit_desc);
```

有关其工作方式的示例，请参见默认的 `trans.c` 文件。

自动评测程序以矩阵大小作为输入。它会使用 `valgrind` 为每个已注册的转置函数生成跟踪文件，然后在参数为 $(s = 5, E = 1, b = 5)$ 的高速缓存上通过参考模拟器运行每个跟踪文件进行评估。

例如，要在 $32 \times 32$ 矩阵上测试你注册的转置函数，请重新编译 `test-trans`，然后使用合适的 `M` 和 `N` 值运行它：

```text
linux> make
linux> ./test-trans -M 32 -N 32
Step 1: Evaluating registered transpose funcs for correctness:
func 0 (Transpose submission): correctness: 1
func 1 (Simple row-wise scan transpose): correctness: 1
func 2 (column-wise scan transpose): correctness: 1
func 3 (using a zig-zag access pattern): correctness: 1

Step 2: Generating memory traces for registered transpose funcs.

Step 3: Evaluating performance of registered transpose funcs (s=5, E=1, b=5)
func 0 (Transpose submission): hits:1766, misses:287, evictions:255
func 1 (Simple row-wise scan transpose): hits:870, misses:1183, evictions:1151
func 2 (column-wise scan transpose): hits:870, misses:1183, evictions:1151
func 3 (using a zig-zag access pattern): hits:1076, misses:977, evictions:945

Summary for official submission (func 0): correctness=1 misses=287
```

在这个示例中，我们在 `trans.c` 中注册了四个不同的转置函数。`test-trans` 程序会测试每个已注册的函数，显示各自的结果，并提取正式提交函数的结果。

以下是进行 Part B 开发的一些提示和建议：

- `test-trans` 程序会将第 $i$ 个函数的跟踪信息保存在文件 `trace.fi` 中。[^2] 这些跟踪文件是非常宝贵的调试工具，可以帮助你准确了解每个转置函数的命中和不命中究竟发生在哪里。要调试某个特定函数，只需通过参考模拟器并加上 `-v` 选项运行它的跟踪文件即可：

  ```text
  linux> ./csim-ref -v -s 5 -E 1 -b 5 -t trace.f0
  S 68312c,1 miss
  L 683140,8 miss
  L 683124,4 hit
  L 683120,4 hit
  L 603124,4 miss eviction
  S 6431a0,4 miss
  ...
  ```

- 由于你的转置函数是在直接映射高速缓存（direct-mapped cache）上评估的，冲突不命中（conflict misses）是一个潜在问题。请思考代码中可能产生冲突不命中的地方，尤其是沿着对角线（diagonal）的位置。尝试设计能够减少这类冲突不命中的访存模式。
- **分块**（Blocking）是一种减少高速缓存不命中的有效技术。如需了解更多信息，请参见：

  <http://csapp.cs.cmu.edu/public/waside/waside-blocking.pdf>

[^2]: 由于 `valgrind` 会引入许多与你的代码无关的栈访问（stack accesses），我们已经从跟踪文件中过滤掉了所有栈访问。这也是我们禁止使用局部数组并限制局部变量数量的原因。

### 6.3 综合评测（Putting it all Together）

我们为你提供了一个驱动程序 `./driver.py`，用于对你的模拟器和转置代码执行完整的评测。这也是教师用来评测你提交作业的同一个程序。该驱动程序会调用 `test-csim` 来评测你的模拟器，并调用 `test-trans` 在三种矩阵尺寸上评测你提交的转置函数，随后打印一份包含你的各项结果及得分的汇总报告。

要运行该驱动程序，请输入：

```bash
linux> ./driver.py
```

---

## 7 提交作业（Handing in Your Work）

每次你在 `cachelab-handout` 目录中输入 `make` 时，`Makefile` 都会创建一个名为 `userid-handin.tar` 的归档文件，其中包含你当前的 `csim.c` 和 `trans.c` 文件。

> **特定站点说明（SITE-SPECIFIC）**：在此处插入说明，告诉每位学生如何在你们学校提交他们的 `userid-handin.tar` 文件。

> **重要提示（IMPORTANT）**：请勿在 Windows 或 Mac 机器上创建用于提交的 `.tar` 归档文件，也不要以任何其他压缩归档格式（如 `.zip`、`.gzip` 或 `.tgz` 文件）提交作业。
