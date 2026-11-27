#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

inline string readLine(const string &prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s))
        throw runtime_error("Ввод завершен");
    return s;
}
inline long long integer(const string &s) {
    istringstream in(s);
    long long x;
    char extra;
    if (!(in >> x) || (in >> extra))
        throw runtime_error("Ожидалось целое число");
    return x;
}
inline int readInt(const string &prompt, int lo, int hi) {
    auto n = integer(readLine(prompt));
    if (n < lo || n > hi)
        throw runtime_error("Число вне допустимого диапазона");
    return static_cast<int>(n);
}

inline int dateKey(const string &s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-')
        throw runtime_error("Формат даты: ГГГГ-ММ-ДД");
    for (size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
            throw runtime_error("Некорректная дата");
    int y = stoi(s.substr(0, 4)), m = stoi(s.substr(5, 2)), d = stoi(s.substr(8, 2));
    int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 1 || m < 1 || m > 12)
        throw runtime_error("Некорректная дата");
    if (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0))
        days[2] = 29;
    if (d < 1 || d > days[m])
        throw runtime_error("Некорректная дата");
    return y * 10000 + m * 100 + d;
}
// Деньги хранятся целым числом копеек без ошибок double.
inline int64_t money(const string &s) {
    auto dot = s.find('.');
    string a = s.substr(0, dot), b = dot == string::npos ? "" : s.substr(dot + 1);
    if (a.empty() || b.size() > 2 || (dot != string::npos && b.empty()))
        throw runtime_error("Сумма: рубли или рубли.копейки");
    for (char c : a + b)
        if (c < '0' || c > '9')
            throw runtime_error("Сумма должна быть неотрицательной");
    if (a.size() > 11)
        throw runtime_error("Слишком большая сумма");
    auto rub = stoll(a);
    if (b.size() == 1)
        b += '0';
    auto result = rub * 100 + (b.empty() ? 0 : stoi(b));
    if (result > 1000000000000LL)
        throw runtime_error("Максимум: 10 миллиардов рублей на запись");
    return result;
}
inline string moneyText(int64_t n) {
    ostringstream out;
    out << n / 100 << '.' << setw(2) << setfill('0') << n % 100;
    return out.str();
}
inline double milliseconds(chrono::steady_clock::time_point start) {
    return chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
}
