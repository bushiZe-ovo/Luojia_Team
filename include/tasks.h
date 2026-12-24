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
