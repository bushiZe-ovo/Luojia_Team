#pragma once
#include "robot.h"

struct Metrics {
    int done=0;
    int failed=0;
    int cancelled=0;
    int totalMoves=0;
    int lastArrival=0;
    int totalWait=0;
    int highWait=0;
    int highDone=0;
    int busyTicks=0;
    int waitTicks=0;
    int chargeTicks=0;
};

Metrics summarize(const Fleet& sim);
std::vector<Task> experimentTasks();
struct Trial {
    Policy policy;
    int count;
    int rounds;
    int conflicts;
    Metrics metrics;
};

bool experiments(const Map& m,std::ostream& out,std::vector<Trial>* rows=nullptr);
bool saveChart(int campus,const std::vector<Trial>& rows);
bool gridExperiment(std::ostream& out);
void experimentMenu(const Map& m);

// 等待分布：只统计已送达订单，等待 = 分配轮次 - 创建轮次。
// priority 为 1~3 时只取该优先级，传 0 表示全部优先级。
std::vector<int> groupWaits(const Fleet& sim, int priority = 0);
// 最近秩百分位：把等待升序排列后取第 ceil(p*n) 个；空组返回 -1。
int waitPercentile(std::vector<int> waits, double p);
struct DelayRow {
    std::string label;
    int count = 0;
    int mean10 = 0;   // 平均等待 ×10，四舍五入，便于不走浮点比较
    int median = -1;
    int p90 = -1;
    int longest = -1;
};
std::vector<DelayRow> compareDelays(const std::vector<Fleet>& runs);
void printDelays(std::ostream& out, const std::vector<Fleet>& runs);
