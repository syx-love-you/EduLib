# EduLib · 高校教材管理与选用系统

EduLib 是一个用 C++17 编写的中文命令行程序。它支持教材检索、库存调整、领用排队和课程选用登记，也可以用同一批数据对比哈希表、Trie、堆和 AVL 树的运行效率。

**[下载 Windows x64 版（v1.1.0）](https://github.com/syx-love-you/EduLib/releases/download/v1.1.0/EduLib-v1.1.0-windows-x64.zip)** · [发布说明](https://github.com/syx-love-you/EduLib/releases/tag/v1.1.0) · [SHA-256 校验文件](https://github.com/syx-love-you/EduLib/releases/download/v1.1.0/SHA256SUMS.txt) · [MIT 许可证](LICENSE)

## 快速开始

完整解压 ZIP 到可写文件夹，保留 `data` 目录，双击 `start.cmd`。Windows x64 发行包免安装，无需编译器或 Python。GitHub 的 **Source code** 压缩包只含源码，构建方法见[从源码运行](#从源码运行)。

> **退出前用菜单 10 保存，下次启动用菜单 11 恢复。** 启动时教材库为空，退出不会自动保存，也不会改写导入的 CSV。

### 用样本完成一次领用和撤销

下表中的每个输入都按一次回车。首次运行可以直接使用随包提供的 [1,000 条教材样本](data/textbooks_1000.csv)。

| 步骤 | 依次输入 | 预期结果 |
| --- | --- | --- |
| 导入样本 | 主菜单输入 `9`，提示路径时直接回车 | 成功导入 1,000 条 |
| 查询教材 | `2` → `1` → `9787040269598` | 《电子技术基础与技能教学参考[双色]》，价格 20.10 元，库存 787 本 |
| 提交领用请求 | `0` 返回主菜单，再输入 `5` → `1` → `A01` → `9787040269598` → `2` | A01 申请领用 2 本，请求进入队列，库存不变 |
| 办理领用 | 在领用队列菜单输入 `2` | 队首请求出队，库存减至 785 本 |
| 撤销并检查 | `0` 返回主菜单，再输入 `7` → `5` → `4` | 库存恢复至 787 本，A01 的请求回到队首 |

在子菜单输入 `0` 返回主菜单，在主菜单输入 `0` 退出。交互终端中若有未保存的修改，可选择保存后退出、不保存退出或返回。

<details>
<summary>Windows 下载校验与启动提示</summary>

在 ZIP 所在目录打开 PowerShell，运行以下命令，将输出的哈希值与同版本的 `SHA256SUMS.txt` 对照。

~~~powershell
Get-FileHash .\EduLib-v1.1.0-windows-x64.zip -Algorithm SHA256
~~~

v1.1.0 未进行代码签名，部分 Windows 设备可能阻止启动。哈希校验可用于核对文件完整性。若设备要求可信签名，请遵循设备的安全策略。

</details>

## 主菜单

| 编号 | 功能 | 使用说明 |
| --- | --- | --- |
| 1 | 教材管理 | 添加、按 ISBN 删除、调整库存、查看教材列表。有选用记录或待领用请求时不能删除 |
| 2 | 教材查询 | 按 ISBN、出版社精确查询，按书名或作者前缀搜索，按出版年份或价格闭区间筛选 |
| 3 | 排序输出 Top-N | 价格、出版年份、库存量均支持升序和降序。N 为 0 或不小于教材总数时输出全部 |
| 4 | 库存阈值提醒 | 按库存升序显示库存量严格低于阈值的教材 |
| 5 | 领用队列 | 入队、出队领用、查看队列和队首。最多容纳 256 个请求，库存不足时保留队首请求 |
| 6 | 选用记录管理 | 新增、取消、遍历或按编号查询。登记选用不会扣减库存 |
| 7 | 撤销最近操作 | 支持撤销库存调整、领用出队、选用登记和取消选用。删除教材时清除该 ISBN 的撤销历史，保留其他教材的记录 |
| 8 | 性能测试 | 独立加载测试数据，生成一份 CSV 和四张 SVG，无需先导入教材 |
| 9 | 从 CSV 导入教材 | 追加到当前教材库，跳过重复 ISBN 和无效记录，显示成功和跳过的数量 |
| 10 | 保存存档 | 保存教材、库存、待领用队列和选用记录，同时导出可单独使用的教材 CSV |
| 11 | 恢复存档 | 从本地存档列表选择版本，按保存时间从新到旧排列 |
| 0 | 退出 | 交互终端有未保存修改时先询问；不自动保存 |

在交互终端中，教材列表、查询结果、排序和库存提醒每页显示 20 条。按回车或 `n` 向后翻页，`p` 向前翻页，输入页码跳转，`0` 返回。重定向输入或输出时不等待翻页，排序输出指定数量，其他列表最多展示 100 条。

## 保存与恢复

1. 完成操作后在主菜单输入 `10`。每次保存都会在 `data/sessions/` 下创建一个按时间命名的目录，旧存档保留。
2. 重新启动后输入 `11`，再输入 `1` 加载最近的存档。当前已有数据时，需要输入 `YES` 确认替换。恢复前请先保存想保留的修改。
3. 交互终端在数据修改后选择退出时会询问是否保存；保存失败会回到主菜单，原数据仍在内存中。直接关闭窗口、输入结束（EOF）或重定向脚本不会触发该提示，请提前用菜单 10 保存。
4. 程序会重新构建教材索引，并检查文件格式、条数、编号及 ISBN 关联。校验失败时保留当前数据。撤销历史从恢复后重新开始。

每份存档包含两个文件。只需要教材和库存时，可复制 `books.csv`，通过菜单 `9` 追加导入。迁移完整存档时，请保留整个时间目录和原目录名，复制到新版本的 `data/sessions/` 下。

> `state.txt` 以明文保存待领用请求和选用记录，可能含学号或班级。请妥善保管存档，不要随程序分发。

## 导入自己的教材

在菜单 `9` 输入 CSV 文件路径，留空则使用 `data/textbooks_1000.csv`。建议使用 UTF-8 编码，支持 BOM 和中文路径。表头可省略，列顺序固定。

~~~csv
isbn,title,author,publisher,year,price,stock
9787040269598,电子技术基础与技能教学参考[双色],耿淬,高等教育出版社,2022,20.10,787
~~~

| 字段 | 规则 |
| --- | --- |
| `isbn` | 1～19 个字符，允许数字、连字符、X 和 x。按原字符串匹配，不校验 ISBN 校验位 |
| `title`、`author`、`publisher` | 均不能为空。书名最多 255 字节，作者和出版社各最多 127 字节 |
| `year` | 1900～2100 的整数 |
| `price` | 单位为元，大于 0 且不超过 100,000，最多两位小数。程序内部以整数分保存 |
| `stock` | 非负整数 |

字段两端的空白会被去除。含英文逗号的字段请用双引号包裹，字段内的双引号写成两个双引号，例如 `"算法,第""二""版"`。每条记录占一行，不支持跨行字段。导入结束后分别统计重复 ISBN 和错误行，并显示前 5 条错误的行号及原因。

## 性能测试与曲线图

测试读取 `data/` 下的 `textbooks_1000.csv`、`textbooks_10000.csv` 和 `textbooks_100000.csv`。如果文件缺失、记录不合规、ISBN 重复或条数不符，程序仅在内存中生成对应规模的替代数据，**不会改写测试输入文件**。控制台会提示每一档使用的数据来源。

主菜单输入 `8` 即可运行。每项测试分别使用 1,000、10,000 和 100,000 条记录，每组重复 3 次取平均值。以下命令也可在 Windows 发行包目录的 PowerShell 中使用。

~~~powershell
.\textbook_system.exe --bench   # 运行测试并更新 CSV 和 SVG
.\textbook_system.exe --plot    # 仅根据已有 CSV 重新绘图
.\textbook_system.exe --help    # 查看命令行选项
~~~

| 每轮任务 | 对比方法 | `report/` 下的图表 |
| --- | --- | --- |
| 按 ISBN 查询 1,000 次 | 哈希表与顺序查找 | `curve_hash_vs_linear.svg` |
| 按书名前缀查询 200 次，取书名前最多 6 个字节 | Trie 与逐条匹配 | `curve_trie_vs_linear.svg` |
| 取价格最高的 100 本教材 | 限定大小的堆与全量堆排序 | `curve_topn_vs_sort.svg` |
| 筛选库存低于 100 本的教材 | AVL 区间查询与线性扫描 | `curve_stock_filter_vs_scan.svg` |

`data/benchmark_results.csv` 共含 24 条结果。`avg_ms` 是**每轮任务**的平均耗时（毫秒），`space_bytes` 是估算的额外空间（字节）。SVG 可用浏览器打开，纵轴采用对数刻度。再次测试会更新同名结果，使用 `--plot` 时请保留程序生成的 CSV 行序。

## 从源码运行

需要 GNU Make 和支持 C++17 文件系统及浮点 `std::from_chars` 的编译器，建议使用 GCC 11 或更高版本。在仓库根目录执行以下命令。

### Windows · PowerShell

安装 MinGW-w64，确保 `g++` 和 `mingw32-make` 位于 PATH 中。MinGW 构建默认静态链接运行库。

~~~powershell
New-Item -ItemType Directory -Force build | Out-Null
mingw32-make -j4 all test
.\start.cmd
~~~

### Linux 或 WSL

~~~bash
make -j4
make test
make run
~~~

[Makefile](Makefile) 还提供 `make bench`、`make plot`、`make asan` 和 `make clean`。前两项分别对应 `--bench` 和 `--plot`。后两项需要兼容 POSIX 的命令行环境，`make asan` 还需要工具链支持 AddressSanitizer 和 UBSan。

### 测试与可选工具

- `make test` 运行 [C++ 单元测试和业务集成测试](tests/test_all.cpp)。
- 构建主程序后，运行 `python3 tests/test_cli.py` 检查撤销、CSV 导入、跨会话恢复、损坏存档保护与绘图输入校验。Windows 可用 `python` 替代 `python3`。
- [独立绘图脚本](tools/plot_svg.py) 可通过 `BENCH_CSV` 和 `BENCH_OUT_DIR` 指定输入和输出。常规性能测试由 C++ 直接绘图。
- [书目转换脚本](tools/convert_bibliography.py) 从外部 ZIP 中读取 `八大出版社书目获取汇总.xlsx`，生成去重书目和三档样本。原始压缩包未随仓库分发。`make convert` 默认读取 `出版社书目文件包(1).zip` 并覆盖 `data/` 下的同名文件。可运行 `python3 tools/convert_bibliography.py "/path/to/books.zip" data/converted` 指定独立输出目录。

## 源码与数据结构

[main.cpp](src/main.cpp) 负责菜单、命令行参数和 CSV 导入。[catalog.cpp](src/catalog.cpp) 协调教材索引、库存和业务记录。以领用为例，程序读取队首请求，按 ISBN 找到教材，检查库存并更新库存索引，再保存撤销所需的原库存和请求信息。

| 模块 | 实现与用途 |
| --- | --- |
| [哈希表](src/hash_table.cpp) | ISBN 精确查询。初始 16 个桶，链地址法处理冲突，扩容时根据缓存的哈希值重新分桶 |
| [Trie](src/trie.cpp) | 书名和作者分别建树，按 UTF-8 字节遍历，忽略 ASCII 字母大小写。词尾可关联多本教材 |
| [AVL 树](src/avl_tree.cpp) | 分别索引出版社、出版年份、价格和库存，支持旋转平衡与区间剪枝 |
| [堆与排序](src/heap_topn.cpp) | 用大小为 N 的堆筛选前 N 条，全量输出时使用堆排序 |
| [循环队列](src/circular_queue.cpp) | 按先来先服务顺序办理领用，撤销时将请求放回队首 |
| [单链表](src/linked_list.cpp) | 保存课程选用记录，支持按编号查询和删除 |
| [操作栈](src/op_stack.cpp) | 用动态数组保存撤销记录，按后进先出顺序恢复状态 |
| [字符串](src/my_string.cpp) 与 [教材](src/textbook.cpp) | 动态字符数组、字段校验、价格换算和教材指针列表 |
| [CSV 读写](src/book_csv.cpp) 与 [存档](src/session.cpp) | 共享字段校验与引号处理，在临时教材库中重建索引，校验通过后替换当前数据 |
| [性能测试](src/benchmark.cpp) 与 [图表](src/report.cpp) | 构造查询、计时、校验两种方法的结果，输出 CSV 并生成 SVG |

<details>
<summary>ISBN 如何映射到哈希桶</summary>

`StrHash` 使用 64 位无符号整数，初值为 `0x811C9DC5`。对 ISBN 的每个字节执行 `h = (h + data[i]) * 0x01000193`，再用 `h & (capacity - 1)` 确定桶号。同桶教材通过完整 ISBN 区分。

</details>

## 开源许可

EduLib 的项目代码采用 [MIT 许可证](LICENSE)。使用、修改和分发时，请保留版权声明和许可声明。第三方书目数据及其他第三方材料的权利归各自权利人所有，本许可不授予这些材料的额外使用权。
