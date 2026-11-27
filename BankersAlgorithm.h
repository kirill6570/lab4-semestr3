#pragma once
#include <string>
#include <vector>
struct Banker {
    std::vector<std::vector<int>> allocation, maximum;
    std::vector<int> available;
    void validate() const;
    std::vector<int> safeSequence() const;
    std::string request(int process, const std::vector<int> &values);
};
void runBankersAlgorithm();
bool testBanker();
