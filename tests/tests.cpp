#include "app.h"
#include "team_tests.h"
#include "tasks.h"
#include "route.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <random>
using namespace std;

// 只按方向和步数移动，逐格核对能否还原原路径。
bool checkInstructions(const vector<Point>& path) {
    vector<Segment> parts = splitRoute(path);
    if (path.empty())
        return parts.empty();
    Point p = path.front();
    int walked = 0;
    string last;
    for (const Segment& s : parts) {
        if (s.length<=0 || s.direction==last)
            return false;
        last = s.direction;
        for (int i=0; i<s.length; ++i) {
            if (s.direction=="上") --p.y;
            else if (s.direction=="下") ++p.y;
            else if (s.direction=="左") --p.x;
            else if (s.direction=="右") ++p.x;
            else return false;
            ++walked;
            if (walked>=int(path.size()) || !(p==path[walked]))
                return false;
        }
        if (!(p==s.end))
            return false;
    }
    return walked==int(path.size())-1;
}

bool check(const Map& m, int expected) {
    for (Method method : {ASTAR,BFS,DIJKSTRA}) {
        Result r = search(m,method);
        if (r.steps()!=expected || !checkInstructions(r.path))
            return false;
        if (expected>=0 && !validPath(m,r))
            return false;
    }
    return true;
}

// 只在内存里测试文件读写，不接触使用者的 tasks.txt。
bool checkTaskFiles() {
    vector<Task> tasks = {{101,1,2,1},{205,3,2,2}};
    stringstream file;
    writeTasks(file,tasks);
    vector<Task> loaded;
    if (!readTasks(file,loaded) || loaded.size()!=tasks.size())
        return false;
    for (int i=0; i<int(tasks.size()); ++i) {
        Task a = tasks[i], b = loaded[i];
        if (a.id!=b.id || a.from!=b.from || a.to!=b.to || a.goods!=b.goods)
            return false;
    }
    string bad[] = {
        "", "LJT1 -1", "LJT1 1\n102 1 3",
        "LJT1 1\n103 0 2 1", "LJT1 1\n104 1 3 7",
        "LJT1 2\n100 1 2 1\n100 3 4 2",
        "LJT1 2\n100 1 2 1\n102 1 2 1",
        "LJT1 0\n1 2 3 4"
    };
    for (const string& text : bad) {
        istringstream broken(text);
        if (readTasks(broken,loaded))
            return false;
        if (loaded.size()!=2 || loaded[0].id!=101 || loaded[1].id!=205)
            return false;
    }
    istringstream empty("LJT1 0");
    if (!readTasks(empty,loaded) || !loaded.empty())
        return false;
    ifstream sample("data/tasks.txt");
    return readTasks(sample,loaded) && loaded.size()==6;
}

bool checkTaskEdit() {
    vector<Task> tasks = {{101,1,2,1},{105,8,11,3}};
    int index = taskIndex(tasks,105);
    if (index!=1 || taskIndex(tasks,104)!=-1)
        return false;
    if (taskError(tasks,{105,2,3,2}).empty())
        return false;
    if (taskError(tasks,{107,1,2,1}).empty())
        return false;
    if (!taskError(tasks,{107,2,1,1}).empty())
        return false;
    if (!taskError(tasks,tasks[index],index).empty())
        return false;
    if (taskError(tasks,{105,1,2,1},index).empty())
        return false;
    tasks.erase(tasks.begin());
    return taskIndex(tasks,101)==-1 && taskIndex(tasks,105)==0;
}

bool checkBatch() {
    Map m = campusMap();
    // 直接封住图书馆入口，再封住驿站周围的道路，测试两种不同的失败原因。
    if (!m.change(m.places[2].gate,true))
        return false;
    Point gate = m.places[7].gate;
    m.change({gate.x-1,gate.y},true);
    m.change({gate.x+1,gate.y},true);
    m.change({gate.x,gate.y-1},true);
    m.change({gate.x,gate.y+1},true);
    Map original = m;
    vector<Task> list = {{1,1,2,1},{2,3,2,2},{3,8,11,3},{4,1,1,4}};
    if (useTask(m,list[1]))
        return false;
    if (!(m.start==original.start) || !(m.goal==original.goal))
        return false;

    for (Method method : {ASTAR,BFS,DIJKSTRA}) {
        ostringstream out;
        TaskStats stats = batchPlan(m,list,method,out);
        if (stats.reachable!=2 || stats.closed!=1 || stats.noPath!=1)
            return false;
        if (stats.totalSteps!=26 || out.str().find("13.0")==string::npos)
            return false;
    }
    ostringstream none;
    TaskStats failed = batchPlan(m,{list[1],list[2]},ASTAR,none);
    if (failed.reachable!=0 || none.str().find("平均")!=string::npos)
        return false;
    return m.cells==original.cells && m.start==original.start && m.goal==original.goal;
}

bool checkSegments() {
    if (!splitRoute({}).empty() || !splitRoute({{1,1}}).empty())
        return false;
    vector<Point> path = {{1,1},{2,1},{3,1},{3,2},{2,2},{1,2},{1,1}};
    vector<Segment> parts = splitRoute(path);
    if (parts.size()!=4)
        return false;
    string directions[] = {"右","下","左","上"};
    int expected[] = {2,1,2,1};
    int steps = 0;
    for (int i=0; i<4; ++i) {
        steps += expected[i];
        if (parts[i].direction!=directions[i] || parts[i].length!=expected[i])
            return false;
        if (!(parts[i].end==path[steps]))
            return false;
    }
    return true;
}

bool checkBlock() {
    // 直路中间封一格，上下都有绕行路线，需要多走两步。
    Map direct(5,3);
    direct.start = {0,1};
    direct.goal = {4,1};
    Map trial = direct;
    if (!trial.change({2,1},true) || !check(trial,6) || !check(direct,4))
        return false;
    // 起终点在对角时，绕开一个角仍有等长路径。
    Map corner(3,3);
    if (!corner.change({2,0},true) || !check(corner,4))
        return false;
    // 单行通道不存在备用路线。
    Map line(5,1);
    return line.change({2,0},true) && check(line,-1);
}

bool checkImpact() {
    Map before = campusMap();
    Map after = before;
    if (!after.change({23,32},true))
        return false;
    vector<Task> tasks = {{101,1,2,1},{105,12,11,4}};
    for (Method method : {ASTAR,BFS,DIJKSTRA}) {
        ostringstream out;
        Impact stats = compareRoads(before,after,tasks,method,out);
        if (stats.same!=1 || stats.longer!=1 || stats.cutOff || stats.alreadyBlocked)
            return false;
        Map original = before;
        Map blocked = after;
        if (!useTask(original,tasks[1]) || !useTask(blocked,tasks[1]))
            return false;
        if (search(original,method).steps()!=43 || search(blocked,method).steps()!=53)
            return false;
    }
    // 两个路口先后封闭，区分之前就失败的任务和本次新受影响的任务。
    if (!before.change(before.places[2].gate,true))
        return false;
    after = before;
    if (!after.change(after.places[7].gate,true))
        return false;
    ostringstream out;
    Impact stats = compareRoads(before,after,{{102,8,11,3},{103,3,2,2}},ASTAR,out);
    return stats.alreadyBlocked==1 && stats.cutOff==1 && stats.same==0 && stats.longer==0;
}

bool runTests() {
    int expected[] = {9,14,22,-1,0};
    string title[] = {"空地图","绕行","狭长通道","终点不可达","起终点相同"};
    bool ok = true;
    for (int i=0; i<5; ++i) {
        Map m(1,1);
        bool pass = m.load("data/"+to_string(i+1)+".txt") && check(m,expected[i]);
        cout << (pass ? "[通过] " : "[失败] ") << title[i] << '\n';
        ok = ok && pass;
    }

    Map m = campusMap();
    int pairs = 0;
    for (const auto& a : m.places) {
        for (const auto& b : m.places) {
            m.start = a.gate;
            m.goal = b.gate;
            if (!m.open(m.start) || !m.open(m.goal)) continue;
            int length = search(m,BFS).steps();
            if (length>=0 && check(m,length)) ++pairs;
        }
    }
    cout << "校园入口组合通过 " << pairs << " / " << m.places.size()*m.places.size() << '\n';
    ok = ok && pairs==int(m.places.size()*m.places.size());

    m = campusMap();
    Result before = search(m,ASTAR);
    bool demo = before.steps()>6;
    if (demo) {
        Point road = before.path[6];
        m.start = before.path[3];
        demo = m.change(road,true) && !m.change(road,true) && !m.change(m.goal,true);
        int length = search(m,BFS).steps();
        demo = demo && length>=0 && check(m,length) && m.change(road,false);
    }
    cout << (demo ? "[通过] " : "[失败] ") << "行走中封路、重新规划和恢复\n";

    mt19937 rng(2026);
    int passed = 0;
    for (int i=0; i<100; ++i) {
        Map test(25,18);
        for (int y=0; y<test.height; ++y)
            for (int x=0; x<test.width; ++x)
                if (rng()%100 < 10u+10u*(i%4))
                    test.change({x,y},true);
        if (check(test,search(test,BFS).steps())) ++passed;
    }
    cout << "随机地图通过 " << passed << " / 100\n";
    ok = ok && demo && passed==100;
    string more[] = {"任务簿读写与坏文件保护","任务编号和重复检查","封路后的批量统计",
                     "连续方向合并","封路后等长、绕行和不可达","同一封路对不同任务的影响"};
    bool passedMore[] = {checkTaskFiles(),checkTaskEdit(),checkBatch(),checkSegments(),checkBlock(),checkImpact()};
    for (int i=0; i<int(size(passedMore)); ++i) {
        cout << (passedMore[i] ? "[通过] " : "[失败] ") << more[i] << '\n';
        ok = ok && passedMore[i];
    }
    bool campuses=testCampus();
    cout << (campuses ? "[通过] " : "[失败] ") << "三学部地图、入口、逐格试封、存档与订单隔离\n";
    bool delivery=testDelivery();
    cout << (delivery ? "[通过] " : "[失败] ") << "多目的地排列、分段送达、途中续跑与实验报表\n";
    bool fleet=testFleet();
    cout << (fleet ? "[通过] " : "[失败] ") << "车队调度、避让、快照与三学部矩阵\n";
    bool tasks=testTasks();
    cout << (tasks ? "[通过] " : "[失败] ") << "任务簿边界、批量导入合并、等待分布与全部取消\n";
    ok=ok && campuses && delivery && fleet && tasks;
    cout << (ok ? "全部通过。\n" : "有测试未通过，请检查数据和算法。\n");
    return ok;
}
