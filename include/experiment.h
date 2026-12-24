#pragma once
#include "robot.h"

struct Metrics {
    int done=0;
    int failed=0;
    int cancelled=0;
    int totalMoves=0;
    int lastArrival=0;
    int totalWait=0;
    int highWait=0;
    int highDone=0;
    int busyTicks=0;
    int waitTicks=0;
    int chargeTicks=0;
};

Metrics summarize(const Fleet& sim);
std::vector<Task> experimentTasks();
struct Trial {
    Policy policy;
    int count;
    int rounds;
    int conflicts;
    Metrics metrics;
};

bool experiments(const Map& m,std::ostream& out,std::vector<Trial>* rows=nullptr);
bool saveChart(int campus,const std::vector<Trial>& rows);
bool gridExperiment(std::ostream& out);
void experimentMenu(const Map& m);
