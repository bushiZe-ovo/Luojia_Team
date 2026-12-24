#pragma once
#include "algorithm.h"

int number(std::string prompt, int low, int high);
void listPlaces(const Map& m);
void report(const Map& m, Method method, const Result& result);
void showMap(Map& m, Method method);
bool runTests();
bool exportPreviews();
