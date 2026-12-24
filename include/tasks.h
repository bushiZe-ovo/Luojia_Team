#pragma once
#include "algorithm.h"
#include <iosfwd>

// AI 参考实现。地点编号与控制台一致，从 1 开始。
struct Task {
    int id;
    int from;
    int to;
    int goods;
    int priority = 2;
    int release = 0;
};

struct TaskStats {
    int reachable = 0;
    int closed = 0;
    int noPath = 0;
    int totalSteps = 0;
};

struct Impact {
    int same = 0;        // 最短步数不变，实际经过的格子可能不同
    int longer = 0;
    int cutOff = 0;
    int alreadyBlocked = 0;
};

// 批量导入的一行：line 为源文件中的物理行号，action 为 新增/更新/错误。
struct ImportRow {
    int line = 0;
    Task task{};
    std::string action;
    std::string message;
};

struct MergeStats {
    int added = 0;
    int updated = 0;
    int errors = 0;
    int total() const { return added + updated + errors; }
};

int taskIndex(const std::vector<Task>& tasks, int id);
std::string taskError(const std::vector<Task>& tasks, Task item, int skip = -1);
bool readTasks(std::istream& in, std::vector<Task>& tasks, int campus = 1);
bool loadBook(std::vector<Task>& tasks, int campus = 1);
void writeTasks(std::ostream& out, const std::vector<Task>& tasks, int campus = 1);
bool useTask(Map& m, Task item);
TaskStats batchPlan(const Map& m, const std::vector<Task>& tasks, Method method,
                    std::ostream& out);
void taskMenu(Map& m, Method method);
Impact compareRoads(const Map& before, const Map& after, const std::vector<Task>& tasks,
                    Method method, std::ostream& out);

// 批量导入：每行 6 个整数（编号 取件 送达 物品 优先级 创建轮），空行和 # 注释忽略。
// parseOrderRows 只做语法与取值范围检查，空输入返回 false。
bool parseOrderRows(std::istream& in, std::vector<ImportRow>& rows);
// 在当前任务簿上预演导入：逐行标出新增、更新或错误（附行号），不修改任务簿。
MergeStats previewMerge(const std::vector<Task>& tasks, std::istream& in,
                        std::vector<ImportRow>& rows);
// 仅当没有任何错误行时，把全部新增与更新写入任务簿；有错误时返回 false 且不修改。
bool commitMerge(std::vector<Task>& tasks, const std::vector<ImportRow>& rows);
void printMergePreview(std::ostream& out, const std::vector<ImportRow>& rows,
                       const MergeStats& stats);
