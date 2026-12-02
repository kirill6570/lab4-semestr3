// Задание 3. Вариант 1. Алгоритм банкира.
#pragma once
#include <string>
#include <vector>

using namespace std;

struct Banker {
    vector<vector<int>> allocation, maximum;
    vector<int> available;
    void validate() const;
    vector<int> safeSequence() const;
    string request(int process, const vector<int> &values);
};
void runBankersAlgorithm();
bool testBanker();
