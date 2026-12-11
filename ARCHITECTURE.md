# P3 · Tideline 架构说明

## 1. 一局游戏如何运行

`main` 负责计时、在一局结束时更新榜单，并把按键交给 `Game`。
`Game` 单独保存活动方块和下一块的种类。每次移动都先在副本上试走，
棋盘接受后才替换当前方块。下落受阻时，棋盘锁定四格、消行，计分器
按消行前的等级加分，再让预告的方块出场。新方块放不下时游戏结束。
只有终端模块需要知道按键和画面如何对应，逻辑测试可以脱离终端运行。

## 2. Modules

| 模块 | 单一职责 | 主要接口 | 所有权 | 依赖 |
|---|---|---|---|---|
| `src/piece.h` / `src/piece.cpp` | 从形状、朝向和位置求四格坐标 | Kind, Cell, Piece | 值成员，初始坐标表只读 | 无 |
| `src/board.h` / `src/board.cpp` | 检查占位、锁定、压缩完整行 | Board | 独占一块 int 数组 | Piece |
| `src/score.h` / `src/score.cpp` | 计分、等级和重力间隔 | Score | 分数和行数 | 无 |
| `src/game.h` / `src/game.cpp` | 应用操作、推进重力、切换局面 | Game, PieceSource, Phase, Action | 棋盘、活动块、预告和计分器，借用出块源 | Board, Piece, Score |
| `src/high_scores.h` / `src/high_scores.cpp` | 维护并持久化最高五分 | HighScores | 对象内固定数组 | 文件系统 |
| `src/console.h` / `src/console.cpp` | 按键映射和终端画面 | console::action_for, console::draw | 只借用只读游戏状态 | Game, HighScores, platform |
| `include/platform.h` / `src/platform.cpp` | 课程终端操作，另处理输入流关闭和不完整方向键 | RawMode, read_key, cursor_home | 退出作用域时恢复终端 | 操作系统 |
| `src/main.cpp` | 启动游戏、驱动循环、结束结算 | main | 出块源比 Game 活得久，榜单跨局存活 | Game, HighScores, console, platform |

## 3. Who owns each block of heap memory

| 内存 | 申请 | 释放 | 复制 |
|---|---|---|---|
| `Board::cells_` | 构造、拷贝构造和赋值时分配连续的 `width * height` 个 int | 赋值时释放旧数组，析构时 `delete[]` 当前数组 | 新建等长数组后逐格复制 |

## 4. The Rule of Three in this program

**Week 11 测试前的预测**　执行 `Board b = a;` 后，两块棋盘初始内容一样。
修改 b 的格子或消行不会改变 a。b 先离开作用域时只释放 b 的数组，a 仍可读写。
两者最终各执行一次 `delete[]`，不会重复释放。如果只复制指针，二者会共享修改，
先析构的对象会让另一个对象的指针悬空。

**验证结果**　`tests/test_board.cpp` 中的
`a_copy_can_be_changed_and_destroyed_without_affecting_the_original_board` 验证复制独立及副本先析构，
`assignment_between_different_sizes_copies_the_board_independently` 验证赋值替换旧数组，
`self_assignment_preserves_the_dimensions_and_locked_cells` 验证自赋值保护，
`a_board_passed_and_returned_by_value_keeps_its_own_cells` 验证按值传入和返回。
析构漏掉 `delete[]` 时，debug / strict 的泄漏检查会使测试失败。重开时使用
`board_ = Board()`，赋值运算符先准备好新数组再释放旧数组，临时棋盘在语句结束时释放自己的数组。

## 5. Decisions and alternatives

| 问题 | 选择 | 考虑过的方案 | 理由 |
|---|---|---|---|
| 如何表示旋转 | 每种形状只列出初始四格，在边长 n 的框里反复把 (r,c) 变为 (c,n-1-r) | 手填 28 张图 | 一条旋转公式可逐格核对，旋转状态由类内限制在 0 到 3 |
| 如何存棋盘 | 一块行优先数组 | 每行单独申请 | 只需管理一块内存，(r,c) 位于 r × width + c，消行可以从底部向上原地完成 |
| 键盘和重力 | 一帧休眠约 10 ms，`Game::advance` 累积游戏时间，暂停时冻结计时 | 把睡眠和读取按键写进下落逻辑 | 测试可直接传入 499 和 1 ms 来检查 500 ms 的边界。严重负载下实际下落速度会随帧率减慢 |
| 出块与预告 | 只存一个 `Kind next_`，通过 `PieceSource::draw` 顺序出块 | 用链表保存长队列 | 只预告一块。运行时随机出块，测试时派生类按选定顺序出块 |
| 如何算落点 | 用活动块的副本向下试探，`landing()` 同时服务于硬降和画面落点预览 | 两处独立计算 | 画面显示的终点和真正落锁的位置必须一致 |
| 榜单存储 | 对象内存五个分数，分块读取并检查文件和行的长度，在固定数组中插入排序 | 一次性读入所有行再排序 | 超长行、随机字节、大量乱序分数均只用固定量的解析内存 |
| 保存时机 | 堆顶后结算，提前退出或重开时也保留非零成绩。先写临时文件再替换旧表 | 每帧覆盖文件 | 每局只记录一次，写入或关闭时遇错不改动旧榜单 |

结算先用旧等级乘本次消行基础分，再更新总行数。`Score::fall_ms()` 给出的间隔为
5000 / (等级 + 9) 毫秒，一级为 500 ms，后续逐级缩短。分数与行数上限为 2147483647。
第一次运行可创建空榜单。WSL 以非阻塞模式打开路径并拒绝符号链接，在同一个描述符上
确认对象为普通文件且至多 32 MiB，才以 8 KiB 分块读取。读取中再计数，文件即使
中途增长也有上限。越界时整份拒绝，避免把只读到的前半份当成完整榜单。
无法读取时，当前局照常进行，原路径保留。

`main.cpp` 分开保存画面上的榜单与尚未落盘的成绩。重试先安全读取磁盘榜，再合入
待存成绩的前五名，写入同目录临时文件并替换。由于最终也只取五名，保留待存前五名足够。
只有成功替换后才清空待存成绩。写入失败时保留原榜与待存成绩，下一次结算、重开或退出再试。
外部占用的 `highscores.txt.tmp` 保持原样。

## 6. Approved C++11 features

| 特性 | 用处 |
|---|---|
| `enum class` | 将方块种类、操作和局面分开，避免混用整数 |
| `nullptr` | 标明棋盘指针尚未绑定数组 |
| 范围 for | `test_piece.cpp` 用同一组检查遍历七种方块的固定数组 |
| `constexpr` | `main.cpp` 的帧间隔及 `high_scores.h` 的榜单容量在编译时确定 |
| `long long` | `score.cpp` 和 `high_scores.cpp` 用宽整数检查分数范围，再安全转为 int |

## 7. What an assistant wrote, and what we changed

Codex 根据 Week 11 实验和 P3 规格起草设计、实现、测试和文档。成员个人复核记录见
`AI_LOG.md`，尚待本人填写。

助手在实测中修正了首启无榜单时无法保存的逻辑，并补充跨两次加载的回归测试。
团队对代码的个人改动及理解情况，由成员复核后记录。

## 8. What we would do differently

留给团队在第 15 周实际复盘时填写。
