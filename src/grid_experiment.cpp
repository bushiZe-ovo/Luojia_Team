// AI 参考实现。用相同的随机地图检验三种搜索，不在计时区间内画图。
#include "experiment.h"
#include <chrono>
#include <random>
#include <iomanip>
#include <sstream>
using namespace std;

namespace {
struct SearchTotals {
    int visits=0;
    long long nanos=0;
};

Map sample(int side,int percent,mt19937& rng) {
    Map m(side,side);
    m.start={0,0};
    m.goal={side-1,side-1};
    for (int y=0;y<side;++y) {
        for (int x=0;x<side;++x) {
            Point p{x,y};
            if (p==m.start || p==m.goal) continue;
            if (int(rng()%100)<percent) m.cells[y][x]='X';
        }
    }
    return m;
}

Result measure(const Map& m,Method method,SearchTotals& totals) {
    using namespace chrono;
    auto start=steady_clock::now();
    Result result=search(m,method);
    auto end=steady_clock::now();
    totals.nanos+=duration_cast<nanoseconds>(end-start).count();
    totals.visits+=int(result.visited.size());
    return result;
}

bool compareSample(const Map& m,SearchTotals totals[],int& reached,int& distance) {
    Result bfs=measure(m,BFS,totals[BFS]);
    if (bfs.steps()>=0) {
        if (!validPath(m,bfs)) return false;
        ++reached;
        distance+=bfs.steps();
    }
    for (Method method : {ASTAR,DIJKSTRA}) {
        Result current=measure(m,method,totals[method]);
        if (current.steps()!=bfs.steps()) return false;
        if (current.steps()>=0 && !validPath(m,current)) return false;
    }
    return true;
}
}

bool gridExperiment(ostream& out) {
    const int repeats=20;
    mt19937 rng(20261216);
    ostringstream table;
    table << "\n四、随机网格实验   固定种子 20261216，每行 " << repeats << " 张地图\n"
          << "从左上角到右下角，障碍概率仅作用于其余格子。\n"
          << "步数只统计可达样本。搜索节点和耗时按全部样本求平均，耗时单位为微秒。\n"
          << "  边长   障碍   可达   平均步数   A*节点  BFS节点  Dij节点"
          << "    A*耗时   BFS耗时   Dij耗时\n"
          << fixed << setprecision(1);
    for (int side : {20,50,100,200}) {
        for (int percent : {10,20,30,40}) {
            SearchTotals totals[3];
            int reached=0,distance=0;
            for (int i=0;i<repeats;++i) {
                Map m=sample(side,percent,rng);
                if (!compareSample(m,totals,reached,distance)) {
                    out << "网格校验失败，边长 " << side << "，障碍概率 "
                        << percent << "%，样本 " << i+1 << '\n';
                    return false;
                }
            }
            table << setw(6) << side << setw(6) << percent << '%'
                  << setw(7) << reached << setw(11);
            if (reached) table << double(distance)/reached;
            else table << "--";
            for (Method method : {ASTAR,BFS,DIJKSTRA})
                table << setw(9) << double(totals[method].visits)/repeats;
            for (Method method : {ASTAR,BFS,DIJKSTRA})
                table << setw(10) << double(totals[method].nanos)/1000/repeats;
            table << '\n';
        }
    }
    out << table.str();
    return true;
}
