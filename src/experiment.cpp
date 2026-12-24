// AI 参考实现。固定订单和初始车位，复现实验时只改变车数或策略。
#include "experiment.h"
#include "delivery.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace std;

vector<Task> experimentTasks() {
    // 行号就是同一轮内的先后顺序。字段为编号、取件、送达、物品、优先级、创建轮。
    return {
        {401,1,2,1,1,0},
        {402,8,11,3,2,0},
        {403,3,2,2,3,0},
        {404,7,15,1,2,0},
        {405,12,11,4,3,0},
        {406,14,10,1,1,4},
        {407,2,4,2,1,6},
        {408,11,5,4,3,7},
        {409,15,9,3,2,9},
        {410,6,8,2,1,13},
        {411,16,3,3,2,15},
        {412,10,13,4,3,15},
        {413,5,7,1,3,19},
        {414,9,12,1,1,25},
        {415,13,16,4,2,30},
        {416,3,6,2,3,33},
        {417,2,15,2,1,34},
        {418,7,4,3,2,38},
        {419,1,10,1,2,40},
        {420,8,14,3,3,44}
    };
}

static string mean(int total,int n) {
    if (!n) return "--";
    ostringstream s;
    s << fixed << setprecision(1) << double(total)/n;
    return s.str();
}

vector<int> groupWaits(const Fleet& sim,int priority) {
    vector<int> waits;
    for (const Job& job : sim.jobs) {
        if (job.state!=COMPLETE) continue;
        if (priority>=1 && job.task.priority!=priority) continue;
        waits.push_back(job.assigned-job.task.release);
    }
    sort(waits.begin(),waits.end());
    return waits;
}

int waitPercentile(vector<int> waits,double p) {
    if (waits.empty() || p<=0.0 || p>1.0) return -1;
    sort(waits.begin(),waits.end());
    int rank=int(ceil(p*double(waits.size())));
    if (rank<1) rank=1;
    if (rank>int(waits.size())) rank=int(waits.size());
    return waits[rank-1];
}

static DelayRow makeDelayRow(const string& label,const vector<int>& waits) {
    DelayRow row;
    row.label=label;
    row.count=int(waits.size());
    if (waits.empty()) return row;
    int total=0;
    for (int wait : waits) total+=wait;
    row.mean10=int(double(total)*10.0/waits.size()+0.5);
    row.median=waitPercentile(waits,0.5);
    row.p90=waitPercentile(waits,0.9);
    row.longest=waits.back();
    return row;
}

vector<DelayRow> compareDelays(const vector<Fleet>& runs) {
    vector<DelayRow> rows;
    for (const Fleet& sim : runs) {
        string name=policies[sim.policy];
        rows.push_back(makeDelayRow(name+" 全部",groupWaits(sim,0)));
        for (int priority=1;priority<=3;++priority)
            rows.push_back(makeDelayRow(name+" 优先级"+to_string(priority),groupWaits(sim,priority)));
    }
    return rows;
}

void printDelays(ostream& out,const vector<Fleet>& runs) {
    out << "\n等待分布对照   只统计已送达订单；中位数与 P90 采用最近秩，空组显示 --\n";
    for (const DelayRow& row : compareDelays(runs)) {
        out << row.label << "  送达 " << row.count;
        if (!row.count) {
            out << "  平均 --  中位 --  P90 --  最长 --\n";
            continue;
        }
        out << "  平均 " << fixed << setprecision(1) << row.mean10/10.0
            << "  中位 " << row.median << "  P90 " << row.p90
            << "  最长 " << row.longest << '\n';
    }
}

static bool benchmark(const Map& m,const vector<Task>& tasks,ostream& out) {
    using namespace chrono;
    out << "\n一、单程寻路   共 " << tasks.size() << " 单，不包含取件前移动\n";
    vector<int> reference(tasks.size());
    for (Method method : {BFS,ASTAR,DIJKSTRA}) {
        int visits=0,steps=0,ok=0;
        long long elapsed=0;
        Map trial=m;
        for (int i=0;i<int(tasks.size());++i) {
            if (!useTask(trial,tasks[i])) return false;
            auto start=steady_clock::now();
            Result r=search(trial,method);
            auto end=steady_clock::now();
            elapsed+=duration_cast<nanoseconds>(end-start).count();
            if (method==BFS) reference[i]=r.steps();
            if (r.steps()!=reference[i] || !validPath(trial,r))
                return false;
            ++ok;
            visits+=int(r.visited.size());
            steps+=r.steps();
        }
        out << left << setw(10) << names[method] << right
            << " 可达 " << ok << "  总步数 " << steps
            << "  搜索 " << visits << "  算法耗时 " << elapsed/1000 << " 微秒\n";
    }
    return true;
}

static void experimentRow(ostream& out,const Fleet& f) {
    Metrics m=summarize(f);
    out << setw(5) << f.bots.size()
        << setw(7) << m.done
        << setw(7) << m.failed
        << setw(9) << m.totalMoves
        << setw(9) << f.clock
        << setw(9) << m.lastArrival
        << setw(9) << mean(m.totalWait,m.done)
        << setw(9) << mean(m.highWait,m.highDone)
        << setw(9) << mean(100*m.busyTicks,f.clock*int(f.bots.size()))
        << setw(8) << f.conflicts
        << setw(8) << m.chargeTicks << '\n';
    for (const Job& j : f.jobs)
        if (j.state==FAILED)
            out << "  未送达 " << j.task.id << "  " << j.reason << '\n';
}

// 同一张表并排展示三种策略，检查平均数是否掩盖了个别订单的长时间等待。
static void orderComparison(ostream& out,const vector<vector<Job>>& runs) {
    out << "\n三车逐单核对   每列按「车号 / 分配轮 / 送达轮」记录\n"
        << "订单号   优先级     创建轮        先到先服务            就近派单            综合评分\n";
    for (int i=0;i<int(runs.front().size());++i) {
        const Task& t=runs.front()[i].task;
        out << setw(6) << t.id << setw(9) << t.priority << setw(11) << t.release;
        for (const auto& jobs : runs) {
            const Job& j=jobs[i];
            string cell="--";
            if (j.state==COMPLETE) {
                cell="R"+to_string(j.owner+1)+" / "+to_string(j.assigned)
                    +" / "+to_string(j.ended);
            }
            out << setw(20) << cell;
        }
        out << '\n';
    }
    out << "\n分优先级等待情况   只统计已送达订单\n";
    for (Policy rule : {FIFO,NEAREST,SCORE}) {
        out << policies[rule] << '\n';
        for (int priority=1;priority<=3;++priority) {
            int count=0,total=0,longest=-1,slowest=0;
            for (const Job& j : runs[rule]) {
                if (j.state!=COMPLETE || j.task.priority!=priority) continue;
                ++count;
                int wait=j.assigned-j.task.release;
                total+=wait;
                if (wait>longest) {
                    longest=wait;
                    slowest=j.task.id;
                }
            }
            out << "  优先级 " << priority << "  送达 " << count
                << "  平均等 " << mean(total,count);
            if (count)
                out << "  最长等 " << longest << "  订单 " << slowest;
            out << '\n';
        }
    }
}

bool experiments(const Map& m,ostream& out,vector<Trial>* rows) {
    if (rows) rows->clear();
    if (!m.campus) return false;
    Map base(1,1);
    if (!loadCampus(base,m.campus)) return false;
    vector<Task> tasks=experimentTasks();
    out << "珞珈智行  /  " << campusNames[base.campus] << "  /  默认路况与固定样例\n"
        << "以轮为时间单位。相同车数使用相同初始位置和满电状态。\n";
    if (!benchmark(base,tasks,out)) return false;
    out << "\n二、调度对照   车队统一使用 A*，移动含取件前行驶及让行\n"
        << "等待从创建到分配，只统计已送达订单。忙碌比例按占用机器人轮次计算。\n";
    vector<vector<Job>> threeCars;
    vector<Fleet> threeFleets;
    for (Policy rule : {FIFO,NEAREST,SCORE}) {
        out << "\n" << policies[rule] << '\n'
            << " 车数   完成   失败     移动     轮数   末送达   平均等   高优等    忙碌%    遇阻    补电\n";
        for (int count=1;count<=5;++count) {
            Fleet f(base,ASTAR,rule);
            if (!f.setup(tasks,count,100)) return false;
            f.run();
            experimentRow(out,f);
            if (count==3) {
                threeCars.push_back(f.jobs);
                threeFleets.push_back(f);
            }
            if (rows) rows->push_back({rule,count,f.clock,f.conflicts,summarize(f)});
        }
    }
    orderComparison(out,threeCars);
    printDelays(out,threeFleets);
    out << "\n三、同一取件点的送达顺序   全排列不返回取件点\n";
    for (int n=2;n<=6;++n) {
        vector<int> destinations={2,7,12,14,8,3};
        destinations.resize(n);
        Comparison plan=planTour(base,1,destinations,ASTAR);
        if (!plan.error.empty() || plan.exact.distance>plan.greedy.distance)
            return false;
        out << n << " 站  " << setw(3) << plan.tried << " 种排列  最近邻 "
            << plan.greedy.distance << "  最优 " << plan.exact.distance
            << "  节省 " << plan.greedy.distance-plan.exact.distance << " 步\n";
    }
    out << "\n附表   编号  取件  送达  物品  优先级  创建轮\n";
    for (const Task& t : tasks)
        out << "      " << setw(5) << t.id << setw(6) << t.from << setw(6) << t.to
            << setw(6) << t.goods << setw(8) << t.priority << setw(8) << t.release << '\n';
    return true;
}

void experimentMenu(const Map& m) {
    if (!m.campus) {
        cout << "请先使用菜单 15 选择校园地图。\n";
        return;
    }
    cout << "使用该学部默认道路和固定的 20 单，运行 15 组调度实验……\n";
    ostringstream report;
    vector<Trial> rows;
    if (!experiments(m,report,&rows) || !gridExperiment(report)) {
        cout << "无法完成对照，请检查校园数据。\n";
        return;
    }
    cout << report.str();
    cout << (saveChart(m.campus,rows) ? "图表已保存至 experiments.png。\n" : "图表导出失败。\n");
    ofstream file("experiments.txt");
    file << report.str();
    file.close();
    cout << (file ? "已导出 experiments.txt。\n" : "报告写入失败。\n");
}
