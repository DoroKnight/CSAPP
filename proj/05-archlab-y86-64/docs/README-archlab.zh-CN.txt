#####################################################################
# CS:APP 体系结构实验
# 教师使用说明
#
# 版权所有 (c) 2002、2011、2015 R. Bryant 和 D. O'Hallaron。
# 保留所有权利。未经许可，不得使用、修改或复制。
#
######################################################################

本目录包含开展 CS:APP 体系结构实验所需的文件。本实验旨在加深学生对
处理器设计以及软件与硬件之间紧密关系的理解。

************
1. 概述
************

在本实验中，学生将学习流水线 Y86-64 处理器的设计与实现，并针对名为
ncopy.ys 的 Y86-64 数组复制基准程序优化处理器性能。学生可以对基准程序
进行任何保持语义不变的变换，也可以改进流水线处理器，或同时采用这两种
方法。目标是尽可能降低每个数组元素所需的时钟周期数（CPE）。

************
2. 文件
************

Makefile            用于构建实验的 Makefile
README              本文件
archlab-handout/     发放给学生的文件
grade/              自动评分脚本
simguide/           CS:APP 模拟器指南文档
src/                Y86-64 工具的完整发行版
sim/                Y86-64 工具的学生发行版（src 的子集）
writeup/            体系结构实验说明文档

*******************
3. 构建实验
*******************

步骤 1：在你的系统上构建 ./src 目录中的 Y86-64 工具“完整发行版”。
完整发行版是供教师使用的工具版本，其中包含实验的参考解答文件。
构建方法见 ./src/README。构建过程需要设置 ./src/Makefile 中的三个
变量，然后执行“make”。默认值适用于 Linux。

步骤 2：修改 ./src/Makefile-sim，将其中的三个变量设为与
./src/Makefile 中相同的值。Makefile-sim 是学生在各自的 Y86-64 工具
学生发行版中使用的 Makefile。学生发行版是完整发行版的子集，不包含
参考解答文件和一套主版本 HCL 文件。

步骤 3：修改 ./src/Makefile-handout，设置默认团队名称（TEAM）、
默认提交版本号（VERSION），以及提交时实验三个部分分别应复制到的
目录（HANDINDIR-PART{A,B,C}）。Makefile-handout 是学生收到的
archlab-handout/ 目录中的 Makefile，学生使用它提交解答。

步骤 4：修改 ./writeup/archlab.tex 中的 LaTeX 实验说明，使其符合
你所在院校的实验材料获取方式和作业提交要求。如果不使用 LaTeX，
可以使用你熟悉的文档排版系统制作实验说明的 PostScript 和 PDF 版本，
其中 PDF 文件命名为 archlab.pdf。

步骤 5：修改 ./Makefile，设置实验名称（LABNAME），以及用于存放
实验材料 tar 归档文件、供学生获取的目录（DEST）。LABNAME 通常为
archlab。

步骤 6：在本 README 文件所在的目录中，向 shell 输入：

    make clean; make

这将执行以下操作：

(a) 编译 ./src 中的 Y86-64 工具完整发行版。
(b) 在 ./sim 中构建学生发行版。
(c) 将学生发行版打包为 sim.tar。
(d) 创建实验材料目录 ./$(LABNAME)-handout。
(e) 创建将发放给学生的 $(LABNAME)-handout.tar 文件。

步骤 7：输入“make dist”，将 $(LABNAME)-handout.tar 文件和实验说明
复制到发布目录，供学生获取实验材料。

******************
4. 实验评分
******************

实验的每个部分都有对应的 Perl 自动评分脚本。
详细信息见 ./grade/README。

************
5. 注意事项
************

* 如果使用 GUI 模式，需要安装 Tcl/Tk，以及 Tcl 和 Tk 的开发包。
  在 Ubuntu 机器上执行：

  linux> sudo apt-get tcl tcl-dev tk tk-dev

* 如果在使用 X 窗口系统的机器上运行 GUI 模式，请确保已设置 DISPLAY
  环境变量：

  linux> setenv DISPLAY mymachine.myschool.edu:0

  如果使用 ssh，可以通过“ssh -X hostname”命令自动设置 DISPLAY
  变量。

* 本实验在以下系统上编译时没有警告，并且通过了所有回归测试：

  Linux/2.2.20, Pentium III, gcc 2.95.3, Gnu make, Perl 5
  Solaris/5.8, Sparc Ultra 80, gcc 2.95.3, Sun make, Perl 5
  Linux/2.6.18, Intel x86_64, gcc 4.3.5, Perl 5.8.8

* B 部分和 C 部分的自动评分程序会运行 ptest/ 中的回归测试，作为
  评估学生解答的一部分。在较旧的系统上，这些测试可能耗时较长，
  约需 5 分钟，其中大部分时间花在 htest.pl 脚本上。如果耗时过长，
  可以在 ptest/Makefile 中注释掉对 htest.pl 的调用，以牺牲测试的
  完整性换取更快的速度。
