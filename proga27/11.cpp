#include <functional>
#include <future>
#include <iostream>
#include <mutex>
#include <numeric>
#include <vector>
using namespace std;
int sum(const vector<int> &v1, const vector<int> &v2) {
    return accumulate(v1.begin(), v1.end(), 0) + accumulate(v2.begin(), v2.end(), 0);
}
struct Hakaton {
    int winMoney;
    mutex m;
    explicit Hakaton(int amount) : winMoney(amount) {}
    bool CashOut(int x) {
        lock_guard<mutex> lock(m);
        if (x <= 0 || winMoney < x)
            return false;
        winMoney -= x;
        return true;
    }
};
int Bankomat(Hakaton &h) {
    int wallet = 0;
    while (h.CashOut(1000))
        wallet += 1000;
    return wallet;
}
long long big_calc(int limit) {
    long long total = 0;
    for (int i = 1; i <= limit; ++i)
        total += 1LL * i * i;
    return total;
}
int main() {
    cout << "1 — сумма векторов, 2 — банкоматы, 3 — async-вычисление: ";
    int choice;
    if (!(cin >> choice))
        return 1;
    if (choice == 1) {
        vector<int> v1 = {1, 2, 3}, v2 = {1, 2};
        cout << "Сумма: " << sum(v1, v2) << '\n';
    } else if (choice == 2) {
        Hakaton h(150000);
        vector<future<int>> ivans;
        for (int i = 0; i < 6; ++i)
            ivans.push_back(async(launch::async, Bankomat, ref(h)));
        int received = 0;
        for (auto &ivan : ivans)
            received += ivan.get();
        cout << "Получено: " << received << "\nОстаток: " << h.winMoney << '\n';
    } else if (choice == 3) {
        auto first = async(launch::async, big_calc, 10000);
        auto second = async(launch::async, big_calc, 20000);
        cout << "Результат 1: " << first.get() << "\nРезультат 2: " << second.get() << '\n';
    } else {
        cout << "Неизвестный пример.\n";
        return 1;
    }
}
