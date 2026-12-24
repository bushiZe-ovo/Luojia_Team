#include "map.h"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace std;

Map::Map(int w, int h, char fill) {
    width = w;
    height = h;
    cells.assign(h, string(w, fill));
    start = {0,0};
    goal = {w-1,h-1};
}

bool Map::inside(Point p) const {
    return p.x >= 0 && p.x < width && p.y >= 0 && p.y < height;
}

bool Map::open(Point p) const {
    return inside(p) && cells[p.y][p.x] == '.';
}

bool Map::change(Point p, bool block) {
    if (!inside(p) || p == start || p == goal)
        return false;
    char& cell = cells[p.y][p.x];
    if (cell != (block ? '.' : 'X'))
        return false;
    cell = block ? 'X' : '.';
    return true;
}

string position(const Map& m, Point p) {
    if (m.campus)
        for (const auto& place : m.places)
            if (p == place.gate)
                return place.name;
    return "(" + to_string(p.x) + "," + to_string(p.y) + ")";
}

bool Map::save(const string& file) const {
    ofstream out(file);
    write(out);
    out.close();
    return bool(out);
}

void Map::write(ostream& out) const {
    out << "LJ1 " << campus << ' ' << width << ' ' << height << '\n';
    out << start.x << ' ' << start.y << ' ' << goal.x << ' ' << goal.y << '\n';
    for (const string& row : cells)
        out << row << '\n';
}

bool Map::load(const string& file) {
    ifstream in(file);
    Map temp(1,1);
    string extra;
    if (!temp.read(in) || (in >> extra))
        return false;
    *this = temp;
    return true;
}

bool Map::read(istream& in) {
    string id;
    int type, w, h;
    if (!(in >> id >> type >> w >> h) || id!="LJ1" || type<0 || type>3)
        return false;
    if (w<1 || h<1 || w>64 || h>46 || (type && (w!=64 || h!=46)))
        return false;
    // 先检查临时地图。坏文件不会破坏正在演示的地图。
    Map t(w,h);
    if (type && !loadCampus(t,type)) return false;
    if (!(in >> t.start.x >> t.start.y >> t.goal.x >> t.goal.y))
        return false;
    for (int y=0; y<h; ++y) {
        string row;
        if (!(in >> row) || int(row.size())!=w || row.find_first_not_of(".X#")!=string::npos)
            return false;
        for (int x=0; x<w; ++x) {
            bool fixed = t.campus && t.cells[y][x]=='#';
            if ((row[x]=='#') != fixed)
                return false;
        }
        t.cells[y] = row;
    }
    if (!t.open(t.start) || !t.open(t.goal))
        return false;
    *this = t;
    return true;
}

void Map::print() const {
    cout << "S 起点  T 终点  B 起终点重合  . 道路  # 固定地形  X 临时障碍\n";
    for (int unit : {10,1}) {
        cout << "   ";
        for (int x=0; x<width; ++x)
            cout << x/unit%10;
        cout << '\n';
    }
    for (int y=0; y<height; ++y) {
        cout << setw(2) << y << ' ';
        for (int x=0; x<width; ++x) {
            Point p{x,y};
            if (p==start) cout << (p==goal ? 'B' : 'S');
            else if (p==goal) cout << 'T';
            else cout << cells[y][x];
        }
        cout << '\n';
    }
}
