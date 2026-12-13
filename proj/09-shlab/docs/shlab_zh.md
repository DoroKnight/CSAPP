# CS 213，2002 年秋季学期
## 实验作业 L5：编写你自己的 Unix Shell
**布置时间：10 月 24 日，截止时间：10 月 31 日（周四）晚上 11:59**

Harry Bovik（`bovik@cs.cmu.edu`）是本次作业的负责人。

---

## 引言（Introduction）

本次作业的目的是让你更加熟悉进程控制（process control）和信号处理（signalling）的概念。你将通过编写一个支持作业控制（job control）的简单 Unix shell 程序来完成这一目标。

---

## 作业安排（Logistics）

在解决本次作业的问题时，你可以以最多两人为一组进行合作。唯一的“提交”方式为电子提交。有关本次作业的任何澄清说明和修订都将发布在课程网页上。

---

## 分发说明（Hand Out Instructions）

> **特定站点说明（SITE-SPECIFIC）：在此插入一段话，说明授课教师将如何向学生分发 `shlab-handout.tar` 文件。以下是我们在 CMU 使用的操作说明。**

首先将文件 `shlab-handout.tar` 复制到你计划用于完成作业的受保护目录（即 *实验目录 / lab directory*）中。然后执行以下操作：

- 输入命令 `tar xvf shlab-handout.tar` 来解压该 tar 归档文件。
- 输入命令 `make` 来编译并链接一些测试例程。
- 在 `tsh.c` 顶部的头部注释中填写你们小组成员的姓名和 Andrew ID。

查看 `tsh.c`（tiny shell）文件时，你会发现它包含了一个简单 Unix shell 的功能骨架。为了帮助你入门，我们已经实现了一些较为次要的函数。你的任务是完成下面列出的其余空函数。作为合理性检查（sanity check），我们列出了参考实现中每个函数大致的代码行数（其中包含大量注释）。

- `eval`：解析并解释命令行的主例程。[70 行]
- `builtin_cmd`：识别并解释内置命令：`quit`、`fg`、`bg` 和 `jobs`。[25 行]
- `do_bgfg`：实现 `bg` 和 `fg` 内置命令。[50 行]
- `waitfg`：等待前台作业完成。[20 行]
- `sigchld_handler`：捕获 `SIGCHILD`（即 `SIGCHLD`）信号。[80 行]
- `sigint_handler`：捕获 `SIGINT`（`ctrl-c`）信号。[15 行]
- `sigtstp_handler`：捕获 `SIGTSTP`（`ctrl-z`）信号。[15 行]

每次修改 `tsh.c` 文件后，输入 `make` 重新编译它。要运行你的 shell，请在命令行中输入 `tsh`：

```text
unix> ./tsh
tsh> [在此输入传给你的 shell 的命令]
```

---

## Unix Shell 概述（General Overview of Unix Shells）

*shell* 是一个交互式命令行解释器，它代表用户运行程序。shell 会重复打印一个提示符，在 `stdin` 上等待一个*命令行（command line）*，然后根据命令行的内容执行相应的操作。

命令行是由空白字符分隔的一系列 ASCII 文本单词。命令行中的第一个单词要么是内置命令的名称，要么是可执行文件的路径名。其余的单词是命令行参数。如果第一个单词是内置命令，shell 会立即在当前进程中执行该命令。否则，该单词会被假定为某个可执行程序的路径名。在这种情况下，shell 会 fork 出一个子进程，然后在子进程的上下文中加载并运行该程序。因解释单条命令行而创建的所有子进程统称为一个*作业（job）*。一般而言，一个作业可以由通过 Unix 管道连接的多个子进程组成。

如果命令行以与号 `"&"` 结尾，那么该作业将在*后台（background）*运行，这意味着 shell 不会等待该作业终止，而是直接打印提示符并等待下一条命令行。否则，该作业将在*前台（foreground）*运行，这意味着 shell 会等待该作业终止，然后再等待下一条命令行。因此，在任意时刻，最多只能有一个作业在前台运行。然而，可以在后台运行任意数量的作业。

例如，输入命令行

```text
tsh> jobs
```

会使 shell 执行内置的 `jobs` 命令。输入命令行

```text
tsh> /bin/ls -l -d
```

会在前台运行 `ls` 程序。按照约定，shell 会确保当该程序开始执行其主例程

```c
int main(int argc, char *argv[])
```

时，`argc` 和 `argv` 参数具有以下值：

- `argc == 3`，
- `argv[0] == "/bin/ls"`，
- `argv[1] == "-l"`，
- `argv[2] == "-d"`。

或者，输入命令行

```text
tsh> /bin/ls -l -d &
```

会在后台运行 `ls` 程序。

Unix shell 支持*作业控制（job control）*的概念，它允许用户在后台和前台之间来回移动作业，并改变作业中各进程的进程状态（运行中、已停止或已终止）。按下 `ctrl-c` 会向当前前台作业中的每一个进程发送 `SIGINT` 信号。`SIGINT` 的默认动作是终止进程。类似地，按下 `ctrl-z` 会向当前前台作业中的每一个进程发送 `SIGTSTP` 信号。`SIGTSTP` 的默认动作是将进程置于停止状态（stopped state），进程会保持该状态，直到收到 `SIGCONT` 信号被唤醒为止。Unix shell 还提供各种支持作业控制的内置命令。例如：

- `jobs`：列出正在运行和已停止的后台作业。
- `bg <job>`：将一个已停止的后台作业切换为正在运行的后台作业。
- `fg <job>`：将一个已停止或正在运行的后台作业切换为在前台运行。
- `kill <job>`：终止一个作业。

---

## `tsh` 规范（The `tsh` Specification）

你的 `tsh` shell 应当具备以下特性：

- 提示符应为字符串 `"tsh> "`（注意末尾有一个空格）。
- 用户输入的命令行应由一个*名称（name）*和零个或多个*参数（arguments）*组成，它们之间均由一个或多个空格分隔。如果 `name` 是一个内置命令，那么 `tsh` 应当立即处理它并等待下一条命令行。否则，`tsh` 应当假定 `name` 是一个可执行文件的路径，并在一个初始子进程的上下文中加载并运行它（在此上下文中，术语 *job（作业）* 指的就是这个初始子进程）。
- `tsh` 不需要支持管道（`|`）或 I/O 重定向（`<` 和 `>`）。
- 按下 `ctrl-c`（`ctrl-z`）应当使 `SIGINT`（`SIGTSTP`）信号被发送给当前的前台作业，以及该作业的任何后代进程（例如它所 fork 出的任何子进程）。如果没有前台作业，那么该信号不应产生任何效果。
- 如果命令行以与号 `&` 结尾，那么 `tsh` 应当在后台运行该作业。否则，应当在前台运行该作业。
- 每个作业既可以通过进程 ID（PID）来标识，也可以通过作业 ID（JID）来标识，其中 JID 是由 `tsh` 分配的正整数。在命令行上，JID 应当以前缀 `'%'` 表示。例如，`"%5"` 表示 JID 5，而 `"5"` 表示 PID 5。（我们已经为你提供了操作作业列表所需的全部例程。）
- `tsh` 应当支持以下内置命令：
  - `quit` 命令终止 shell。
  - `jobs` 命令列出所有后台作业。
  - `bg <job>` 命令通过向 `<job>` 发送 `SIGCONT` 信号来重启它，然后在后台运行它。`<job>` 参数既可以是 PID，也可以是 JID。
  - `fg <job>` 命令通过向 `<job>` 发送 `SIGCONT` 信号来重启它，然后在前台运行它。`<job>` 参数既可以是 PID，也可以是 JID。
- `tsh` 应当回收（reap）它所有的僵尸子进程。如果有任何作业因为收到了一个它未捕获的信号而终止，那么 `tsh` 应当识别该事件，并打印一条包含该作业 PID 以及引发终止的信号描述的消息。

---

## 检查你的工作（Checking Your Work）

我们提供了一些工具来帮助你检查你的工作。

**参考实现（Reference solution）。** Linux 可执行文件 `tshref` 是该 shell 的参考实现。如果你对自己的 shell 应当如何表现有任何疑问，请运行此程序。*你的 shell 应当输出与参考实现完全一致的结果（当然，PID 除外，因为 PID 在每次运行时都会变化）。*

**Shell 驱动程序（Shell driver）。** `sdriver.pl` 程序将 shell 作为子进程执行，按照一个 *trace 文件* 的指示向其发送命令和信号，并捕获和显示来自 shell 的输出。

使用 `-h` 参数可以查看 `sdriver.pl` 的用法：

```text
unix> ./sdriver.pl -h
Usage: sdriver.pl [-hv] -t <trace> -s <shellprog> -a <args>
Options:
  -h         Print this message
  -v         Be more verbose
  -t <trace> Trace file
  -s <shell> Shell program to test
  -a <args>  Shell arguments
  -g         Generate output for autograder
```

我们还提供了 16 个 trace 文件（`trace{01-16}.txt`），你可以将它们与 shell 驱动程序结合使用，以测试你的 shell 的正确性。编号较小的 trace 文件执行非常简单的测试，而编号较大的测试执行更复杂的测试。

你可以输入以下命令，使用 trace 文件 `trace01.txt` 在你的 shell 上运行 shell 驱动程序（例如）：

```text
unix> ./sdriver.pl -t trace01.txt -s ./tsh -a "-p"
```

（参数 `-a "-p"` 告诉你的 shell 不要输出提示符），或者输入：

```text
unix> make test01
```

类似地，为了将你的结果与参考 shell 进行比较，你可以在参考 shell 上运行 trace 驱动程序，输入：

```text
unix> ./sdriver.pl -t trace01.txt -s ./tshref -a "-p"
```

或者输入：

```text
unix> make rtest01
```

为了方便你参考，`tshref.out` 给出了参考实现在所有 trace 上的输出（原文写作 `all races`，应为 `all traces`）。这可能比你手动对所有 trace 文件运行 shell 驱动程序更加方便。

trace 文件的巧妙之处在于，它们生成的输出与你以交互方式运行 shell 时所得到的输出完全相同（除了开头用于标识该 trace 的注释之外）。例如：

```text
bass> make test15
./sdriver.pl -t trace15.txt -s ./tsh -a "-p"
#
# trace15.txt - Putting it all together
#
tsh> ./bogus
./bogus: Command not found.
tsh> ./myspin 10
Job (9721) terminated by signal 2
tsh> ./myspin 3 &
[1] (9723) ./myspin 3 &
tsh> ./myspin 4 &
[2] (9725) ./myspin 4 &
tsh> jobs
[1] (9723) Running ./myspin 3 &
[2] (9725) Running ./myspin 4 &
tsh> fg %1
Job [1] (9723) stopped by signal 20
tsh> jobs
[1] (9723) Stopped ./myspin 3 &
[2] (9725) Running ./myspin 4 &
tsh> bg %3
%3: No such job
tsh> bg %1
[1] (9723) ./myspin 3 &
tsh> jobs
[1] (9723) Running ./myspin 3 &
[2] (9725) Running ./myspin 4 &
tsh> fg %1
tsh> quit
bass>
```

---

## 提示（Hints）

- 逐字阅读教材第 8 章（异常控制流 / Exceptional Control Flow）的每一个字。
- 使用 trace 文件来指导你的 shell 开发。从 `trace01.txt` 开始，确保你的 shell 产生与参考 shell *完全相同* 的输出。然后再继续处理 trace 文件 `trace02.txt`，依此类推。
- `waitpid`、`kill`、`fork`、`execve`、`setpgid` 和 `sigprocmask` 函数将会非常有用。`waitpid` 的 `WUNTRACED` 和 `WNOHANG` 选项也会很有帮助。
- 在实现你的信号处理程序时，请务必将 `SIGINT` 和 `SIGTSTP` 信号发送给整个前台进程组，在 `kill` 函数的参数中使用 `"-pid"` 而不是 `"pid"`。`sdriver.pl` 程序会测试这一错误。
- 本次作业中较棘手的部分之一是决定如何在 `waitfg` 和 `sigchld_handler` 函数之间分配工作。我们推荐采用以下方法：
  - 在 `waitfg` 中，围绕 `sleep` 函数使用一个忙等待循环（busy loop）。
  - 在 `sigchld_handler` 中，恰好使用一次对 `waitpid` 的调用。

  虽然其他解决方案也是可行的（例如在 `waitfg` 和 `sigchld_handler` 中都调用 `waitpid`），但这些方案可能会非常令人困惑。把所有回收工作都放在信号处理程序中会更简单。
- 在 `eval` 中，父进程必须在 fork 子进程之前使用 `sigprocmask` 阻塞 `SIGCHLD` 信号，然后在调用 `addjob` 将子进程添加到作业列表之后，再次使用 `sigprocmask` 解除对这些信号的阻塞。由于子进程会继承父进程的阻塞向量（blocked vectors），因此子进程在 exec 新程序之前必须确保解除对 `SIGCHLD` 信号的阻塞。

  父进程需要以这种方式阻塞 `SIGCHLD` 信号，以避免出现如下竞争条件（race condition）：在父进程调用 `addjob` *之前*，子进程就已经被 `sigchld_handler` 回收（并因此从作业列表中移除）。
- 诸如 `more`、`less`、`vi` 和 `emacs` 之类的程序会对终端设置做一些奇怪的改动。不要从你的 shell 中运行这些程序。请坚持使用简单的基于文本的程序，如 `/bin/ls`、`/bin/ps` 和 `/bin/echo`。
- 当你从标准的 Unix shell 中运行你的 shell 时，你的 shell 正运行在前台进程组中。如果你的 shell 随后创建了一个子进程，默认情况下该子进程也会成为前台进程组的成员。由于按下 `ctrl-c` 会向该前台进程组中的每个进程发送 `SIGINT`，因此按下 `ctrl-c` 将会同时向你的 shell 以及你的 shell 创建的每个进程发送 `SIGINT`，这显然是不正确的。

  解决方法如下：在 `fork` 之后、但在 `execve` 之前，子进程应当调用 `setpgid(0, 0)`，这会将子进程放入一个新的进程组，该进程组的组 ID 与该子进程的 PID 相同。这可以确保在前台进程组中只有一个进程，即你的 shell。当你按下 `ctrl-c` 时，shell 应当捕获由此产生的 `SIGINT`，然后将其转发给对应的前台作业（更准确地说，是包含该前台作业的进程组）。

---

## 评分标准（Evaluation）

你的总分将按以下分布以最高 90 分为基准进行计算：

**80 分 正确性：** 16 个 trace 文件，每个 5 分。

**10 分 代码风格分：** 我们希望你拥有良好的注释（5 分），并且检查**每一个（EVERY）**系统调用的返回值（5 分）。

你的解答 shell 将在一台 Linux 机器上接受正确性测试，使用的正是你实验目录中包含的同一个 shell 驱动程序和 trace 文件。你的 shell 在这些 trace 上应当产生与参考 shell **完全相同（identical）** 的输出，仅有两个例外：

- PID 可以（而且将会）不同。
- `trace11.txt`、`trace12.txt` 和 `trace13.txt` 中 `/bin/ps` 命令的输出在每次运行时会有所不同。不过，`/bin/ps` 命令输出中任何 `mysplit` 进程的运行状态（running states）应当是完全相同的。

---

## 提交说明（Hand In Instructions）

> **特定站点说明（SITE-SPECIFIC）：在此插入一段话，说明学生应如何提交他们的 `tsh.c` 文件。以下是我们在 CMU 使用的操作说明。**

- 请确保你已经在 `tsh.c` 的头部注释中写上了你们的姓名和 Andrew ID。
- 按以下格式创建一个小组名称（team name）：
  - 如果你是独自完成，使用 `"ID"`，其中 `ID` 是你的 Andrew ID；或者
  - 如果是两人合作，使用 `"ID1+ID2"`，其中 `ID1` 是第一位小组成员的 Andrew ID，`ID2` 是第二位小组成员的 Andrew ID。

  我们需要你们按照这种方式创建小组名称，以便我们能够自动批改（autograde）你们的作业。
- 要提交你的 `tsh.c` 文件，请输入：

  ```text
  make handin TEAM=teamname
  ```

  其中 `teamname` 是上面描述的小组名称。
- 提交之后，如果你发现有错误并希望提交修改后的版本，请输入：

  ```text
  make handin TEAM=teamname VERSION=2
  ```

  之后每次重新提交请不断递增版本号。
- 你应当通过查看以下目录来验证你的提交：

  ```text
  /afs/cs.cmu.edu/academic/class/15213-f01/L5/handin
  ```

  你对该目录拥有列出（list）和插入（insert）权限，但没有读取（read）或写入（write）权限。

祝你好运！
