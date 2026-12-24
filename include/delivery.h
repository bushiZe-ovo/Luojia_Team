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

Result pathBetween(const Map& m, Point from, Point to, Method method);
Comparison planTour(const Map& m, int from, const std::vector<int>& to, Method method);
void deliveryMenu(const Map& m, Method method);
