# 正确性测试补充记录

## 本次修改范围

仅修改 `test/correctness_test.cpp`，未修改迷宫生成、求解和 GUI 的业务实现。

## 新增与修复内容

1. `checkSteps()` 先验证 `Direction` 枚举值是否在 0～3 范围内，再访问方向偏移数组，避免非法方向导致数组越界。
2. 不再跳过 1×1 迷宫的求解测试，四种求解算法均验证 `start == end`。
3. 增加较大迷宫中 `start == end` 的测试，验证算法立即结束。
4. 增加终点不可达测试，验证不抛异常、路径为空、访问记录只包含起点。
5. 增加非矩形迷宫和零列迷宫的异常处理测试。
6. 增加非法求解算法枚举值和非法生成算法枚举值测试。
7. 增加 `generateMaze()` 与 `generateMazeWithSteps()` 在相同算法、尺寸、种子和环路比例下结果一致的测试。
8. 增加生成失败时 `generateMazeWithSteps()` 清空旧拆墙记录的测试。

## 测试环境

- 编译器：GCC 14.2.0
- 语言标准：C++17
- 普通构建参数：`-O2 -Wall -Wextra -Wpedantic -Wconversion`
- 附加检查：AddressSanitizer + UndefinedBehaviorSanitizer
- 测试对象：独立的 `correctness_test`，链接 `maze_generator.cpp` 和 `maze_solver.cpp`；未构建 Qt GUI 主程序。

## 测试结果

- 生成迷宫数：3,374
- 检查次数：8,330,218
- 失败次数：0
- 普通构建：`ALL PASSED`，退出码 0
- ASan/UBSan 构建：`ALL PASSED`，退出码 0

## 说明

以上结果仅说明本次上传源码在当前 GCC/Linux 测试环境下通过这些测试。尚未在 Windows/MSVC、Qt GUI 和 WebAssembly 环境重新运行；不同标准库的随机数实现也不保证跨平台生成完全相同的迷宫。
