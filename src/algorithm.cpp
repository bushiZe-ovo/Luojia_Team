#include "algorithm.h"
#include <algorithm>
#include <queue>
#include <cstdlib>
using namespace std;

const Point directions[] = {{1,0},{0,1},{-1,0},{0,-1}};

int manhattan(Point a, Point b) {
    return abs(a.x-b.x) + abs(a.y-b.y);
}

// 从终点沿前驱一直回到起点，再反转。
vector<Point> restore(const Map& m, const vector<vector<Point>>& parent) {
    vector<Point> path;
    Point p = m.goal;
    while (!(p==m.start)) {
        path.push_back(p);
        p = parent[p.y][p.x];
    }
    path.push_back(m.start);
    reverse(path.begin(),path.end());
    return path;
}

// 每步代价相同，先入先出的队列按距离逐层扩展。
Result breadthFirst(const Map& m) {
    Result result;
    vector<vector<bool>> seen(m.height,vector<bool>(m.width,false));
    vector<vector<Point>> parent(m.height,vector<Point>(m.width));
    queue<Point> q;
    q.push(m.start);
    seen[m.start.y][m.start.x] = true;
    while (!q.empty()) {
        Point p = q.front();
        q.pop();
        result.visited.push_back(p);
        if (p==m.goal) {
            result.path = restore(m,parent);
            break;
        }
        for (Point d : directions) {
            Point next{p.x+d.x,p.y+d.y};
            if (!m.open(next) || seen[next.y][next.x])
                continue;
            seen[next.y][next.x] = true;
            parent[next.y][next.x] = p;
            q.push(next);
        }
    }
    return result;
}

struct Node {
    Point point;
    int g;  // 从起点走到当前格的实际步数
    int h;  // 预计还需要的步数

    // priority_queue 默认把最大值放在顶部，这里反过来比较。
    bool operator<(const Node& b) const {
        if (g+h != b.g+b.h)
            return g+h > b.g+b.h;
        return h > b.h;
    }
};

Result search(const Map& m, Method method) {
    if (method==BFS)
        return breadthFirst(m);

    Result result;
    const int INF = 1000000;
    vector<vector<int>> dist(m.height,vector<int>(m.width,INF));
    vector<vector<Point>> parent(m.height,vector<Point>(m.width));
    priority_queue<Node> q;
    dist[m.start.y][m.start.x] = 0;
    int h = method==ASTAR ? manhattan(m.start,m.goal) : 0;
    q.push({m.start,0,h});

    while (!q.empty()) {
        Node cur = q.top();
        q.pop();
        Point p = cur.point;
        // 同一格可能先后入队多次，跳过已经过时的较长路线。
        if (cur.g != dist[p.y][p.x])
            continue;
        result.visited.push_back(p);
        if (p==m.goal) {
            result.path = restore(m,parent);
            break;
        }
        for (Point d : directions) {
            Point next{p.x+d.x,p.y+d.y};
            if (!m.open(next))
                continue;
            int newG = cur.g+1;
            if (newG >= dist[next.y][next.x])
                continue;
            dist[next.y][next.x] = newG;
            parent[next.y][next.x] = p;
            // Dijkstra 不使用方向估计，等价于把 h 设为 0。
            h = method==ASTAR ? manhattan(next,m.goal) : 0;
            q.push({next,newG,h});
        }
    }
    return result;
}

bool validPath(const Map& m, const Result& result) {
    const auto& path = result.path;
    if (path.empty() || !(path.front()==m.start) || !(path.back()==m.goal))
        return false;
    for (int i=0; i<int(path.size()); ++i) {
        if (!m.open(path[i]))
            return false;
        if (i>0 && manhattan(path[i-1],path[i])!=1)
            return false;
    }
    return true;
}
