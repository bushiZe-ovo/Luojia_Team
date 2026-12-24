#pragma once
#include "tasks.h"
#include <iosfwd>

enum Policy { FIFO, NEAREST, SCORE };
const std::string policies[] = {"先到先服务","就近派单","综合评分"};
enum Phase { PENDING, PICKUP, TRANSIT, COMPLETE, CANCELED, FAILED };
const std::string phases[] = {"待分配","取件中","送件中","已送达","已取消","未送达"};
const int fullPower=200;          // 能量单位，每格消耗 1
const int maxOrders=100;
const int maxTicks=30000;

struct Job {
    Task task{};
    Phase state=PENDING;
    int owner=-1;                 // 机器人下标，显示时从 1 开始
    int assigned=-1;
    int picked=-1;
    int ended=-1;
    std::string reason;
    std::vector<int> stops;       // 路线最后一项为 task.to
    int next=0;

    bool active() const;
    bool terminal() const;
    Point target(const Map& m) const;
};

struct Robot {
    Point pos{};
    int power=fullPower;
    int job=-1;                   // 当前任务下标
    int moved=0;
    int busy=0;
    int waits=0;
    int charges=0;
    int delivered=0;
    std::vector<Point> route;
    std::string status="空闲";
};

struct Fleet {
    Map map;
    Method method;
    Policy policy;
    std::vector<Robot> bots;
    std::vector<Job> jobs;
    int clock=0;
    int quiet=0;
    int conflicts=0;
    std::string message="准备出发";

    Fleet(const Map& campus, Method searchMethod, Policy rule);
    bool setup(const std::vector<Task>& tasks, int count, int battery);
    bool finished() const;
    int completed() const;
    bool cancel(int id);
    bool road(Point p, bool close);
    bool blockAhead();
    bool setStart(int number, int place, int battery);
    void preview(std::ostream& out) const;
    void dispatch(std::ostream* log=nullptr);
    void refresh();
    void step();
    void run();
    void print(std::ostream& out) const;
    bool save(const std::string& path) const;
    bool load(std::istream& in);
    void write(std::ostream& out) const;

    // 每轮先选择任务，再决定移动，最后统一更新订单。
    void arrive(int index);
    void moveAll();
    void fail(int job, const std::string& reason);
};

int tripCost(const Map& m, const Job& order, Method method);
void showFleet(Fleet& sim);
void fleetMenu(const Map& m, Method method, bool quick);
void resumeFleet();
void controlFleet(Fleet& sim);
