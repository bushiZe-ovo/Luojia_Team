#pragma once
#include "map.h"

enum Method { ASTAR, BFS, DIJKSTRA };
const std::string names[] = {"A*", "BFS", "Dijkstra"};

struct Result {
    std::vector<Point> path;     // 包含首尾。空路径代表不可达
    std::vector<Point> visited;  // 按实际出队处理的顺序记录
    int steps() const { return int(path.size()) - 1; }
};

Result search(const Map& m, Method method);
bool validPath(const Map& m, const Result& result);
