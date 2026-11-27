#pragma once
#include <cstdint>
#include <string>
#include <vector>
struct Transaction {
    std::string holder, card;
    int date, operation;
    std::int64_t amount;
};
std::int64_t singleSearch(const std::vector<Transaction> &data, int op, int from, int to);
std::int64_t multiSearch(const std::vector<Transaction> &data, int op, int from, int to,
                         int workers);
void runBankVariant10();
bool testBank();
