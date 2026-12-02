// Задание 3. Вариант 1. Алгоритм банкира.
#include "BankersAlgorithm.h"
#include "Common.h"

using namespace std;
void Banker::validate() const {
    if (allocation.empty() || maximum.size() != allocation.size() || available.empty())
        throw runtime_error("Неверные размеры матриц");
    for (int a : available)
        if (a < 0 || a > 1000000)
            throw runtime_error("Неверное число ресурсов");
    for (size_t i = 0; i < allocation.size(); ++i) {
        if (allocation[i].size() != available.size() || maximum[i].size() != available.size())
            throw runtime_error("Неверные размеры строк");
        for (size_t j = 0; j < available.size(); ++j)
            if (allocation[i][j] < 0 || maximum[i][j] < allocation[i][j] || maximum[i][j] > 1000000)
                throw runtime_error("Требуется 0 <= Allocation <= Max <= 1000000");
    }
}
vector<int> Banker::safeSequence() const {
    validate();
    auto work = available;
    vector<bool> finished(allocation.size());
    vector<int> sequence;
    while (sequence.size() < allocation.size()) {
        bool progress = false;
        for (size_t i = 0; i < allocation.size(); ++i) {
            if (finished[i])
                continue;
            bool enough = true;
            for (size_t j = 0; j < work.size(); ++j)
                if (maximum[i][j] - allocation[i][j] > work[j])
                    enough = false;
            if (enough) {
                for (size_t j = 0; j < work.size(); ++j)
                    work[j] += allocation[i][j];
                finished[i] = true;
                sequence.push_back(int(i));
                progress = true;
            }
        }
        if (!progress)
            return {}; // Небезопасность не означает уже возникший deadlock.
    }
    return sequence;
}
string Banker::request(int pid, const vector<int> &req) {
    validate();
    if (pid < 0 || pid >= int(allocation.size()) || req.size() != available.size())
        return "INVALID";
    for (size_t j = 0; j < req.size(); ++j)
        if (req[j] < 0 || req[j] > maximum[pid][j] - allocation[pid][j])
            return "EXCEEDS_NEED";
    for (size_t j = 0; j < req.size(); ++j)
        if (req[j] > available[j])
            return "WAIT_AVAILABLE";
    // Пробная выдача на копии: исходные данные не меняются при отказе.
    Banker trial = *this;
    for (size_t j = 0; j < req.size(); ++j) {
        trial.available[j] -= req[j];
        trial.allocation[pid][j] += req[j];
    }
    if (trial.safeSequence().empty())
        return "WAIT_UNSAFE";
    *this = move(trial);
    return "GRANTED";
}
namespace {
Banker demo() {
    return {{{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}},
            {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}},
            {3, 3, 2}};
}
vector<int> row(const string &prompt, int count) {
    istringstream in(readLine(prompt));
    vector<int> v(count);
    long long n;
    string extra;
    for (int &x : v) {
        if (!(in >> n) || n < 0 || n > 1000000)
            throw runtime_error("Неверный вектор ресурсов");
        x = int(n);
    }
    if (in >> extra)
        throw runtime_error("Лишние числа в строке");
    return v;
}
void show(const Banker &b) {
    cout << "PID | Allocation | Max | Need\n";
    for (size_t i = 0; i < b.allocation.size(); ++i) {
        cout << 'P' << i << " | ";
        for (int v : b.allocation[i])
            cout << v << ' ';
        cout << "| ";
        for (int v : b.maximum[i])
            cout << v << ' ';
        cout << "| ";
        for (size_t j = 0; j < b.available.size(); ++j)
            cout << b.maximum[i][j] - b.allocation[i][j] << ' ';
        cout << '\n';
    }
    cout << "Available: ";
    for (int x : b.available)
        cout << x << ' ';
    cout << '\n';
    auto seq = b.safeSequence();
    if (seq.empty())
        cout << "Небезопасное состояние: безопасная последовательность не найдена. Это не "
                "доказательство deadlock.\n";
    else {
        cout << "Безопасная последовательность: ";
        for (int i : seq)
            cout << 'P' << i << ' ';
        cout << '\n';
    }
}
}
void runBankersAlgorithm() {
    cout << "\nЗадание 3, вариант 1. Алгоритм банкира\n";
    Banker b;
    int mode = readInt("1 — контрольный пример, 2 — ручной ввод: ", 1, 2);
    if (mode == 1)
        b = demo();
    else {
        int n = readInt("Процессов [1..100]: ", 1, 100),
            m = readInt("Видов ресурсов [1..20]: ", 1, 20);
        b.available = row("Available, числа через пробел: ", m);
        for (int i = 0; i < n; ++i)
            b.allocation.push_back(row("Allocation P" + to_string(i) + ": ", m));
        for (int i = 0; i < n; ++i)
            b.maximum.push_back(row("Max P" + to_string(i) + ": ", m));
    }
    b.validate();
    show(b);
    while (readInt("1 — запрос ресурсов, 0 — назад: ", 0, 1) == 1) {
        int pid = readInt("Номер процесса (с нуля): ", 0, int(b.allocation.size()) - 1);
        auto req = row("Запрос, числа через пробел: ", int(b.available.size()));
        string status = b.request(pid, req);
        cout << "Результат запроса: " << status << '\n';
        if (status == "GRANTED")
            cout << "Ресурсы выделены.\n";
        else if (status == "EXCEEDS_NEED")
            cout << "Запрос превышает оставшуюся потребность.\n";
        else
            cout << "Запрос не выдан, состояние сохранено.\n";
        show(b);
    }
}
bool testBanker() {
    auto b = demo();
    if (b.safeSequence() != vector<int>({1, 3, 4, 0, 2}))
        return false;
    auto old = b.available;
    if (b.request(0, {0, 0, 2}) != "WAIT_UNSAFE" || b.available != old)
        return false;
    if (b.request(1, {1, 0, 2}) != "GRANTED" || b.available != vector<int>({2, 3, 0}))
        return false;
    if (b.request(1, {2, 0, 0}) != "EXCEEDS_NEED")
        return false;
    Banker unsafe = {{{1}, {1}}, {{2}, {2}}, {0}};
    return unsafe.safeSequence().empty();
}
