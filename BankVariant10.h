// Задание 2. Вариант 10. Банковские операции.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

using namespace std;

struct Transaction {
    string holder, card;
    int date, operation;
    int64_t amount;
};
int64_t singleSearch(const vector<Transaction> &data, int op, int from, int to);
int64_t multiSearch(const vector<Transaction> &data, int op, int from, int to, int workers);
void runBankVariant10();
bool testBank();
