// C 组补充测试：任务簿坏文件保护、批量导入合并、等待分布与全部取消边界。
#include "team_tests.h"
#include "tasks.h"
#include "delivery.h"
#include "experiment.h"
#include <iostream>
#include <sstream>
using namespace std;

static bool checkTaskBookBoundary() {
    // 截断的 LJT2 文件与跨学部文件都必须被拒绝，且原有任务簿保持不变。
    vector<Task> book = {{101,1,2,1,2,0},{205,3,2,2,1,4}};
    for (const string& text : vector<string>{
        "LJT1 1 2\n101 1 2 1",
        "LJT2 1 2\n101 1 2 1 2 0\n205 3 2",
        "LJT2 2 1\n101 1 2 1 2 0",
        "LJT2 1 1\n101 1 2 1 2 0\n300 1 2 1 1 0",
        "LJT2 1 1\n101 1 2 1 4 0",
        "LJT2 1 1\n101 1 2 1 2 0\n999 1 2 1 2 0"
    }) {
        istringstream in(text);
        if (readTasks(in,book,1)) return false;
        if (book.size()!=2 || book[0].id!=101 || book[1].id!=205) return false;
    }
    // 编辑原任务时跳过自身，不把自己误判为重复编号或重复路线。
    if (!taskError(book,book[0],0).empty()) return false;
    if (!taskError(book,{101,1,2,1,3,8},0).empty()) return false;
    return !taskError(book,{101,3,2,2,1,4},0).empty();  // 与 205 起终点物品冲突
}

static bool checkMergePreview() {
    vector<Task> tasks = {{101,1,2,1,2,0},{105,8,11,3,1,5}};
    const string mixed =
        "# 表头注释\r\n"
        "501 3 4 2 3 7\r\n"
        "105 1 5 4 2 10\r\n"
        "502 1 2 1 1 0\r\n"
        "这不是一行合法数据\r\n"
        "501 2 3 1 1 0\r\n"
        "504 3 4 2 1 2\r\n"
        "505 0 2 1 1 0\r\n";
    istringstream in(mixed);
    vector<ImportRow> rows;
    MergeStats stats = previewMerge(tasks,in,rows);
    if (rows.size()!=7) return false;
    if (stats.added!=1 || stats.updated!=1 || stats.errors!=5) return false;
    if (rows[0].line!=2 || rows[0].action!="新增") return false;
    if (rows[1].line!=3 || rows[1].action!="更新") return false;
    if (rows[2].action!="错误" || rows[2].message.find("101")==string::npos) return false;
    if (rows[3].action!="错误" || rows[3].message.find("整数")==string::npos) return false;
    if (rows[4].action!="错误" || rows[4].message.find("第 2 行")==string::npos) return false;
    if (rows[5].action!="错误" || rows[5].message.find("501")==string::npos) return false;
    if (rows[6].action!="错误" || rows[6].message.empty()) return false;
    // 预览与拒绝合并不改变原任务簿。
    if (tasks.size()!=2 || tasks[1].priority!=1 || tasks[1].release!=5) return false;
    if (commitMerge(tasks,rows)) return false;
    if (tasks.size()!=2) return false;

    ostringstream preview;
    printMergePreview(preview,rows,stats);
    if (preview.str().find("第 2 行  新增")==string::npos) return false;
    if (preview.str().find("共 7 行：新增 1，更新 1，错误 5")==string::npos) return false;
    return true;
}

static bool checkMergeCommit() {
    vector<Task> tasks = {{101,1,2,1,2,0},{105,8,11,3,1,5}};
    istringstream in("501 3 4 2 3 7\n105 1 5 4 2 10\n");
    vector<ImportRow> rows;
    MergeStats stats = previewMerge(tasks,in,rows);
    if (stats.added!=1 || stats.updated!=1 || stats.errors!=0) return false;
    vector<Task> copy = tasks;
    if (!commitMerge(copy,rows)) return false;
    if (copy.size()!=3) return false;
    int index = taskIndex(copy,105);
    if (index<0 || copy[index].from!=1 || copy[index].to!=5 ||
        copy[index].goods!=4 || copy[index].priority!=2 || copy[index].release!=10)
        return false;
    if (taskIndex(copy,501)<0 || taskIndex(copy,101)<0) return false;
    // 两条旧记录互换起终点与物品：按合并后的最终状态判断，不应误报冲突。
    vector<Task> swapBook = {{201,1,2,1,2,0},{202,2,3,2,1,0}};
    istringstream swapIn("201 2 3 2 2 3\n202 1 2 1 1 4\n");
    rows.clear();
    stats = previewMerge(swapBook,swapIn,rows);
    if (stats.added!=0 || stats.updated!=2 || stats.errors!=0) return false;
    return commitMerge(swapBook,rows) && swapBook[0].to==3 && swapBook[1].to==2;
}

static bool checkEmptyInput() {
    vector<ImportRow> rows;
    istringstream empty("# only comment\n\n   \n");
    if (parseOrderRows(empty,rows) || !rows.empty()) return false;
    vector<Task> tasks;
    istringstream none("");
    MergeStats stats = previewMerge(tasks,none,rows);
    return rows.empty() && stats.total()==0;
}

static Fleet waitSample(Policy rule) {
    Fleet sim(campusMap(),ASTAR,rule);
    sim.clock = 20;
    sim.jobs.resize(7);
    int priority[] = {3,1,2,3,1,1,1};
    int release[] = {0,2,1,5,0,0,0};
    int assigned[] = {0,4,5,15,-1,-1,-1};
    Phase state[] = {COMPLETE,COMPLETE,COMPLETE,COMPLETE,CANCELED,FAILED,PENDING};
    for (int i=0;i<7;++i) {
        sim.jobs[i].task = {600+i,1,2,1,priority[i],release[i]};
        sim.jobs[i].state = state[i];
        sim.jobs[i].assigned = assigned[i];
        sim.jobs[i].ended = state[i]==COMPLETE ? assigned[i]+1 : -1;
        if (state[i]==COMPLETE) sim.jobs[i].owner = 0;
    }
    return sim;
}

static bool checkWaitDistribution() {
    Fleet sim = waitSample(SCORE);
    vector<int> all = groupWaits(sim,0);
    vector<int> expected = {0,2,4,10};
    if (all!=expected) return false;
    if (groupWaits(sim,1)!=vector<int>{2}) return false;
    if (groupWaits(sim,2)!=vector<int>{4}) return false;
    if (groupWaits(sim,3)!=vector<int>{0,10}) return false;

    if (waitPercentile(expected,0.5)!=2) return false;
    if (waitPercentile(expected,0.9)!=10) return false;
    if (waitPercentile(expected,0.25)!=0) return false;
    if (waitPercentile(expected,1.0)!=10) return false;
    if (waitPercentile({},0.5)!=-1) return false;
    if (waitPercentile(expected,0.0)!=-1 || waitPercentile(expected,1.1)!=-1) return false;

    vector<Fleet> runs = {waitSample(FIFO),waitSample(SCORE)};
    vector<DelayRow> rows = compareDelays(runs);
    if (rows.size()!=8) return false;
    if (rows[0].label.find("先到先服务")==string::npos || rows[0].count!=4 ||
        rows[0].median!=2 || rows[0].p90!=10 || rows[0].longest!=10 ||
        rows[0].mean10!=40) return false;
    if (rows[4].label.find("综合评分")==string::npos || rows[4].median!=2) return false;
    ostringstream out;
    printDelays(out,runs);
    if (out.str().find("中位 2")==string::npos) return false;
    if (out.str().find("P90 10")==string::npos) return false;

    // 没有已送达订单时，统计显示缺失而不是 0。
    Fleet empty = waitSample(FIFO);
    for (Job& job : empty.jobs) job.state = CANCELED;
    vector<DelayRow> none = compareDelays({empty});
    if (none.size()!=4 || none[0].count!=0 || none[0].median!=-1 || none[0].p90!=-1) return false;
    ostringstream missing;
    printDelays(missing,{empty});
    return missing.str().find("平均 --  中位 --  P90 --")!=string::npos;
}

static bool checkAllCanceled() {
    Map m = campusMap();
    Fleet f(m,ASTAR,NEAREST);
    if (!f.setup({{7,1,8,1,3,0},{9,3,4,2,2,0}},1,100)) return false;
    if (!f.cancel(7) || !f.cancel(9)) return false;
    f.run();
    Metrics s = summarize(f);
    if (s.done!=0 || s.cancelled!=2 || s.failed!=0 || s.totalWait!=0) return false;
    if (!groupWaits(f,0).empty()) return false;
    ostringstream out;
    f.print(out);
    if (out.str().find("已送达 0/2")==string::npos) return false;
    if (out.str().find("已完成订单平均等待 --")==string::npos) return false;
    if (out.str().find("最后送达轮次 --")==string::npos) return false;
    return out.str().find("高优先级平均等待 --")!=string::npos;
}

bool testTasks() {
    return checkTaskBookBoundary() && checkMergePreview() && checkMergeCommit() &&
           checkEmptyInput() && checkWaitDistribution() && checkAllCanceled();
}
