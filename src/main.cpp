#define NOMINMAX
#include <windows.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <ctime>
#include <filesystem>
#include "app.h"
#include "tasks.h"
#include "route.h"
#include "experiment.h"
#include "delivery.h"
using namespace std;

int number(string prompt, int low, int high) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin,line))
            exit(0);
        istringstream input(line);
        int n;
        string extra;
        if (input >> n && !(input >> extra) && n>=low && n<=high)
            return n;
        cout << "请输入 " << low << " 到 " << high << " 之间的整数。\n";
    }
}

Point coordinate(const Map& m) {
    int x = number("列 x：",0,m.width-1);
    int y = number("行 y：",0,m.height-1);
    return {x,y};
}

Point choose(const Map& m, string label) {
    while (true) {
        cout << label << '\n';
        int id = 0;
        if (m.campus)
            id = number("地点编号（0 输入坐标）：",0,int(m.places.size()));
        Point p = id ? m.places[id-1].gate : coordinate(m);
        if (m.open(p))
            return p;
        cout << "这里无法通行，请重选。\n";
    }
}

void listPlaces(const Map& m) {
    for (int i=0; i<int(m.places.size()); ++i) {
        cout << setw(2) << i+1 << "  " << m.places[i].name;
        if (!m.open(m.places[i].gate))
            cout << "（入口封闭）";
        cout << '\n';
    }
}

void setTask(Map& m) {
    if (m.campus) listPlaces(m);
    else m.print();
    m.start = choose(m,"选择起点");
    m.goal = choose(m,"选择终点");
}

void printStats(Method method, const Result& r) {
    cout << left << setw(11) << names[method] << right;
    if (r.path.empty())
        cout << "不可达";
    else
        cout << r.steps() << " 步";
    cout << "，搜索 " << r.visited.size() << " 个节点\n";
}

void compare(const Map& m) {
    cout << "\n相同地图与起终点，搜索节点数按有效出队次数计算，包含终点。\n";
    int reference = search(m,BFS).steps();
    for (Method method : {ASTAR,BFS,DIJKSTRA}) {
        Result r = search(m,method);
        printStats(method,r);
        if (r.steps()!=reference || (!r.path.empty() && !validPath(m,r))) {
            cout << "校验未通过，请检查地图与算法。\n";
            return;
        }
    }
    cout << (reference<0 ? "三种算法均判定不可达。\n" : "三种算法最短步数一致，路径合法。\n");
}

// 记录的是规划结果，即使提前关闭演示也不代表已经配送完成。
void report(const Map& m, Method method, const Result& r) {
    printStats(method,r);
    time_t now = time(nullptr);
    tm local{};
    localtime_s(&local,&now);
    ofstream out("history.txt",ios::app);
    out << put_time(&local,"%Y-%m-%d %H:%M:%S") << "  "
        << campusNames[m.campus] << " " << m.width << 'x' << m.height
        << "  " << position(m,m.start) << " → " << position(m,m.goal)
        << "  " << names[method] << "  ";
    if (r.path.empty()) out << "不可达";
    else out << r.steps() << " 步";
    out << "  搜索 " << r.visited.size() << " 个节点\n";
    if (!r.path.empty()) {
        cout << "路径：";
        out << "路径：";
        for (Point p : r.path) {
            string s = "(" + to_string(p.x) + "," + to_string(p.y) + ") ";
            cout << s;
            out << s;
        }
        cout << '\n';
        out << '\n';
    }
    out.close();
    if (!out)
        cout << "历史记录写入失败，请确认项目目录可写。\n";
}

void history() {
    ifstream file("history.txt");
    string line;
    int count=0;
    while (getline(file,line)) {
        if (!line.empty() && line.find("路径：")!=0) {
            cout << line << '\n';
            ++count;
        }
    }
    if (count==0) cout << "还没有规划记录。\n";
    else cout << "共 " << count << " 次规划。详细坐标见 history.txt。\n";
}

void edit(Map& m) {
    m.print();
    while (true) {
        int mode = number("1 封路  2 恢复  0 返回：",0,2);
        if (mode==0) return;
        Point p = coordinate(m);
        if (m.change(p,mode==1))
            cout << "已更新。选择菜单 1 重新规划。\n";
        else
            cout << "操作无效。不能改动起终点、固定地形或重复设置。\n";
    }
}

void loadMap(Map& m) {
    cout << "1 上次手动保存的地图    2 空地图    3 绕行\n"
            "4 狭长通道              5 不可达    6 起终点重合\n";
    int id = number("选择地图（0 返回）：",0,6);
    if (!id) return;
    string path = id==1 ? "saved.txt" : "data/" + to_string(id-1) + ".txt";
    cout << (m.load(path) ? "地图与任务已加载。\n" : "文件不存在或格式错误，当前地图已保留。\n");
}

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    // 从可执行文件旁读取数据，便于把整个文件夹复制到教室电脑。
    wchar_t exe[32768];
    GetModuleFileNameW(nullptr,exe,32768);
    filesystem::current_path(filesystem::path(exe).parent_path());
    Map base(1,1);
    if (!loadCampus(base,1)) {
        cerr << "信息学部地图损坏或缺失，请检查 data/campus1.txt。\n";
        return 1;
    }
    if (argc==2 && string(argv[1])=="--preview") {
        if (!exportPreviews()) {
            cerr << "导出失败，请检查 data 文件和 preview 目录的写入权限。\n";
            return 1;
        }
        cout << "演示图已保存到 preview 文件夹。\n";
        return 0;
    }
    if (argc==2 && string(argv[1])=="--experiment")
        return experiments(base,cout) && gridExperiment(cout) ? 0 : 1;
    if (argc==2 && string(argv[1])=="--test")
        return runTests() ? 0 : 1;

    Map map = base;
    Method method = ASTAR;
    cout << "\n  珞珈智行  /  武汉大学校园配送与调度系统  /  三人版\n"
            "  按 16 演示三车配送，按 1 查看单车寻路。D 封路，Esc 返回。\n";
    while (true) {
        cout << "\n-------------------------------------------------------\n"
             << campusNames[map.campus] << "  " << map.width << 'x' << map.height
             << "  |  " << names[method] << "  |  " << position(map,map.start)
             << " → " << position(map,map.goal) << '\n'
             << "  1 规划并演示      2 设置起终点      3 编辑障碍\n"
                "  4 对比三种算法    5 切换算法        6 规划历史\n"
                "  7 保存地图        8 读取地图        9 新建空地图\n"
                " 10 恢复校园默认   11 查看坐标图     12 运行测试\n"
                " 13 校园任务簿     14 路线说明与试封 15 切换学部\n"
                " 16 三车演示       17 多目的地配送   18 对照实验\n"
                " 19 配置车队       20 恢复车队快照\n"
                "  0 退出   （换图前请先按 7 保存需要保留的修改）\n";
        int op = number("请选择：",0,20);
        if (op==0) break;
        switch (op) {
        case 1: showMap(map,method); break;
        case 2: setTask(map); break;
        case 3: edit(map); break;
        case 4: compare(map); break;
        case 5:
            method = Method(number("1 A*  2 BFS  3 Dijkstra：",1,3)-1);
            break;
        case 6: history(); break;
        case 7:
            cout << (map.save("saved.txt") ? "已保存至 saved.txt。\n" : "保存失败。\n");
            break;
        case 8: loadMap(map); break;
        case 9: {
            int w = number("列数（1~64）：",1,64);
            int h = number("行数（1~46）：",1,46);
            map = Map(w,h);
            break;
        }
        case 10: map = base; break;
        case 11: map.print(); break;
        case 12: runTests(); break;
        case 13: taskMenu(map,method); break;
        case 14: routeMenu(map,method); break;
        case 15: chooseCampus(map); break;
        case 16: fleetMenu(map,method,true); break;
        case 17: deliveryMenu(map,method); break;
        case 18: experimentMenu(map); break;
        case 19: fleetMenu(map,method,false); break;
        case 20: resumeFleet(); break;
        }
    }
}
