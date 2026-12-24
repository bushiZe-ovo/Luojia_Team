// 参考实现 · 地图数据与连通性，A 组课题
#include "app.h"
#include <fstream>
#include <iostream>
#include <queue>
#include <stdexcept>
using namespace std;

// 从第一个入口向外扩散，保证每个地点至少有一条可达道路。
static bool connected(const Map& m) {
    vector<vector<bool>> mark(m.height,vector<bool>(m.width));
    queue<Point> q;
    Point start = m.places.front().gate;
    mark[start.y][start.x] = true;
    q.push(start);
    Point dirs[]={{0,1},{0,-1},{1,0},{-1,0}};
    while (!q.empty()) {
        Point p = q.front();
        q.pop();
        for (Point d : dirs) {
            Point next{p.x+d.x,p.y+d.y};
            if (m.open(next) && !mark[next.y][next.x]) {
                mark[next.y][next.x] = true;
                q.push(next);
            }
        }
    }
    for (const Place& place : m.places)
        if (!mark[place.gate.y][place.gate.x])
            return false;
    return true;
}

bool readCampus(istream& in, Map& m, int id) {
    string magic;
    int type, roads;
    if (!(in >> magic >> type >> roads) || magic!="LJC1" ||
        type!=id || id<1 || id>3 || roads<1 || roads>500)
        return false;

    Map temp(64,46,'#');
    temp.campus = type;
    for (int i=0; i<roads; ++i) {
        char dir;
        int axis, first, last;
        if (!(in >> dir >> axis >> first >> last) || first>last || first<0)
            return false;
        if (dir=='H') {
            if (!temp.inside({last,axis})) return false;
            for (int x=first; x<=last; ++x)
                temp.cells[axis][x]='.';
        } else if (dir=='V') {
            if (!temp.inside({axis,last})) return false;
            for (int y=first; y<=last; ++y)
                temp.cells[y][axis]='.';
        } else {
            return false;
        }
    }
    // 地点顺序同时也是任务中的编号顺序。
    for (int i=0; i<placeCount; ++i) {
        Place place;
        if (!(in >> place.name >> place.gate.x >> place.gate.y
                 >> place.center.x >> place.center.y))
            return false;
        if (!temp.open(place.gate) || !temp.inside(place.center))
            return false;
        for (const Place& old : temp.places)
            if (old.name==place.name || old.gate==place.gate)
                return false;
        temp.places.push_back(place);
    }
    string extra;
    if ((in >> extra) || !connected(temp))
        return false;
    temp.start=temp.places[0].gate;
    temp.goal=temp.places[1].gate;
    m=temp;
    return true;
}

bool loadCampus(Map& m, int id) {
    ifstream file("data/campus"+to_string(id)+".txt");
    return readCampus(file,m,id);
}

Map campusMap() {
    Map m(64,46);
    if (!loadCampus(m,1))
        throw runtime_error("信息学部地图损坏或缺失，请检查 data/campus1.txt");
    return m;
}

void chooseCampus(Map& m) {
    cout << "换图会重置当前路障和起终点。各学部独立保存任务簿。\n";
    for (int i=1;i<=3;++i)
        cout << i << "  " << campusNames[i] << '\n';
    int choice=number("选择学部，0 保留当前地图：",0,3);
    if (!choice) return;
    if (loadCampus(m,choice))
        cout << "已载入" << campusNames[choice] << "，共 " << m.places.size() << " 个入口。\n";
    else
        cout << "文件缺失、入口错误或道路不连通。保留原地图。\n";
}
