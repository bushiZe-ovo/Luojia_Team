#pragma once
#include <string>
#include <iosfwd>
#include <vector>

// 坐标从左上角 (0,0) 开始，x 是列，y 是行。
struct Point {
    int x, y;
    bool operator==(Point b) const { return x == b.x && y == b.y; }
};

struct Place {
    std::string name;
    Point gate;       // 机器人停在入口
    Point center;     // 地图上显示名称的位置
};

class Map {
public:
    int width, height;
    int campus = 0;  // 0 自定义，1 信息，2 文理，3 工学
    std::vector<Place> places;
    std::vector<std::string> cells;
    Point start, goal;

    Map(int w, int h, char fill = '.');
    bool inside(Point p) const;
    bool open(Point p) const;
    bool change(Point p, bool block);
    void write(std::ostream& out) const;
    bool read(std::istream& in);
    bool save(const std::string& file) const;
    bool load(const std::string& file);
    void print() const;
};

Map campusMap();
const int placeCount = 16;
const std::string campusNames[] = {"自定义","信息学部","文理学部","工学部"};
bool loadCampus(Map& m, int id);
bool readCampus(std::istream& in, Map& m, int id);
void chooseCampus(Map& m);
std::string position(const Map& map, Point p);
