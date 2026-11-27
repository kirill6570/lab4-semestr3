#include "BankVariant10.h"
#include "BankersAlgorithm.h"
#include "Common.h"
#include "RaceCondition.h"

using namespace std;

enum Task { TaskExit = 0, TaskRace, TaskBankOperations, TaskBanker };

int main(int argc, char **argv) {
    try {
        if (argc == 2 && string(argv[1]) == "--self-test") {
            if (!testRace() || !testBank() || !testBanker())
                throw runtime_error("Проверка не пройдена");
            cout << "SELF_TEST_OK\n";
            return 0;
        }
        auto run = [](int task) {
            switch (task) {
            case TaskRace:
                runRaceCondition();
                break;
            case TaskBankOperations:
                runBankVariant10();
                break;
            case TaskBanker:
                runBankersAlgorithm();
                break;
            }
        };
        if (argc == 2) {
            auto n = integer(argv[1]);
            if (n < TaskRace || n > TaskBanker)
                throw runtime_error("Аргумент: 1, 2, 3 или --self-test");
            run(int(n));
            return 0;
        }
        if (argc != 1)
            throw runtime_error("Слишком много аргументов");
        for (;;) {
            cout << "\nЛР4: 1 — ASCII-гонка, 2 — банковские операции, 3 — банкир, 0 — выход\n";
            int n = readInt("Выбор: ", TaskExit, TaskBanker);
            if (n == TaskExit)
                break;
            run(n);
        }
    } catch (const exception &e) {
        cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}
