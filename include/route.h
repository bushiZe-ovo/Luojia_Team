#pragma once
#include "algorithm.h"

// 一段表示连续同向行走的若干步。
struct Segment {
    std::string direction;
    int length;
    Point end;
};

std::vector<Segment> splitRoute(const std::vector<Point>& path);
void routeMenu(Map& map, Method method);

// 返回值下标 i 对应封闭原路线第 i+1 步。-1 为断路。
std::vector<int> scanRoute(const Map& map, const Result& route, Method method);
