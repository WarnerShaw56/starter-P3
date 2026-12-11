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
| `src/console.h` / `src/console.cpp` | 按键映射和终端画面 | 待接入 | 只借用只读游戏状态 | Game, HighScores, platform |
| `include/platform.h` / `src/platform.cpp` | 课程提供的终端操作 | RawMode, read_key, cursor_home | 退出作用域时恢复终端 | 操作系统 |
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

## 5. Decisions and alternatives

| 问题 | 选择 | 考虑过的方案 | 理由 |
|---|---|---|---|
| 如何表示旋转 | 每种形状只列出初始四格，在边长 n 的框里反复把 (r,c) 变为 (c,n-1-r) | 手填 28 张图 | 一条旋转公式可逐格核对，旋转状态由类内限制在 0 到 3 |
| 如何存棋盘 | 一块行优先数组 | 每行单独申请 | 只需管理一块内存，(r,c) 位于 r × width + c，消行可以从底部向上原地完成 |

## 6. Approved C++11 features

| 特性 | 用处 |
|---|---|
| `enum class` | 将方块种类、操作和局面分开，避免混用整数 |
| `nullptr` | 标明棋盘指针尚未绑定数组 |
| 范围 for | 用同一组检查遍历七种方块的固定数组 |

## 7. What an assistant wrote, and what we changed

Codex 根据 Week 11 实验和 P3 规格起草设计、实现、测试和文档。成员个人复核记录见
`AI_LOG.md`，尚待本人填写。

## 8. What we would do differently

留给团队在第 15 周实际复盘时填写。
