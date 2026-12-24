#pragma once
#include "algorithm.h"

struct Tour {
    std::vector<int> order;       // 地点编号，第一项为取件点
    std::vector<int> legs;
    int distance = -1;
};

struct Comparison {
    Tour greedy;
    Tour exact;
    int tried = 0;
    std::string error;
};

// 限时多站配送：每个送达点有开放轮 open 与关闭轮 close，可早到等待，不可迟到。
struct StopWindow {
    int place = 0;
    int open = 0;
    int close = 0;
};

struct TimedTour {
    Tour tour;
    std::vector<int> arrivals;  // 与 tour.order 一一对应，取件点到达时间为 0
    int finish = -1;            // 最后一站离开时间，不可行时为 -1
    int conflictPlace = -1;     // 全部顺序均不可行时，最早冲突的送达点
    int conflictArrival = -1;
    int conflictClose = -1;
    std::string error;
};

Result pathBetween(const Map& m, Point from, Point to, Method method);
Comparison planTour(const Map& m, int from, const std::vector<int>& to, Method method);
std::string validateWindows(const std::vector<StopWindow>& windows, int from);
bool scheduleStops(const Tour& tour, const std::vector<StopWindow>& windows,
                   std::vector<int>& arrivals, int& finish, int& badPlace,
                   int& badArrival, int& badClose);
TimedTour chooseTimedTour(const Map& m, int from, const std::vector<StopWindow>& windows,
                          Method method);
void deliveryMenu(const Map& m, Method method);
