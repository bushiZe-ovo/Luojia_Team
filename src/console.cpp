// AI 参考实现。图形演示和终端执行使用同一个 Fleet 对象。
#include "app.h"
#include "robot.h"
#include <fstream>
#include <iostream>
using namespace std;

static void exportRun(const Fleet& sim) {
    ofstream out("dispatch.txt");
    sim.print(out);
    out.close();
    cout << (out ? "本次结果已写入 dispatch.txt。\n" : "写入调度结果失败。\n");
}

static void editRoad(Fleet& sim) {
    sim.map.print();
    cout << "车队使用自己的道路副本，图中的 S 和 T 为单车任务标记。\n";
    int edit=number("1 封路  2 恢复  0 返回：",0,2);
    if (!edit) return;
    int x=number("列 x：",0,sim.map.width-1);
    int y=number("行 y：",0,sim.map.height-1);
    if (!sim.road({x,y},edit==1))
        cout << "该格被占用、属于固定地形或无需修改。\n";
}

static void changeStart(Fleet& sim) {
    if (sim.clock) {
        cout << "仅在出发前可设置车位和电量。\n";
        return;
    }
    listPlaces(sim.map);
    int robot=number("机器人编号（0 返回）：",0,int(sim.bots.size()));
    if (!robot) return;
    int gate=number("出发地点编号：",1,placeCount);
    int power=number("初始电量百分比（1~100）：",1,100);
    if (!sim.setStart(robot,gate,power))
        cout << "该入口已封闭、被占用或车队已接单。\n";
}

void controlFleet(Fleet& sim) {
    sim.print(cout);
    while (true) {
        cout << "\n1 地图演示  2 前进一轮  3 运行至结束  4 取消订单\n"
                "5 保存快照  6 编辑道路  7 查看详情    8 导出结果\n"
                "9 设置单车出发点和电量    10 预览派单   0 离开模拟\n";
        int op=number("车队操作：",0,10);
        if (!op) return;
        if (op==1) {
            showFleet(sim);
        } else if (op==2) {
            sim.step();
        } else if (op==3) {
            sim.run();
            exportRun(sim);
        } else if (op==4) {
            int id=number("待分配或取件中的订单编号：",1,9999);
            if (!sim.cancel(id))
                cout << "订单不存在或已取件、已结束。\n";
        } else if (op==5) {
            cout << (sim.save("fleet.txt") ? "已保存 fleet.txt。\n" : "保存失败。\n");
            continue;
        } else if (op==6) {
            editRoad(sim);
        } else if (op==8) {
            exportRun(sim);
            continue;
        } else if (op==9) {
            changeStart(sim);
        } else if (op==10) {
            sim.preview(cout);
            continue;
        }
        sim.print(cout);
    }
}

void resumeFleet() {
    ifstream in("fleet.txt");
    Fleet sim(Map(1,1),ASTAR,FIFO);
    if (!sim.load(in)) {
        cout << "未找到有效的 fleet.txt。可在车队窗口按 S 存档。\n";
        return;
    }
    cout << "模拟从存档继续，主菜单地图和任务簿保持不变。\n";
    controlFleet(sim);
}

void fleetMenu(const Map& m,Method method,bool quick) {
    if (!m.campus) {
        cout << "车队需要校园入口，请先用菜单 15 选择学部。\n";
        return;
    }
    vector<Task> tasks;
    if (!loadBook(tasks,m.campus)) return;
    if (tasks.empty() || tasks.size()>maxOrders) {
        cout << "每次车队模拟需要 1~" << maxOrders << " 条任务，请在菜单 13 编辑。\n";
        return;
    }
    Policy rule=SCORE;
    int count=3;
    int battery=100;
    if (!quick) {
        count=number("机器人数量（1~5）：",1,5);
        rule=Policy(number("1 先到先服务  2 就近派单  3 综合评分：",1,3)-1);
        battery=number("初始电量百分比（1~100）：",1,100);
    }
    Fleet sim(m,method,rule);
    if (!sim.setup(tasks,count,battery)) {
        cout << "可用出发点不足或任务数据错误。\n";
        return;
    }
    if (quick) {
        showFleet(sim);
        sim.print(cout);
        exportRun(sim);
    } else {
        controlFleet(sim);
    }
}
