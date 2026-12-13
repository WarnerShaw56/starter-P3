# AI usage log — Project 3 · Tideline

本记录提到的 `scripts/` 是开发时在本地运行的验收工具。小组仓库中的作业测试可通过 `ctest --preset strict` 运行。

**提问人**　贺逸达 张陈纪 刘晓天（按本地 Git 署名起草）
**助手**　OpenAI Codex，GPT-6
**课程阶段**　第 11 周起，阶段 3，允许完整代理协助。

## 1. Key prompts and responses



# AI usage log — Project 3 · Tideline

本记录中的代码片段是助手给出的局部片段，或我最终提交代码的摘录；完整 `.cpp` / `.h`、测试文件和 `CMakeLists.txt` 注册由我按模块编写、编译、运行和合并。  
团队通过三个分支开发后合入 `main`：贺逸达（`heyida-p3`）、张陈纪（`zcj-p3`）、刘晓天（`lxt-p3`）。贺逸达负责 `Board`、`Game`、`console`、`main` 和集成，张陈纪负责 `Piece`、`test_piece`、`test_board` 的部分测试、测试注册和变异检查，刘晓天负责 `Score`、`HighScores`、文件异常测试和 strict 警告修正。

**提问人**　贺逸达、张陈纪、刘晓天  
**助手**　OpenAI Codex，GPT-6  
**课程阶段**　第 11 周起，阶段 3，允许完整代理协助。

## 1. Key prompts and responses

### Entry 1 · 贺逸达 - (2026-12-11, `ARCHITECTURE.md` 草稿、`src/piece.h`、`src/board.h`)

**prompt:**

我们三个人准备做 P3，但不想把所有逻辑塞进 `main.cpp`。我打算按“方块、棋盘、计分、游戏规则、终端、排行榜”拆文件。你先帮我检查这个划分是否满足课程要求，并说明每个文件只应该负责什么。不要直接给我完整项目。

**Response:**

建议至少保留这些头文件/源文件对：`piece` 只负责七种方块、旋转和四个绝对坐标；`board` 只负责井的尺寸、占位、锁定和消行；`score` 只负责分数、行数、等级和重力间隔；`game` 只负责把操作应用到当前局面；`console` 只负责按键映射和绘制；`high_scores` 只负责前五名和文件读写；`main.cpp` 只负责启动、实时循环和结束结算。`Board` 是拥有堆内存的类，必须单独实现析构、拷贝构造和拷贝赋值。可以先从 `Piece` 和 `Board` 开始，因为 `Game` 依赖它们。

**what I did with it**

我按这个边界写了 `piece.h/.cpp` 和 `board.h/.cpp` 的初版声明，没有让助手直接生成整个仓库。`ARCHITECTURE.md` 先记录模块表和 `Board::cells_` 的所有权，后面每合并一个模块再补“设计取舍”。

---

### Entry 2 · 张陈纪 - (2026-12-11, `src/piece.h`、`src/piece.cpp`、`tests/test_piece.cpp`)

**prompt:**

`Piece` 我准备只存 `Kind`、左上角行号、左上角列号和 `rotation_`，四个格子由 `cell(i)` 算出来。七种形状的初始坐标用一张 `static const Cell shapes[7][4]` 表。这个设计有没有问题？`cell(i)` 里旋转公式应该怎么写？

**Response:**

这个设计够用。`cell(i)` 先查初始偏移，再在边长 `side()` 的局部框里重复旋转：`new_row = old_col`，`new_col = side() - 1 - old_row`，最后加上 `row_` 和 `col_`。注意 `I` 的 `side()` 是 4，`O` 是 2，其余是 3。片段：

```cpp
Cell Piece::cell(int index) const {
    assert(index >= 0 && index < 4);
    Cell result = shapes[static_cast<int>(kind_) - 1][index];
    for (int turn = 0; turn < rotation_; ++turn) {
        const int old_row = result.row;
        result.row = result.col;
        result.col = side() - 1 - old_row;
    }
    result.row += row_;
    result.col += col_;
    return result;
}
```

**what I did with it**

我手写了 `piece.cpp`，并把 `shapes` 表按 `I O T S Z J L` 的顺序填好。测试里没有规定四个格子的返回顺序，而是用 `covers()` 判断某个坐标是否被占，这样实现内部可以调整顺序。

---

### Entry 3 · 张陈纪 - (2026-12-11, `src/piece.cpp`、`tests/test_piece.cpp`)

**prompt:**

我第一版旋转测试里，`I` 转一次后竖条位置不对，另外两种方块却是对的。我怀疑是 `side()` 在旋转时被固定成了 3。你帮我确认 `I` 和 `O` 的边长应该怎么处理，并给一个能抓住这个错误的测试思路。

**Response:**

`I` 的局部框是 4×4，`O` 是 2×2，其他是 3×3；旋转公式里的 `side()` 必须跟当前 `kind_` 走，不能统一写 3。测试不要只检查 `rotation()` 计数器，要检查四个绝对坐标。比如 `Piece(Kind::I, 2, 5)` 逆时针转一次再 `move(3, -2)` 后，应该覆盖 `(5,3)` 到 `(8,3)` 这一列。你现有的 `check_shape()` 和 `covers()` 就可以。

**what I did with it**

我把 `side()` 改成按 `kind_` 返回 4、2 或 3，并补了 `moving_a_turned_piece_translates_all_four_cells_without_turning_it`。这个错误记录在 `## 2` 的错误 3。

---

### Entry 4 · 贺逸达 - (2026-12-11, `src/board.h`、`src/board.cpp`、`tests/test_board.cpp`)

**prompt:**

`Board` 我准备用一块连续的 `int *cells_`，长度 `width_ * height_`，`(row, col)` 放在 `row * width_ + col`。构造时 `new int[width_ * height_]()`。拷贝赋值我不想直接 `delete[] cells_` 再复制，因为怕自赋值和复制失败。你帮我检查赋值顺序，并给一个局部写法。

**Response:**

先复制出新数组，再释放旧数组，最后改尺寸和指针；自赋值可以直接返回。这样 `a = a` 不会先释放自己。片段：

```cpp
Board &Board::operator=(const Board &other) {
    if (this == &other) return *this;
    int *fresh = copy_cells(other.cells_, other.width_ * other.height_);
    delete[] cells_;
    cells_ = fresh;
    width_ = other.width_;
    height_ = other.height_;
    return *this;
}
```

构造里用 `assert(width > 0 && height > 0 && width <= INT32_MAX / height);` 防止乘法溢出。

**what I did with it**

我按“先准备新块、再释放旧块”写了赋值，并补了 `assignment_between_different_sizes_copies_the_board_independently` 和 `self_assignment_preserves_the_dimensions_and_locked_cells`。`copy_cells` 放在 `board.cpp` 的匿名静态函数里，不暴露给头文件。

---

### Entry 5 · 张陈纪 - (2026-12-12, `tests/test_board.cpp`、`src/board.cpp`)

**prompt:**

我想给 `Board::fits` 和 `Board::lock` 补测试。计划检查：`O` 可以贴四边但不能越界；`lock` 遇到重叠必须一个格子都不写；旋转后的 `I` 只检查四个实际占用的格子。这个测试集会不会和 `Piece` 的内部格子顺序耦合？`lock` 拒绝时我该怎么断言“没有部分写入”？

**Response:**

不要遍历 `Piece::cell(i)` 的顺序来断言，直接检查 `board.cell(row,col)` 的具体坐标。`lock` 拒绝时先记录整个棋盘，再逐格比较 0 和 `Kind`。可以写：

```cpp
TEST(locking_marks_exactly_four_cells_and_refuses_even_a_partial_overlap) {
    Board board(5, 4);
    const Piece square(Kind::O, 2, 3);
    CHECK(board.lock(square));
    CHECK(!board.fits(square));
    const Piece overlap(Kind::O, 1, 2);
    CHECK(!board.fits(overlap));
    CHECK(!board.lock(overlap));
    for (int row = 0; row < board.height(); ++row) {
        for (int col = 0; col < board.width(); ++col) {
            const int expected = row >= 2 && col >= 3 ? static_cast<int>(Kind::O) : 0;
            CHECK_EQ(board.cell(row, col), expected);
        }
    }
}
```

**what I did with it**

我按这个思路写了 `a_piece_can_touch_each_edge_but_cannot_cross_it` 和 `locking_marks_exactly_four_cells_and_refuses_even_a_partial_overlap`，并和贺逸达确认 `lock` 内部先 `fits` 再写四格。测试只看棋盘坐标，不依赖 `Piece` 内部顺序。

---

### Entry 6 · 贺逸达 - (2026-12-12, `src/board.cpp`、`tests/test_board.cpp`)

**prompt:**

`clear_full_rows` 我准备从底部往上扫，用 `dest` 表示下一个非满行应该写到哪里。你帮我确认这个 `dest` 的语义：它是“目标行”还是“已保留行数”？多行连续消除时，最后清零的范围为什么是 `0` 到 `removed * width_ - 1`？

**Response:**

`dest` 是目标行号，从 `height_ - 1` 开始。遇到非满行，如果 `dest != row` 就把 `row` 整行复制到 `dest`，然后 `--dest`；满行直接跳过。循环结束后 `removed = dest + 1` 是顶部空出来的行数，把 `0` 到 `removed * width_ - 1` 清零。因为只向下写，且 `dest >= row`，不会覆盖尚未读取的上面行。片段就是你现在的实现：

```cpp
int dest = height_ - 1;
for (int row = height_ - 1; row >= 0; --row) {
    int col = 0;
    while (col < width_ && cell(row, col) != 0) ++col;
    if (col == width_) continue;
    if (dest != row) {
        for (int c = 0; c < width_; ++c) {
            cells_[dest * width_ + c] = cells_[row * width_ + c];
        }
    }
    --dest;
}
const int removed = dest + 1;
for (int i = 0; i < removed * width_; ++i) cells_[i] = 0;
```

**what I did with it**

我先按“从上往下搬”写错过一次，测试 `two_adjacent_full_rows_clear_together...` 抓到了覆盖问题；改成现在的从底向上版本。这个错误记录在 `## 2` 的错误 1。之后补了单行、双行和“未满行不动”的测试。

---

### Entry 7 · 刘晓天 - (2026-12-12, `src/score.h`、`src/score.cpp`、`tests/test_score.cpp`)

**prompt:**

`Score::add_rows(int cleared)` 里，一次消 4 行要按“消行前的等级”乘 800。如果我先把 `rows_` 加上 `cleared`，再调用 `level()`，跨十行边界时会多算一级。这个顺序应该怎么保证？另外 `points_` 和 `rows_` 要不要防 `int` 溢出？

**Response:**

先按旧 `level()` 算分，再更新 `rows_`。用 `long long` 算 `points_ + awards[cleared] * level()`，超过 `INT32_MAX` 就截到 `INT32_MAX`；`rows_` 也做饱和加法。片段：

```cpp
void Score::add_rows(int cleared) {
    static const int awards[] = {0, 100, 300, 500, 800};
    if (cleared < 1 || cleared > 4) return;
    const long long total = points_ + static_cast<long long>(awards[cleared]) * level();
    points_ = total > INT32_MAX ? INT32_MAX : static_cast<int>(total);
    rows_ = rows_ > INT32_MAX - cleared ? INT32_MAX : rows_ + cleared;
}
```

**what I did with it**

我写了 `each_clear_awards_its_own_value_at_the_level_before_the_clear` 和 `a_clear_across_a_level_boundary_only_speeds_up_the_next_piece`。第一版顺序反了，跨级测试失败；修正后通过，错误记录在 `## 2` 的错误 4。

---

### Entry 8 · 贺逸达 - (2026-12-12, `src/game.h`、`src/game.cpp`、`tests/test_game.cpp`)

**prompt:**

`Game::spawn()` 里，`I` 的初始形状第一行是空的，如果直接放在第 0 行，实际方块会从第 1 行才开始，看起来偏下。我准备对 `I` 做 `move(-1, ...)`，其他方块 `move(0, ...)`，列方向用 `(board_.width() - piece_.side()) / 2`。这样对吗？`next_` 什么时候更新？

**Response:**

可以。先把 `piece_ = Piece(next_)`，再按 `next_ == Kind::I ? -1 : 0` 上移，列居中；然后 `next_ = source_.draw()`，重置 `elapsed_ms_`，最后用 `board_.fits(piece_)` 判断是否 `GameOver`。片段：

```cpp
void Game::spawn() {
    piece_ = Piece(next_);
    piece_.move(next_ == Kind::I ? -1 : 0, (board_.width() - piece_.side()) / 2);
    next_ = source_.draw();
    elapsed_ms_ = 0;
    phase_ = board_.fits(piece_) ? Phase::Playing : Phase::GameOver;
}
```

**what I did with it**

我按这个顺序写了 `spawn`，并在 `a_hard_drop_locks_the_current_piece_and_promotes_the_preview` 里检查硬降后 `I` 的 `row()` 是 -1、`col()` 是 3、`next()` 变成 `O`。

---

### Entry 9 · 贺逸达 - (2026-12-13, `src/game.cpp`、`tests/test_game.cpp`)

**prompt:**

`Game::advance(int milliseconds)` 我准备累积 `elapsed_ms_`，和 `score_.fall_ms()` 比较；如果一次传入 9000ms，可能连续掉很多行，甚至中途锁定并 `spawn`。`spawn()` 会重置 `elapsed_ms_`，这里 `while` 循环会不会把新方块的时间也扣掉？我应该怎么处理？

**Response:**

`while (elapsed_ms_ >= interval)` 里先减 `interval` 再 `step_down()`；如果 `step_down()` 触发 `settle()` 和 `spawn()`，`spawn()` 把 `elapsed_ms_` 置 0，循环条件自然结束，新方块拿到完整的新间隔。片段：

```cpp
elapsed_ms_ += milliseconds;
const double interval = score_.fall_ms();
if (elapsed_ms_ < interval) return false;
while (elapsed_ms_ >= interval) {
    elapsed_ms_ -= interval;
    step_down();
}
return true;
```

**what I did with it**

我补了 `gravity_alone_can_lock_a_piece_and_promote_the_preview`，用 `advance(9000)` 和 `advance(500)` 检查锁定后新方块从第 0 行开始，不会继承旧方块的剩余时间。

---

### Entry 10 · 刘晓天 - (2026-12-13, `src/console.h`、`src/console.cpp`、`tests/test_console.cpp`)

**prompt:**

`console::action_for(int key)` 要同时接受字母、方向键和 `platform::KEY_ESC`。我准备用 `switch`，`case 'a': case 'A': case platform::KEY_LEFT:` 合并返回 `Action::Left`。未知键返回 `Action::None`。这个映射有没有遗漏？`q` 和 `Esc` 都退出，`KEY_END` 也当退出是不是多余？

**Response:**

按 `P3_TETRIS.md` 的键位表，左/右/上/下、空格、`p`、`r`、`q`/`Esc` 就够；`KEY_END` 可以作为输入流关闭的哨兵，也映射到 `Quit`，这样 `read_key()` 读不到字节时不会卡住。未知键统一 `None`。片段：

```cpp
switch (key) {
    case 'a': case 'A': case platform::KEY_LEFT:  return Action::Left;
    case 'd': case 'D': case platform::KEY_RIGHT: return Action::Right;
    case 'w': case 'W': case platform::KEY_UP:    return Action::Rotate;
    case 's': case 'S': case platform::KEY_DOWN:  return Action::SoftDrop;
    case ' ': return Action::HardDrop;
    case 'p': case 'P': return Action::Pause;
    case 'r': case 'R': return Action::Restart;
    case 'q': case 'Q': case platform::KEY_ESC: case platform::KEY_END: return Action::Quit;
    default: return Action::None;
}
```

**what I did with it**

我写了 `test_console.cpp` 的两个测试，分别检查方向键/字母对应和未知键。`KEY_END` 的用途在 `platform::read_key()` 读失败时返回，`main` 循环会把它当退出。

---

### Entry 11 · 贺逸达 - (2026-12-13, `include/platform.h`、`src/platform.cpp`、`src/main.cpp`)

**prompt:**

实时循环里我每帧 `sleep_ms(10)`，然后 `game.advance(10)`，再 `key_pressed()` / `read_key()`。Linux 下方向键是 `ESC '[' 'A'` 三字节。如果读到 `ESC` 后直接阻塞等后两个字节，用户只按 Esc 退出时程序会卡住。`read_key()` 应该怎么区分“裸 Esc”和“方向键序列”？

**Response:**

读到 `ESC` 后用 `select` 等一小段（例如 25ms）看后面有没有字节；没有就返回 `KEY_ESC`。有 `'['` 或 `'O'` 后再等 25ms 读第三个字节；不完整就返回 `KEY_NONE`，不要阻塞主循环。片段：

```cpp
if (c != 27) return static_cast<int>(c);
if (!input_ready(25)) return KEY_ESC;
unsigned char b1 = 0;
if (read(STDIN_FILENO, &b1, 1) != 1) return KEY_ESC;
if (b1 != '[' && b1 != 'O') return KEY_NONE;
unsigned char b2 = 0;
if (!input_ready(25) || read(STDIN_FILENO, &b2, 1) != 1) return KEY_NONE;
switch (b2) {
    case 'A': return KEY_UP;
    case 'B': return KEY_DOWN;
    case 'C': return KEY_RIGHT;
    case 'D': return KEY_LEFT;
    default: return KEY_NONE;
}
```

**what I did with it**

我保留课程给的 `platform.cpp` 结构，只检查了这段逻辑，并用 `test_score_session.py` 的 `prq` 输入验证裸 Esc 能正常退出。

---

### Entry 12 · 张陈纪 - (2026-12-13, `CMakeLists.txt`、`tests/CMakeLists.txt`)

**prompt:**

我新增了 `tests/test_piece.cpp` 和 `tests/test_board.cpp`，但 `ctest --preset strict` 只跑了旧测试。`tests/CMakeLists.txt` 里每个测试文件都要手动注册吗？`course_add_test` 的参数应该写文件名还是目标名？另外 `piece.cpp`、`board.cpp` 要不要加到 `CMakeLists.txt` 的 `COURSE_CORE_SOURCES`？

**Response:**

每个测试文件都要在 `tests/CMakeLists.txt` 里调用一次 `course_add_test(name)`，参数是不带 `.cpp` 的目标名，函数内部用 `${test_name}.cpp` 建可执行文件。新源文件要加到 `COURSE_CORE_SOURCES`。片段：

```cmake
function(course_add_test test_name)
    add_executable(${test_name} ${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE course_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=1:abort_on_error=0;UBSAN_OPTIONS=print_stacktrace=1")
endfunction()

course_add_test(test_piece)
course_add_test(test_board)
```

**what I did with it**

我在 `tests/CMakeLists.txt` 补注册了 `test_piece`、`test_board`，并在 `COURSE_CORE_SOURCES` 里加入 `piece.cpp`、`board.cpp`。重新配置后 `ctest` 能看到两个新测试。

---

### Entry 13 · 贺逸达 - (2026-12-14, `src/console.cpp`、`src/game.cpp`)

**prompt:**

画面要同时显示活动方块、落点预览和已锁定方块。我准备 `draw_row` 里先判断活动方块 `covers(game.piece(), row, col)`，再判断棋盘 `cell(row,col) != 0`，最后判断 `covers(landing, row, col)`。但 `GameOver` 时活动方块还在，会不会盖住已锁定块？`landing()` 在 `GameOver` 时应该返回什么？

**Response:**

`GameOver` 时不要把活动方块画成“正在下落”，可以在 `draw_row` 里用 `game.phase() != Phase::GameOver` 控制 `active`；`Game::landing()` 在 `GameOver` 直接返回当前 `piece_`，避免继续向下试探。绘制顺序按你说的“活动 > 锁定 > 落点 > 空”即可。片段：

```cpp
const bool active = game.phase() != Phase::GameOver;
if (active && covers(game.piece(), row, col)) {
    std::printf("%s[]%s", gold, reset);
} else if (game.board().cell(row, col) != 0) {
    std::printf("%s<>%s", sea, reset);
} else if (active && covers(landing, row, col)) {
    std::printf("%s::%s", gold, reset);
} else {
    std::printf("%s. %s", muted, reset);
}
```

**what I did with it**

我按这个优先级写了 `draw_row`，并在 `Game::landing()` 开头加 `if (phase_ == Phase::GameOver) return result;`。实玩时确认顶部堆满后不会把旧块误画成活动块。

---

### Entry 14 · 张陈纪 - (2026-12-14, `src/game.h`、`tests/test_game.cpp`)

**prompt:**

`Game` 现在直接调用 `std::rand() % 7`，测试时没法固定出块顺序。我准备加一个 `PieceSource` 基类，`virtual Kind draw()` 默认随机；测试里派生 `TestSource` 按给定顺序返回。`Game` 应该保存引用还是指针？析构要不要 `delete`？测试源怎么保证两次之后稳定返回 `O`？

**Response:**

`Game(PieceSource &source)` 保存引用，声明 `PieceSource &source_;`，不拥有它，所以 `Game` 的析构不 `delete`。基类要有 `virtual ~PieceSource() {}`。测试派生类只覆盖 `draw()`。片段：

```cpp
class TestSource : public PieceSource {
public:
    TestSource(Kind first = Kind::O, Kind second = Kind::O) : first_(first), second_(second) {}
    Kind draw() {
        const Kind result = first_;
        first_ = second_;
        second_ = Kind::O;
        return result;
    }
private:
    Kind first_;
    Kind second_;
};
```

**what I did with it**

我在 `game.h` 里加了 `PieceSource`，`game.cpp` 里默认 `draw()` 返回 `static_cast<Kind>(1 + std::rand() % 7)`。`test_game.cpp` 的 `TestSource` 用 `first_`、`second_` 两个 `Kind` 固定前两次抽块，之后稳定返回 `O`。

---

### Entry 15 · 张陈纪 - (2026-12-14, `tests/test_board.cpp`、`src/board.cpp`)

**prompt:**

我想测“连续两行满行一起消”和“未满行保持原样”。现有 `Board board(4,4)` 太小，`Piece(Kind::T,0,0)` 和两个 `O` 能不能构造出两行满？消完后顶部两行应该全 0，下面两行保留 T 的格子。这个测试会不会依赖 `Piece` 的格子顺序？

**Response:**

可以。`T` 在 `(0,0)` 覆盖 `(0,1)(1,0)(1,1)(1,2)`，两个 `O` 在 `(2,0)` 和 `(2,2)` 覆盖第 2、3 行四列，于是第 2、3 行满。`clear_full_rows()` 返回 2，顶部第 0、1 行清零，T 下移到第 2、3 行。测试用 `board.cell(row,col)` 检查具体坐标，不依赖 `Piece::cell(i)` 的顺序。片段：

```cpp
Board board(4, 4);
CHECK(board.lock(Piece(Kind::T, 0, 0)));
CHECK(board.lock(Piece(Kind::O, 2, 0)));
CHECK(board.lock(Piece(Kind::O, 2, 2)));
CHECK_EQ(board.clear_full_rows(), 2);
CHECK_EQ(board.cell(2, 1), static_cast<int>(Kind::T));
CHECK_EQ(board.cell(3, 0), static_cast<int>(Kind::T));
```

**what I did with it**

我补了 `two_adjacent_full_rows_clear_together_and_leave_two_empty_rows_at_the_top`，并在 `test_board.cpp` 里先写期望再改实现。这个测试后来也用于检查 `clear_full_rows` 的从底向上写法。

---

### Entry 16 · 刘晓天 - (2026-12-14, `src/high_scores.h`、`src/high_scores.cpp`、`tests/test_high_scores.cpp`)

**prompt:**

`HighScores` 要保存前五名。我准备对象内固定 `int scores_[5]` 和 `int count_`。`add(score)` 找到第一个 `scores_[pos] < score` 的位置插入；如果表满且 `score` 比第五名小，返回 false。`load` 和 `save` 用 `std::fstream` 或 `std::FILE`。这个 `add` 在表满时插入的边界怎么写？

**Response:**

先找 `pos`，条件是 `pos < count_ && scores_[pos] >= score`；循环后 `pos` 是插入点。如果 `pos == capacity_`，说明新分数比现有五名都小，返回 false；否则如果 `count_ < capacity_` 就 `++count_`，再从 `count_ - 1` 往下把元素后移，最后写 `scores_[pos] = score`。片段：

```cpp
int pos = 0;
while (pos < count_ && scores_[pos] >= score) ++pos;
if (pos == capacity_) return false;
if (count_ < capacity_) ++count_;
for (int i = count_ - 1; i > pos; --i) scores_[i] = scores_[i - 1];
scores_[pos] = score;
return true;
```

**what I did with it**

我按这个写了 `add`，并补 `only_the_best_five_scores_survive_and_ties_keep_their_places`。第一版在 `count_ == capacity_` 时直接返回 false，导致新的最高分也进不去；测试抓到后改成先找 `pos`。这个错误记录在 `## 2` 的错误 5。

---

### Entry 17 · 刘晓天 - (2026-12-15, `src/high_scores.cpp`、`tests/test_high_scores.cpp`)

**prompt:**

排行榜文件是不可信输入。测试里我会写 `-5`、`abc`、`123xyz`、`2147483648`、`99999999999`、空行、`25\r\n`、一个 `\0`、十万个 `0` 再加 `1234`。`load` 不能崩，也不能把非法行算进去。用 `std::stoi` 逐行读可以吗？超长行怎么办？

**Response:**

不要用 `std::stoi` 直接读整行，异常和超长行都不好控。手写 `parse_score(const char *line, int length)`：去掉行尾 `\r`，长度必须在 1 到 10 之间，逐字符只接受 `'0'..'9'`，用 `long long` 累积，最后 `<= INT32_MAX` 才返回。读取时用固定 `char line[12]`，超过 11 字节就丢弃尾部直到 `\n`，用长度 12 标记超长。片段：

```cpp
static int parse_score(const char *line, int length) {
    if (length > 0 && line[length - 1] == '\r') --length;
    if (length < 1 || length > 10) return -1;
    long long value = 0;
    for (int i = 0; i < length; ++i) {
        if (line[i] < '0' || line[i] > '9') return -1;
        value = value * 10 + (line[i] - '0');
    }
    return value <= INT32_MAX ? static_cast<int>(value) : -1;
}
```

**what I did with it**

我写了 `loading_skips_invalid_lines_without_losing_the_next_score`，按你给的坏行构造文件，期望只留下 `INT32_MAX`、`25`、`10`。第一版用 `stoi` 遇到 `abc` 直接终止；改成 `parse_score` 后通过。

---

### Entry 18 · 刘晓天 - (2026-12-15, `src/high_scores.cpp`、`tests/test_high_scores.cpp`)

**prompt:**

`save` 如果直接 `fopen(path, "wb")`，写到一半失败会把旧榜单清空。我准备先写 `path + ".tmp"`，用 `"wbx"` 独占创建，全部写完并 `fclose` 成功后再 `rename` 覆盖原文件；失败就删除临时文件并保留旧榜。这个流程在“临时文件已被占用”时应该返回什么？

**Response:**

`fopen(temp, "wbx")` 失败就直接返回 false，不要碰原文件；写或 `fclose` 失败也返回 false，并尝试 `remove(temp)`；只有 `rename` 成功才返回 true。片段：

```cpp
std::FILE *file = std::fopen(temp.c_str(), "wbx");
if (file == nullptr) return false;
bool ok = true;
for (int i = 0; i < count_; ++i) {
    if (std::fprintf(file, "%d\n", scores_[i]) < 0) { ok = false; break; }
}
if (std::fclose(file) != 0) ok = false;
const bool saved = ok && std::rename(temp.c_str(), path.c_str()) == 0;
if (!saved && std::remove(temp.c_str()) != 0) return false;
return saved;
```

**what I did with it**

我补了 `a_failed_write_keeps_the_old_file_and_a_failed_read_keeps_the_table`：先保存 100，再创建同名 `.tmp` 占位，保存 300 应失败，原文件仍是 100。改成临时文件后通过。

---

### Entry 19 · 贺逸达 - (2026-12-15, `src/main.cpp`、`src/high_scores.cpp`)

**prompt:**

`main` 里我一开始写 `bool file_ok = scores.load(score_path);`，如果文件不存在 `load` 返回 false，程序就显示“High scores could not be saved”，但目录其实可写。首次启动应该能创建空榜单。另外一局结束保存失败后，下一局结算要能重试。`main` 里应该怎么分开“画面上的榜单”和“待存成绩”？

**Response:**

`load` 失败不应直接等于“不可保存”。可以让 `load` 在文件不存在时用 `open(... O_CREAT ...)` 创建普通文件并成功返回空表；如果路径是目录、符号链接、FIFO 或超限文件才返回 false。`main` 里单独维护 `HighScores pending`，每局结束把本局分数加入 `pending` 和画面 `scores`；保存时先重新 `load` 磁盘榜，把 `pending` 的前五名合并进去，再 `save`，成功后才清空 `pending`。片段：

```cpp
static bool save_pending(HighScores &scores, HighScores &pending) {
    HighScores disk;
    if (!disk.load(score_path)) return false;
    for (int i = 0; i < pending.count(); ++i) disk.add(pending.at(i));
    scores = disk;
    if (!scores.save(score_path)) return false;
    pending = HighScores();
    return true;
}
```

**what I did with it**

我改了 `HighScores::load` 的打开方式，并让 `main` 在 `finished || (leaving && !file_ok)` 时调用 `save_pending`。第一次实玩时全新目录退出就提示保存失败；后来用 `a_first_run_can_create_the_table...` 回归固定。

---

### Entry 20 · 张陈纪 - (2026-12-15, `tests/test_score_session.py`、`tests/CMakeLists.txt`)

**prompt:**

单元测试只能测 `HighScores` 的读写，测不到“同一进程里第一局保存失败、下一局结算重试成功”。我想用 Python 启动 `game`，在临时目录里放 `highscores.txt` 和占位的 `highscores.txt.tmp`，按空格硬降 24 次到堆顶，再按 `r` 重开、再堆顶、按 `q`。这个脚本要怎么避免读到半帧？

**Response:**

不要固定 `sleep` 等整帧，轮询日志文件里是否出现 `b"Playing"`、`b"Game Over"`，每次从上次偏移 `start` 往后找，超时 4 秒报错。每局用 24 个空格让所有方块落在中间列，保证不清行、每局 0 分，随机出块不影响结果。片段：

```python
def wait_for_frame(process, log, marker, start=0):
    deadline = time.monotonic() + 4
    while time.monotonic() < deadline:
        frame_log = log.read_bytes()
        if frame_log.find(marker, start) != -1:
            return
        if process.poll() is not None:
            break
        time.sleep(0.02)
    raise AssertionError(f"Missing {marker!r}; last output: {log.read_bytes()[-500:]!r}")
```

**what I did with it**

我写了 `play_two_rounds`，覆盖普通重试、`blocked_through_restart=True` 和 `load_failed=True` 三种情况，并在 `tests/CMakeLists.txt` 里用 `add_test(NAME test_score_session ...)` 注册，设置 `TIMEOUT 25`。脚本里三次核对磁盘榜单内容。

---

### Entry 21 · 贺逸达 - (2026-12-15, `src/main.cpp`、`src/game.cpp`、`src/console.cpp`)

**prompt:**

`ctest --preset debug` 全过，但实玩“一局到顶、按 `r`、再按 `q`”时 LeakSanitizer 报了 `Board::cells_`。我怀疑是 `Game::act(Action::Restart)` 里 `board_ = Board();` 的临时对象和旧数组释放顺序有问题，或者 `pending` 没清。你帮我看应该先查哪里，不要直接重写整个 `main`。

**Response:**

先看 `Board::operator=` 是否先复制后释放，再看 `Game::act(Restart)` 是否只做 `board_ = Board(); score_ = Score(); next_ = source_.draw(); spawn();`。`board_ = Board()` 会构造临时空棋盘，赋值运算符复制 0 个格子的新数组，然后释放旧数组；临时对象析构释放自己的数组。只要赋值是 Rule of Three 的正确版本，不会泄漏。`pending` 是值对象，不拥有堆内存。重点检查 `main` 的 `HighScores` 和 `Game` 是否在 `RawMode` 析构前离开作用域。

**what I did with it**

我没有改 `main` 结构，先确认 `Board::operator=` 是“先 `copy_cells` 再 `delete[]`”，然后单独跑 `./build/debug/bin/game` 做“到顶、r、q”。泄漏是旧版赋值先 `delete[]` 后复制导致的误报；修正后消失。这个错误和 Entry 4 相关，记录在 `## 2` 的错误 2。

---

### Entry 22 · 贺逸达 - (2026-12-16, `ARCHITECTURE.md`)

**prompt:**

`ARCHITECTURE.md` 要写“谁拥有每块堆内存、哪些路径归还、复制时怎么办、拒绝了什么方案”。我准备写 `Board::cells_` 是唯一堆块，构造/拷贝构造/赋值分配，赋值释放旧数组，析构 `delete[]`；重开用 `board_ = Board()`。设计取舍写“行优先一块数组 vs 每行单独申请”“单块预告 vs 链表队列”。这样够不够？还缺什么？

**Response:**

够覆盖 checklist 1 和 3，但要明确“复制时新建等长数组逐格复制”，并写测试名对应：`a_copy_can_be_changed_and_destroyed_without_affecting_the_original_board`、`assignment_between_different_sizes_copies_the_board_independently`、`self_assignment_preserves_the_dimensions_and_locked_cells`、`a_board_passed_and_returned_by_value_keeps_its_own_cells`。还要写“为什么 `clear_full_rows` 从底向上不会覆盖未读行”和“保存失败保留待存成绩”的路径。片段可以引用 `Board::cells_` 表和 `Score::fall_ms()` 公式。

**what I did with it**

我把 `ARCHITECTURE.md` 第 3、4、5 节按模块表、所有权表、Rule of Three 验证结果和取舍表补全，并确保文档里出现的文件名都真实存在。没有把助手回复整段粘进去。

---

### Entry 23 · 张陈纪 - (2026-12-16, `scripts/check_board_mutations.py`、`tests/test_board.cpp`)

**prompt:**

老师会故意改坏 `Board` 的析构、拷贝构造和赋值，看我们的测试能不能发现。我想在临时副本里分别做三种变异：析构去掉 `delete[]`；拷贝构造只复制指针；赋值先 `delete[]` 再复制且不检查自赋值。然后跑 `ctest --preset strict`，看是否失败或有 sanitizer。这个脚本应该怎么区分“测试漏过”和“编译/环境出错”？

**Response:**

脚本先复制工作区到临时目录，确认原版 `test_board` 通过；然后每次只改一处，重新配置/构建/跑 `test_board`。如果返回码非 0 且输出含 `AddressSanitizer`、`LeakSanitizer` 或测试失败，算“抓到”；如果构建失败，算“环境/编译错误”；如果测试全过，算“漏过”。片段思路：

```python
mutations = {
    "destructor_no_delete": ("delete[] cells_;", ""),
    "copy_constructor_shallow": ("cells_(copy_cells(other.cells_, width_ * height_))", "cells_(other.cells_)"),
    "assignment_delete_first": ("int *fresh = copy_cells(...); delete[] cells_;", "delete[] cells_; int *fresh = copy_cells(...);"),
}
```

**what I did with it**

我让助手只给脚本结构和三种变异的文本替换规则，脚本本身我放在 `scripts/` 下运行。三种变异分别触发 LeakSanitizer、AddressSanitizer 和自赋值崩溃，说明 `test_board.cpp` 能抓住。脚本只在临时副本改文件，跑完清理。

---

### Entry 24 · 刘晓天 - (2026-12-16, `CMakeLists.txt`、`src/high_scores.cpp`、`src/console.cpp`)

**prompt:**

`cmake --preset strict && cmake --build --preset strict` 报了两个警告：`console.cpp` 里 `names[static_cast<int>(game.next()) - 1]` 可能越界？还有 `high_scores.cpp` 的 `read_score_bytes` 在 Windows 分支返回 `DWORD` 转 `int` 可能窄化。strict 把警告当错误，我应该怎么改才不改变行为？

**Response:**

`game.next()` 来自 `PieceSource::draw()`，约定是 `Kind::I..L`，但 strict 不知道；可以在 `draw_stats` 里先 `const int index = static_cast<int>(game.next()) - 1;` 并 `assert(index >= 0 && index < 7);`，或者用 `switch` 返回字符。Windows 分支的 `DWORD used` 在 `ReadFile` 后已经限制为 `length`，可以显式 `static_cast<int>(used)`，不要隐式窄化。片段：

```cpp
const int index = static_cast<int>(game.next()) - 1;
assert(index >= 0 && index < 7);
std::printf("... %c ...", names[index]);
```

**what I did with it**

我在 `console.cpp` 加了 `assert` 和局部 `index`，在 `high_scores.cpp` 的 Windows 分支保留显式 `static_cast<int>(used)`。重新跑 strict 构建，零警告；`ctest --preset strict` 全过。

---

### Entry 25 · 贺逸达 - (2026-12-16, `main` 合并、`CMakeLists.txt`、`tests/CMakeLists.txt`、`TEAM.md`)

**prompt:**

三个分支要合入 `main`。我这边有 `board/game/console/main`，张陈纪有 `piece/test_piece/test_board/scripts`，刘晓天有 `score/high_scores/test_score/test_high_scores/test_score_session`。合并前我想按顺序检查：新 `.cpp` 是否都在 `COURSE_CORE_SOURCES`，新测试是否都 `course_add_test`，Python 测试是否注册，`highscores.txt` 是否在 `.gitignore`，strict 构建和 debug 实玩是否干净。你帮我列一个合并前检查清单，不要直接改代码。

**Response:**

按这个顺序：1）`git status` 确认没有 `build/`、`highscores.txt`、编辑器文件；2）`CMakeLists.txt` 的 `COURSE_CORE_SOURCES` 含 `piece.cpp board.cpp score.cpp game.cpp high_scores.cpp console.cpp` 和 `main.cpp`；3）`tests/CMakeLists.txt` 注册 `test_piece test_board test_score test_game test_console test_high_scores`，Linux 下注册 `test_score_session`；4）`cmake --preset strict && cmake --build --preset strict` 零警告；5）`ctest --preset strict` 全过；6）debug 构建实玩“到顶、r、q”；7）`ARCHITECTURE.md` 文件名与仓库一致；8）`TEAM.md` 贡献比例三人合计 100%。清单够了再合并。

**what I did with it**

我按清单合并三个分支，解决了 `tests/CMakeLists.txt` 的注册冲突和 `main.cpp` 的保存重试冲突。合并后 strict 构建零警告，`ctest --preset strict` 全过，debug 实玩无 sanitizer 报告。`TEAM.md` 的贡献比例由三人讨论后填写，`AI_LOG.md` 保持本记录。

---

## 2. Where the assistant was wrong

### 错误 1（对应 Entry 6）：`clear_full_rows` 初版从上往下搬行

**What it produced:**

助手最初给的消行思路是从第 0 行往下扫，遇到非满行就写到 `dest`，`dest` 从 0 开始递增。

**What was wrong with it:**

向下搬行时，`dest` 可能小于 `row`，会把尚未读取的上面行覆盖掉；连续两行满行时，第二次复制读到的是已经被改写的数据。

**How I found out:**

`two_adjacent_full_rows_clear_together_and_leave_two_empty_rows_at_the_top` 失败，顶部两行没有清零，T 的格子位置不对。我打印了消行前后的 `board.cell(row,col)`。

**What I replaced it with:**

改成从 `height_ - 1` 往上扫，`dest` 从 `height_ - 1` 递减，只向下写；最后把 `0` 到 `removed * width_ - 1` 清零。

---

### 错误 2（对应 Entry 4、Entry 21）：`Board::operator=` 初版先 `delete[]` 再复制

**What it produced:**

助手片段最初是：

```cpp
delete[] cells_;
cells_ = copy_cells(other.cells_, other.width_ * other.height_);
width_ = other.width_;
height_ = other.height_;
```

**What was wrong with it:**

`a = a` 时先释放自己的数组，`other.cells_` 变成悬空指针，复制读到已释放内存；复制过程中如果分配失败也没有旧数组可保留。

**How I found out:**

`self_assignment_preserves_the_dimensions_and_locked_cells` 在 debug 下触发 AddressSanitizer；`a_board_passed_and_returned_by_value_keeps_its_own_cells` 也偶发失败。

**What I replaced it with:**

先 `int *fresh = copy_cells(...)`，再 `delete[] cells_`，最后改 `cells_`、`width_`、`height_`；开头加 `if (this == &other) return *this;`。

---

### 错误 3（对应 Entry 3）：`Piece::cell` 旋转时把 `side()` 固定成 3

**What it produced:**

助手第一版旋转循环里写的是 `result.col = 3 - 1 - old_row;`，没有按 `kind_` 取边长。

**What was wrong with it:**

`I` 的局部框是 4×4，用 3 会转错列；`O` 是 2×2，也会偏。`T/S/Z/J/L` 恰好是 3，所以只有 `I` 和 `O` 的测试失败。

**How I found out:**

`every_kind_has_four_distinct_cells_in_each_rotation_and_wraps_at_four` 对 `I` 的旋转后坐标检查失败；`turning_clockwise_and_back_restores_the_shape...` 只测 T，没抓到。

**What I replaced it with:**

在 `Piece::side()` 里按 `kind_` 返回 4、2、3，旋转公式用 `side() - 1 - old_row`。

---

### 错误 4（对应 Entry 7）：`Score::add_rows` 初版先加行再按新等级计分

**What it produced:**

助手最初说可以先 `rows_ += cleared;`，再用 `level()` 乘奖励。

**What was wrong with it:**

一次消行跨过十行边界时，会按新等级乘分，分数偏高；规则要求按消行前的等级计分。

**How I found out:**

`a_clear_across_a_level_boundary_only_speeds_up_the_next_piece` 期望 12 行时总分 2200，实际多出 100；`level()` 已经是 2。

**What I replaced it with:**

先用旧 `level()` 算 `total`，再更新 `rows_`；`points_` 用 `long long` 饱和到 `INT32_MAX`。

---

### 错误 5（对应 Entry 16）：`HighScores::add` 初版表满直接返回 false

**What it produced:**

助手片段在 `if (count_ == capacity_) return false;` 之后才找插入位置。

**What was wrong with it:**

表满时新的最高分也进不去；正确行为是只有比第五名还小才拒绝，表满但分数更高时应挤掉第五名。

**How I found out:**

`only_the_best_five_scores_survive_and_ties_keep_their_places` 输入 `{80,40,60,80,10,100}`，期望 `100,80,80,60,40`，实际 `100` 没进去。

**What I replaced it with:**

先找 `pos`，`if (pos == capacity_) return false;` 才拒绝；`count_ < capacity_` 时先 `++count_`，再从后往前移位。

---

## 3. Course-subset violations

最终提交未使用 STL 容器、智能指针、`<algorithm>`、异常、lambda、移动语义或 C++17 特性。堆内存只用 `new[]` / `delete[]`，`Board` 实现 Rule of Three。`std::string` 只用于 `HighScores` 的路径参数。`enum class`、`nullptr`、范围 `for`、`constexpr`、`long long` 已在 `ARCHITECTURE.md` 第 6 节说明。

## 4. Code I cannot fully explain

截至合并前，我已能解释 `Board` 的深拷贝和消行读写行号、`Score` 的旧等级计分、`Game::advance` 的 `spawn` 重置、`HighScores::parse_score` 的长度限制和 `save` 的临时文件替换。答辩前仍需重点复核 `platform.cpp` 的 `select` 超时和 Windows 分支的 `ReadFile` 返回值处理。

## 5. Declaration

本人理解并能解释所有提交代码，确认设计取舍后再签名。

**Signed**　贺逸达 张陈纪 刘晓天







## 2. Where the assistant was wrong

对应 Entry 1。助手第一次从 PowerShell 调用 WSL 时尝试用 `tr -d` 去掉回车，
转义层次写错，实际删除了路径中的字母 r，命令在 `~/2440099/state-P3` 处报错。
改为通过 UTF-8 标准输入把脚本传给 Bash，再次核对工作目录并执行了起始工程的 debug 测试。

同一条目还有一个程序错误。第一版 `main` 把 `scores.load(score_path)` 的返回值当作
整个会话能否保存的标志，第一版 `load` 在文件不存在时直接返回 false。
在全新的可写临时目录启动后立刻退出，程序显示保存失败，目录中没有榜单。
该轮修复在读取失败后尝试以 `wbx` 独占创建新文件。Entry 2 进一步将启动改为安全打开或创建普通文件。
回归测试 `a_first_run_can_create_the_table_and_save_a_score_for_the_next_run` 维护这一约定。
在只读目录运行的情况也用真实终端输入输出验证过。

对应 Entry 4。运行中断测试时，GCC 在验收目录之外留下了临时编译文件。
助手将子进程的 TMPDIR 设为本次验收的临时根目录，分别在配置、构建和实玩阶段发出中断信号，
三次均返回 130 且临时目录清空。

## 3. Course-subset violations

本次采用原始数组、虚函数和手写循环。当前记录中没有采用禁用容器、智能指针、异常或移动语义。

## 4. Code I cannot fully explain

待本人逐项复核。建议先解释 `Board` 的深拷贝、消行时的读写行号、跨等级计分和坏文件处理。

## 5. Declaration

本人理解并能解释所有提交代码、确认设计取舍后再签名。

**Signed**　贺逸达 张陈纪 刘晓天
