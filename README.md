# 高等教育教材数据管理与选用系统

C++17 命令行程序，支持教材检索、库存管理、领用排队和课程选用登记。启动时教材库为空，交互操作保存在内存中，退出后不会自动写回 CSV。

## 快速开始

在项目根目录运行以下命令。需要支持 C++17 的 g++、GNU Make 和兼容 POSIX 的命令行环境。Windows 可使用 WSL。日常使用和性能绘图无需 Python。外部书目转换和可选的独立 Python 绘图脚本需要 Python 3。

~~~bash
make
make test
make run
~~~

### 用自带样本查一本书

1. 主菜单输入 **9**，提示输入路径时直接回车，导入 [1,000 条教材样本](data/textbooks_1000.csv)。
2. 输入 **2** 进入教材查询，再输入 **1** 选择 ISBN 查询。
3. 输入 **9787040269598**，应看到《电子技术基础与技能教学参考[双色]》，价格 20.10 元，初始库存 787。
4. 输入 **0** 返回主菜单，再输入 **0** 退出。

## Windows 运行

安装 MinGW-w64 和 GNU Make 后，在项目根目录用 PowerShell 运行以下命令。

~~~powershell
New-Item -ItemType Directory -Force build | Out-Null
mingw32-make -j4 all test
.\start.cmd
~~~

MinGW 构建默认静态链接运行库。分发时保留 EXE、启动脚本和 data 目录，放在可写位置。若系统阻止启动，请核实来源并从可信源码构建，或使用经过可信代码签名的版本。启动脚本不会改变系统安全设置。

## 主菜单

| 编号 | 功能 | 操作说明 |
| --- | --- | --- |
| 1 | 教材管理 | 添加、按 ISBN 删除、调整库存、显示全部。有选用记录或待领用请求的教材不能删除 |
| 2 | 教材查询 | 按 ISBN 或出版社查询，按书名或作者前缀检索，按出版年份或价格区间筛选 |
| 3 | 排序输出 Top-N | 按价格、出版年份或库存升序或降序输出。N 为 0 或超过教材总数时显示全部 |
| 4 | 库存阈值提醒 | 按库存升序列出库存量严格低于阈值的教材 |
| 5 | 领用队列 | 入队、查看队列和队首、出队领用。队满时拒绝入队，队空时不能出队，库存不足时保留队首请求 |
| 6 | 选用记录 | 新增、取消、遍历或按编号查询。选用登记不扣库存，办理领用时才扣减 |
| 7 | 撤销 | 撤销最近一次已记录的选用登记、取消选用、领用出队或库存调整。撤销领用会恢复库存并将请求放回队首。删除教材时会清除该 ISBN 的撤销历史，保留其他教材的记录 |
| 8 | 性能测试 | 独立加载测试数据并输出结果，无需提前导入教材 |
| 9 | 导入 CSV | 追加到当前教材库，跳过重复 ISBN 和校验失败的记录，显示导入统计 |
| 0 | 退出 | 结束当前会话 |

## CSV 格式

按以下顺序提供七列。支持带 BOM 的 UTF-8 文件，导入时去除字段首尾空白。建议使用 UTF-8，首行可使用下方表头。导入程序直接按英文逗号分隔，不解析带引号的逗号或跨行字段。

~~~csv
isbn,title,author,publisher,year,price,stock
9787040269598,电子技术基础与技能教学参考[双色],耿淬,高等教育出版社,2022,20.10,787
~~~

- ISBN 长度为 1 至 19 个字符，允许数字、连字符、X 和 x。程序按原字符串匹配，不校验 ISBN 校验位，查询时需保留原有连字符。
- 书名、作者和出版社均不能为空。出版年份为 1900 至 2100 年，库存为非负整数。
- 价格以元输入，必须大于 0 且不超过 100,000 元，内部用整数分存储。

## 源码与数据结构

| 源文件 | 实现要点 |
| --- | --- |
| [main.cpp](src/main.cpp) | 交互菜单、命令行参数和 CSV 导入 |
| [catalog.cpp](src/catalog.cpp) | 协调教材索引、库存、领用队列、选用记录和撤销操作 |
| [my_string.cpp](src/my_string.cpp) / [textbook.cpp](src/textbook.cpp) | 动态字符数组封装、教材校验、价格换算和教材指针列表 |
| [hash_table.cpp](src/hash_table.cpp) | ISBN 精确查询。使用自定义哈希函数和链地址法，初始 16 个桶，元素数将超过桶数时尝试翻倍扩容 |
| [trie.cpp](src/trie.cpp) | 书名和作者分别建立前缀树。按 UTF-8 字节遍历，ASCII 字母忽略大小写。孩子兄弟链表保存分支，词尾可关联多本教材。删除引用时保留空节点 |
| [avl_tree.cpp](src/avl_tree.cpp) | 分别按出版社、出版年份、价格和库存建立 AVL 索引，支持旋转平衡和区间剪枝 |
| [heap_topn.cpp](src/heap_topn.cpp) | 用限定大小的堆选取前 N 条，另提供全量堆排序 |
| [circular_queue.cpp](src/circular_queue.cpp) | 循环队列按先来先服务处理请求，支持撤销时从队首放回 |
| [linked_list.cpp](src/linked_list.cpp) | 单链表保存选用记录，支持按编号查找和删除 |
| [op_stack.cpp](src/op_stack.cpp) | 动态数组栈保存可撤销操作的记录 |
| [benchmark.cpp](src/benchmark.cpp) | 构造查询、计时、检查结果一致性并输出 CSV |

ISBN 索引的 `StrHash` 使用 64 位无符号整数，初值为 `0x811C9DC5`，对每个字节执行 `h = (h + data[i]) * 0x01000193`。桶号由 `hcode & (capacity - 1)` 确定。同桶教材通过完整 ISBN 区分，扩容时复用节点缓存的哈希值重新分桶。

## 构建与测试

[Makefile](Makefile) 提供以下目标。编译后可运行 `./textbook_system --help` 查看命令行参数。

| 命令 | 作用 |
| --- | --- |
| `make` / `make run` | 编译生成 textbook_system / 编译并启动交互菜单 |
| `make test` | 编译并运行[单元测试和业务集成测试](tests/test_all.cpp) |
| `make asan` | 启用 AddressSanitizer 和 UBSan 编译测试与主程序，并运行测试。需要工具链支持 |
| `make clean` | 清理 build、build-asan 和主程序，保留数据与图表 |
| `make bench` | 运行基准测试并由 C++ 自动生成四张 SVG 曲线图 |
| `make plot` | 从已有的性能结果 CSV 重新绘图 |
| `make convert` | 从外部书目压缩包生成数据，运行前请阅读下方说明 |

### 性能测试与输出

运行 `./textbook_system --bench` 或选择菜单 **8** 会生成性能测试结果 CSV 并更新 report 目录下的四张 SVG。每项在 1,000、10,000 和 100,000 条记录上分别重复 3 轮，取平均耗时。

| 测试项 | 每轮任务 | 对照方法 |
| --- | --- | --- |
| hash_lookup | 1,000 次 ISBN 命中查询 | 哈希查找与顺序查找 |
| trie_prefix | 200 次书名前缀查询，取书名前最多 6 个字节 | Trie 与逐条匹配 |
| topn_price | 取价格最高的 100 条 | 限定大小的堆与全量堆排序 |
| stock_threshold | 筛选库存低于 100 的教材 | AVL 区间查询与线性扫描 |

**运行前请备份同名自定义数据。** 仓库仅附带 1,000 条样本。程序依次读取 `data/textbooks_1000.csv`、`data/textbooks_10000.csv` 和 `data/textbooks_100000.csv`。如果文件无法加载或记录数与目标规模不符，程序会生成测试数据并尝试写回同一路径，可能覆盖原文件。

结果写入 `data/benchmark_results.csv`。其中 `avg_ms` 表示每轮任务的平均耗时，单位为毫秒，`space_bytes` 为程序估算的额外空间。执行 `make plot` 从程序生成的原始 CSV 重新绘图（保留原行序），可在 `report/` 查看曲线。[绘图脚本](tools/plot_svg.py) 支持通过环境变量 `BENCH_CSV` 和 `BENCH_OUT_DIR` 指定输入文件和输出目录。

### 可选的书目转换

[转换工具](tools/convert_bibliography.py) 默认从项目根目录的 `出版社书目文件包(1).zip` 读取 `八大出版社书目获取汇总.xlsx`。原始压缩包未随仓库分发，使用自带样本和运行性能测试均无需该文件。

`make convert` 会生成去重后的 `data/textbooks_real.csv` 和三档样本，覆盖同名文件。要保留现有样本，可指定压缩包和独立输出目录。

~~~bash
python3 tools/convert_bibliography.py "/path/to/books.zip" data/converted
~~~

## 开源许可

EduLib 的项目代码采用 [MIT 许可证](LICENSE)。使用、修改和分发时，请保留版权声明和许可声明。第三方书目数据及其他第三方材料的权利归各自权利人所有，本许可不授予这些材料的额外使用权。
