// Задание 2. Вариант 10. Сумма банковских операций.
#include "BankVariant10.h"
#include "Common.h"
#include <future>
#include <random>

using namespace std;
namespace {
int64_t sumRange(const vector<Transaction> &data, int op, int from, int to, size_t begin,
                 size_t end) {
    int64_t sum = 0;
    for (size_t i = begin; i < end; ++i)
        if (data[i].operation == op && data[i].date >= from && data[i].date <= to)
            sum += data[i].amount;
    return sum;
}
}
int64_t singleSearch(const vector<Transaction> &data, int op, int from, int to) {
    return sumRange(data, op, from, to, 0, data.size());
}
int64_t multiSearch(const vector<Transaction> &data, int op, int from, int to, int workers) {
    if (workers < 1)
        throw runtime_error("Число потоков должно быть положительным");
    if (data.empty())
        return 0;
    workers = min(workers, int(data.size()));
    vector<future<int64_t>> tasks;
    // Каждая асинхронная задача возвращает независимую частичную сумму.
    for (int id = 0; id < workers; ++id) {
        tasks.push_back(async(launch::async, [&, id] {
            return sumRange(data, op, from, to, data.size() * id / workers,
                            data.size() * (id + 1) / workers);
        }));
    }
    int64_t result = 0;
    for (auto &task : tasks)
        result += task.get();
    return result;
}
void runBankVariant10() {
    cout << "\nЗадание 2, вариант 10. Сумма банковских операций, границы дат включены\n";
    int n = readInt("Число записей [0..1000000]: ", 0, 1000000),
        workers = readInt("Потоков [1..64]: ", 1, 64);
    int mode = readInt("Ввод: 1 — вручную, 2 — генерация: ", 1, 2);
    vector<Transaction> data;
    data.reserve(n);
    mt19937 gen(42);
    for (int i = 0; i < n; ++i) {
        Transaction t;
        if (mode == 1) {
            cout << "Запись " << i + 1 << '\n';
            t.holder = readLine("ФИО: ");
            if (t.holder.find_first_not_of(" \t") == string::npos)
                throw runtime_error("Пустое ФИО");
            t.card = readLine("Номер карты (12..19 цифр): ");
            if (t.card.size() < 12 || t.card.size() > 19 ||
                t.card.find_first_not_of("0123456789") != string::npos)
                throw runtime_error("Неверный номер карты");
            t.date = dateKey(readLine("Дата ГГГГ-ММ-ДД: "));
            t.operation = readInt("Операция 1-пополнение 2-снятие 3-перевод 4-оплата: ", 1, 4);
            t.amount = money(readLine("Сумма: "));
        } else {
            t.holder = "Вкладчик " + to_string(i + 1);
            t.card = to_string(4000000000000000LL + i);
            t.date = 20260000 + int(gen() % 12 + 1) * 100 + int(gen() % 28 + 1);
            t.operation = gen() % 4 + 1;
            t.amount = gen() % 100000000;
        }
        data.push_back(move(t));
    }
    int op = readInt("Искомая операция [1..4]: ", 1, 4);
    int from = dateKey(readLine("Начало периода ГГГГ-ММ-ДД: ")),
        to = dateKey(readLine("Конец периода ГГГГ-ММ-ДД: "));
    if (from > to)
        throw runtime_error("Начало периода позже конца");
    auto begin = chrono::steady_clock::now();
    auto a = singleSearch(data, op, from, to);
    double one = milliseconds(begin);
    begin = chrono::steady_clock::now();
    auto b = multiSearch(data, op, from, to, workers);
    double many = milliseconds(begin);
    cout << fixed << setprecision(6) << "Без многопоточности: " << moneyText(a) << " руб.; " << one
         << " мс\n"
         << "С многопоточностью: " << moneyText(b) << " руб.; " << many << " мс\n";
    if (a != b)
        throw runtime_error("Результаты не совпадают");
    cout << "Результаты совпадают: ДА\n";
    if (many > 0)
        cout << "Ускорение: " << one / many << '\n';
}
bool testBank() {
    vector<Transaction> data = {{"A", "000000000000", 20260101, 2, 10},
                                {"B", "000000000000", 20260131, 2, 20},
                                {"C", "000000000000", 20260201, 2, 999},
                                {"D", "000000000000", 20260115, 1, 999}};
    for (int n : {1, 2, 3, 8})
        if (multiSearch(data, 2, 20260101, 20260131, n) != 30)
            return false;
    return singleSearch(data, 2, 20260101, 20260131) == 30 && multiSearch({}, 2, 1, 2, 4) == 0 &&
           dateKey("2024-02-29") == 20240229 && money("0.01") == 1;
}
