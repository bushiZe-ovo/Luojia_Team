// AI 参考实现：用结构体、vector 和文本文件管理校园配送任务。
#include "tasks.h"
#include "app.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace std;

const vector<string> goods = {"餐食","图书","快递","文件"};

// 返回 vector 下标。删除中间一项后，其他任务的编号不变。
int taskIndex(const vector<Task>& tasks, int id) {
    for (int i=0; i<int(tasks.size()); ++i)
        if (tasks[i].id==id)
            return i;
    return -1;
}

// 修改时跳过原来的那一项，避免把自己判为重复。
string taskError(const vector<Task>& tasks, Task item, int skip) {
    int n = placeCount;
    if (item.priority<1 || item.priority>3 || item.release<0 || item.release>999)
        return "优先级或创建轮次不合法";
    if (item.id<1 || item.id>9999)
        return "任务编号应在 1 到 9999 之间";
    if (item.from<1 || item.from>n || item.to<1 || item.to>n)
        return "地点编号不存在";
    if (item.goods<1 || item.goods>int(goods.size()))
        return "物品类型不存在";
    for (int i=0; i<int(tasks.size()); ++i) {
        if (i==skip)
            continue;
        const Task& t = tasks[i];
        if (t.id==item.id)
            return "任务编号已存在";
        if (t.from==item.from && t.to==item.to && t.goods==item.goods)
            return "已有相同起点、终点和物品的任务";
    }
    return "";
}

bool readTasks(istream& in, vector<Task>& tasks, int campus) {
    string header;
    int count;
    if (!(in >> header)) return false;
    int type=1;
    if (header=="LJT2") {
        if (!(in >> type)) return false;
    } else if (header!="LJT1") {
        return false;
    }
    if (type!=campus || !(in >> count) || count<0 || count>9999)
        return false;
    // 先检查整份文件。读取失败时调用者仍保留原数据。
    vector<Task> temp;
    for (int i=0; i<count; ++i) {
        Task t;
        if (!(in >> t.id >> t.from >> t.to >> t.goods))
            return false;
        if (header=="LJT2" && !(in >> t.priority >> t.release)) return false;
        if (!taskError(temp,t).empty())
            return false;
        temp.push_back(t);
    }
    string extra;
    if ((in >> extra) || in.bad())
        return false;
    tasks = temp;
    return true;
}

void writeTasks(ostream& out, const vector<Task>& tasks, int campus) {
    out << "LJT2 " << campus << ' ' << tasks.size() << '\n';
    for (Task t : tasks)
        out << t.id << ' ' << t.from << ' ' << t.to << ' ' << t.goods << ' ' << t.priority << ' ' << t.release << '\n';
}

static string bookName(int campus) {
    return campus==1 ? "tasks.txt" : "tasks"+to_string(campus)+".txt";
}

bool loadBook(vector<Task>& tasks, int campus) {
    error_code ec;
    bool saved = filesystem::exists(bookName(campus),ec);
    if (ec) {
        cout << "无法访问任务文件。\n";
        return false;
    }
    // 仅首次运行使用示例。用户清空后的空任务簿也属于有效存档。
    string path = saved ? bookName(campus) : "data/"+bookName(campus);
    ifstream file(path);
    if (!readTasks(file,tasks,campus)) {
        cout << "无法读取 " << path << "，请检查文件。未覆盖原数据。\n";
        return false;
    }
    return true;
}

static bool saveTasks(const vector<Task>& tasks, int campus) {
    // 不直接截断原文件，写好后再替换。
    ofstream out("tasks.tmp");
    writeTasks(out,tasks,campus);
    out.close();
    if (!out)
        return false;
    error_code ec;
    filesystem::rename("tasks.tmp",bookName(campus),ec);
    return !ec;
}

// 入口可能被临时封闭。两个入口都通行时才更新当前任务。
bool useTask(Map& m, Task item) {
    if (!m.campus || !taskError({},item).empty())
        return false;
    Point start = m.places[item.from-1].gate;
    Point goal = m.places[item.to-1].gate;
    if (!m.open(start) || !m.open(goal))
        return false;
    m.start = start;
    m.goal = goal;
    return true;
}

static void printTask(ostream& out, const Map& m, Task t) {
    out << t.id << "  " << goods[t.goods-1] << "  "
        << m.places[t.from-1].name << " → " << m.places[t.to-1].name;
}

// 每项独立从指定地点出发，不把上一项的终点当作下一项的起点。
TaskStats batchPlan(const Map& m, const vector<Task>& tasks, Method method, ostream& out) {
    Map trial = m;
    TaskStats stats;
    for (Task t : tasks) {
        printTask(out,m,t);
        if (!useTask(trial,t)) {
            ++stats.closed;
            out << "  入口封闭\n";
            continue;
        }
        Result r = search(trial,method);
        if (r.path.empty()) {
            ++stats.noPath;
            out << "  道路不连通\n";
            continue;
        }
        ++stats.reachable;
        stats.totalSteps += r.steps();
        out << "  " << r.steps() << " 步，搜索 " << r.visited.size() << " 个节点\n";
    }
    out << "共 " << tasks.size() << " 条，可达 " << stats.reachable
        << " 条，入口封闭 " << stats.closed << " 条，道路不连通 " << stats.noPath << " 条。\n";
    if (stats.reachable>0) {
        ostringstream average;
        average << fixed << setprecision(1) << double(stats.totalSteps)/stats.reachable;
        out << "可达任务共 " << stats.totalSteps << " 步，平均 " << average.str() << " 步。\n";
    }
    return stats;
}

// 只增加一个障碍时，原本不可达的任务不会因此变成可达。
// 比较每项任务的最短步数，不能仅凭原路线经过封路格就判断一定绕远。
Impact compareRoads(const Map& before, const Map& after, const vector<Task>& tasks,
                    Method method, ostream& out) {
    Map oldMap = before;
    Map newMap = after;
    Impact stats;
    out << "\n这次试封对任务簿的影响\n";
    for (Task t : tasks) {
        int oldSteps = -1;
        int newSteps = -1;
        if (useTask(oldMap,t))
            oldSteps = search(oldMap,method).steps();
        if (oldSteps<0) {
            ++stats.alreadyBlocked;
            continue;
        }
        if (useTask(newMap,t))
            newSteps = search(newMap,method).steps();
        if (newSteps==oldSteps) {
            ++stats.same;
            continue;
        }
        printTask(out,before,t);
        if (newSteps<0) {
            ++stats.cutOff;
            out << "  原来 " << oldSteps << " 步，现在不可达\n";
        } else {
            ++stats.longer;
            out << "  " << oldSteps << " → " << newSteps << " 步，多走 "
                << newSteps-oldSteps << " 步\n";
        }
    }
    out << "步数不变 " << stats.same << " 条，绕远 " << stats.longer
        << " 条，新增不可达 " << stats.cutOff << " 条，原已不可达 "
        << stats.alreadyBlocked << " 条。\n";
    return stats;
}

static void listTasks(const Map& m, const vector<Task>& tasks, int place) {
    int hits = 0;
    for (Task t : tasks) {
        if (place!=0 && t.from!=place && t.to!=place)
            continue;
        printTask(cout,m,t);
        cout << "  优先级 " << t.priority << "  第 " << t.release << " 轮创建";
        cout << '\n';
        ++hits;
    }
    if (!hits)
        cout << "没有匹配的任务。\n";
}

static Task inputTask(const Map& m, int id) {
    listPlaces(m);
    int from = number("取件地点编号：",1,int(m.places.size()));
    int to = number("送达地点编号：",1,int(m.places.size()));
    for (int i=0; i<int(goods.size()); ++i)
        cout << i+1 << ' ' << goods[i] << "  ";
    int type = number("物品类型：",1,int(goods.size()));
    return {id,from,to,type};
}

void taskMenu(Map& m, Method method) {
    if (!m.campus) {
        cout << "任务使用校园地点。请先保存自定义地图，再按 10 切回校园。\n";
        return;
    }
    vector<Task> tasks;
    if (!loadBook(tasks,m.campus))
        return;
    cout << "\n校园任务簿（修改后自动保存）\n";
    listTasks(m,tasks,0);
    while (true) {
        cout << "\n1 列出全部  2 按地点查询  3 新增  4 修改  5 删除\n"
                "6 设为当前任务  7 批量规划  8 调整优先级与创建轮次  0 返回\n";
        int op = number("任务操作：",0,8);
        if (op==0) return;
        if (op==1) {
            listTasks(m,tasks,0);
            continue;
        }
        if (op==2) {
            listPlaces(m);
            int place = number("取件或送达地点编号：",1,int(m.places.size()));
            listTasks(m,tasks,place);
            continue;
        }
        if (op==7) {
            cout << names[method] << " 按当前校园路况独立规划各任务\n";
            batchPlan(m,tasks,method,cout);
            continue;
        }

        int id = number("任务编号（1~9999，0 取消）：",0,9999);
        if (!id) continue;
        int index = taskIndex(tasks,id);
        if (op==3 && index!=-1) {
            cout << "编号已占用。\n";
            continue;
        }
        if (op!=3 && index==-1) {
            cout << "找不到该编号。\n";
            continue;
        }
        if (op==6) {
            if (useTask(m,tasks[index])) {
                cout << "已设置起终点。按 1 演示，或按 14 查看路线。\n";
                return;
            }
            cout << "入口已封闭，当前起终点未改变。请先恢复道路。\n";
            continue;
        }

        vector<Task> updated = tasks;
        if (op==8) {
            updated[index].priority = number("优先级（1 低、2 普通、3 高）：",1,3);
            updated[index].release = number("创建轮次（0~999）：",0,999);
        } else if (op==5) {
            printTask(cout,m,tasks[index]);
            if (!number("\n删除此任务？1 确认，0 取消：",0,1))
                continue;
            updated.erase(updated.begin()+index);
        } else {
            Task item = inputTask(m,id);
            if (index!=-1) {
                item.priority = tasks[index].priority;
                item.release = tasks[index].release;
            }
            string error = taskError(tasks,item,index);
            if (!error.empty()) {
                cout << error << "，未保存。\n";
                continue;
            }
            if (op==3) updated.push_back(item);
            else updated[index] = item;
        }
        if (saveTasks(updated,m.campus)) {
            tasks = updated;
            cout << "任务簿已保存。\n";
        } else {
            cout << "写入失败，原任务簿未改变。\n";
        }
    }
}

// [归属登记] 徐维鑫负责的 C1-C3 模块（任务簿 / 多站配送 / 统计实验）；本行仅为署名登记，下一提交原样还原。
