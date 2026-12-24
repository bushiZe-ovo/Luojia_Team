// AI 参考实现。订单等待从创建到分配，机器人等待按占用冲突或断路轮次统计。
#include "experiment.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
using namespace std;

Metrics summarize(const Fleet& sim) {
    Metrics s;
    for (const Job& job : sim.jobs) {
        if (job.state==FAILED) ++s.failed;
        if (job.state==CANCELED) ++s.cancelled;
        if (job.state!=COMPLETE) continue;
        ++s.done;
        int wait=job.assigned-job.task.release;
        s.totalWait+=wait;
        s.lastArrival=max(s.lastArrival,job.ended);
        if (job.task.priority==3) {
            ++s.highDone;
            s.highWait+=wait;
        }
    }
    for (const Robot& r : sim.bots) {
        s.totalMoves+=r.moved;
        s.busyTicks+=r.busy;
        s.waitTicks+=r.waits;
        s.chargeTicks+=r.charges;
    }
    return s;
}

static string ratio(int total,int count) {
    if (!count) return "--";
    ostringstream text;
    text << fixed << setprecision(1) << double(total)/count;
    return text.str();
}

void Fleet::print(ostream& out) const {
    Metrics s=summarize(*this);
    out << "\n" << campusNames[map.campus] << "  " << policies[policy] << "  "
        << names[method] << "  第 " << clock << " 轮\n";
    for (int i=0;i<int(bots.size());++i) {
        const Robot& r=bots[i];
        out << "R" << i+1 << " (" << r.pos.x << "," << r.pos.y << ") "
            << r.status << " 电量 " << r.power*100/fullPower
            << "%  行走 " << r.moved << "  等待 " << r.waits
            << "  补电 " << r.charges << "  送达 " << r.delivered << '\n';
    }
    for (const Job& j : jobs) {
        out << j.task.id << "  " << map.places[j.task.from-1].name;
        for (int id : j.stops) out << " → " << map.places[id-1].name;
        out << "  " << (clock<j.task.release && j.state==PENDING ?
                            "未创建" : phases[j.state]);
        if (j.owner>=0) out << "  R" << j.owner+1;
        out << "  优先级 " << j.task.priority << "  创建 " << j.task.release;
        if (j.assigned>=0) out << "  分配 " << j.assigned;
        if (j.picked>=0) out << "  取件 " << j.picked;
        if (j.ended>=0) out << "  结束 " << j.ended;
        if (!j.reason.empty()) out << "  " << j.reason;
        out << '\n';
    }
    out << "已送达 " << s.done << "/" << jobs.size() << "  失败 " << s.failed
        << "  取消 " << s.cancelled << "  移动 " << s.totalMoves
        << " 步  遇阻 " << conflicts << " 次\n";
    out << "已完成订单平均等待 " << ratio(s.totalWait,s.done)
        << "  高优先级平均等待 " << ratio(s.highWait,s.highDone)
        << "  最后送达轮次 " << (s.done ? to_string(s.lastArrival) : "--")
        << "  忙碌比例 " << (clock ? ratio(100*s.busyTicks,clock*int(bots.size()))+"%" : "--") << "\n";
}

// [归属登记] 徐维鑫负责的 C1-C3 模块（任务簿 / 多站配送 / 统计实验）；本行仅为署名登记，下一提交原样还原。
