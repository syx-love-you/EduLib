# 题目12：高等教育教材数据管理与选用系统

C++（C++17）实现，使用结构体与自由函数风格，**不使用任何 STL 容器，也不使用 `std::string`**。文本保存由自定义 `String` 类完成：内部封装 `char*` 动态数组，仅实现本项目需要的构造、赋值、比较、拼接、查找、截取、去空白、索引和输出等操作。

## 目录

```
src/        系统源码与各底层数据结构
tests/      单体测试与集成测试（正常、边界、异常用例）
data/       真实书目转换后的数据集 CSV、性能测试结果 CSV
tools/      convert_bibliography.py（书目转换）与 plot_svg.py（SVG 曲线，均仅用 Python 标准库）
report/     性能曲线图 SVG
docs/       预留设计文档目录
Makefile
```

## 底层数据结构

- `my_string.*`：自定义 `String` 类，基于 `char*` 封装本项目所需字符串操作，不依赖 STL 字符串
- `hash_table.*`：ISBN 哈希表，表头数组 + 单链表链地址法，FNV-1a 哈希，动态扩容，删除处理头/中/尾节点
- `trie.*`：书名/作者 Trie，孩子兄弟表示法，支持 UTF-8 中文与 ASCII 大小写不敏感前缀检索
- `avl_tree.*`：通用 AVL 索引，分别按出版社、出版年份、价格、库存量建树，支持 LL/RR/LR/RL 旋转与区间剪枝查询
- `heap_topn.*`：按字段求前 N 条，维护大小为 N 的堆，另含手写堆排序用于全排序对比
- `circular_queue.*`：循环队列，`front/rear/size` 实现，`size` 判定队空队满，支持撤销时 `PushFront`
- `linked_list.*`：选用记录单链表，插入、按编号删除、查找、遍历，删除时正确维护 head/tail 并释放节点
- `op_stack.*`：动态数组栈，保存选用登记、取消选用、领用出队、库存调整的撤销记录
- `catalog.*`：业务层，统一维护所有索引、领用队列、选用记录和撤销栈，保证操作失败时回滚
- `benchmark.*`：1 千/1 万/10 万三档性能测试，优先读取 `data/textbooks_<规模>.csv`，缺失时自动生成并输出 CSV

## 编译与运行

```bash
make            # 编译生成 textbook_system
make run        # 启动交互主菜单
make test       # 运行单体测试与集成测试
make convert    # 从 出版社书目文件包(1).zip 转换生成 data/textbooks_*.csv
make bench      # 运行三档性能测试并生成 report/*.svg
make asan       # 用 AddressSanitizer + UBSan 运行测试
make clean
```

也可以直接运行：

```bash
./textbook_system --bench
./textbook_system --help
```

## 主菜单功能

1. 教材管理：添加、按 ISBN 删除、调整库存、显示全部
2. 教材查询：ISBN 哈希查询、书名/作者 Trie 前缀检索、出版社/年份/价格 AVL 筛选
3. 排序输出 Top-N：按价格、出版年份或库存量排序，支持升序/降序，N 由用户输入（0 或超过总数表示全部）
4. 库存阈值提醒：输出库存量低于设定阈值的教材清单，不做成 Top-K 排行
5. 领用队列：入队、出队办理领用并扣减库存、查看队列、查看队首
6. 选用记录管理：新增、取消选用（退订）、遍历、按记录编号查找
7. 撤销最近操作：撤销选用登记、取消选用、领用出队恢复库存并归还队首、库存调整
8. 性能测试：运行三档规模四项对比并导出 `data/benchmark_results.csv`
9. 从 CSV 导入教材（默认 `data/textbooks_1000.csv`，也可输入 `data/textbooks_real.csv` 全部导入）

## 异常处理

- 重复 ISBN 拒绝插入；非法 ISBN、非法价格、非法年份、负库存、空书名/作者/出版社均拒绝
- 查询不存在教材返回明确提示
- 空队列入队失败、空队列出队报错、队满入队报错、库存不足时保留队首请求不出队
- 取消不存在的选用记录报错，空栈撤销报错
- 删除教材前检查选用记录与待领用队列引用
- 所有结构均有 Destroy 释放内存

## 性能测试

启动行为：主程序启动时教材库为空，通过菜单 9 输入 CSV 路径导入数据后再进行查询和测试（默认 `data/textbooks_1000.csv`，也可输入 `data/textbooks_real.csv` 导入全部 15349 条）。

数据文件：`make convert` 从真实书目压缩包生成 `data/textbooks_real.csv`（15349 条真实记录）、`data/textbooks_1000.csv`、`data/textbooks_10000.csv`、`data/textbooks_100000.csv`（1 万以内为真实书目抽样，10 万为真实书目加确定性扩展；缺失价格按 ISBN 确定性补齐，库存量按 ISBN 确定性生成，不预设选用量或排行）。

`make bench` 在 1 千、1 万、10 万规模下各重复 3 次取平均，输出：

- `hash_lookup`：固定 1000 次 ISBN 查询，哈希检索 vs 线性检索
- `trie_prefix`：固定 200 个前缀查询，Trie 前缀检索 vs 线性匹配
- `topn_price`：按价格降序取前 100，堆 Top-N vs 全排序
- `stock_threshold`：库存低于 100 的筛选，AVL 阈值筛选 vs 线性遍历

结果写入 `data/benchmark_results.csv`，曲线图输出到 `report/`。
