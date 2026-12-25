#include "src/modules/individual/variant_tests.hpp"

#include <iostream>
using namespace TaskVariant;

void print(const Output& y) {
    using std::cout;
    cout << std::fixed << std::setprecision(2)
         << "Средний долг, руб.       " << y.average
         << "\nОбороты за период        " << y.turnover
         << "\nСрок оплаты, дней        " << y.dso
         << "\nДолг минус цель, руб.    " << y.gap
         << "\nДоля просрочки, %        ";
    if (y.share) cout << *y.share;
    else cout << "нет долга на конец периода";
    cout << "\nИтог: ";
    if (y.status > 0) cout << "срок выше цели";
    else if (y.status < 0) cout << "срок ниже цели";
    else cout << "срок совпадает с целью";
    cout << ".\n";
}

Input readInput() {
    const char* labels[] = {
        "Продажи с отсрочкой, руб.", "Долг на начало, руб.",
        "Долг на конец, руб.", "Из него просрочено, руб.",
        "Дней в периоде", "Целевой срок, дней"
    };
    Int a[6]{};
    for (int i = 0; i < 6; ++i) {
        std::cout << labels[i] << ": ";
        string line;
        if (!std::getline(std::cin, line))
            throw Error("Ввод прерван.");
        a[i] = integer(line);
    }
    return {a[0], a[1], a[2], a[3], a[4], a[5]};
}

int tests() {
    int n = 0, ok = 0;
    for (const auto& [name, result] : test_cases()) {
        ++n;
        if (result) ++ok;
        std::cout << n << (result ? " OK   " : " FAIL ") << name << '\n';
    }
    std::cout << "Пройдено " << ok << " из " << n << ".\n";
    return ok == n ? 0 : 1;
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    try {
        if (argc == 2 && mode == "--test") return tests();
        if (argc == 2 && mode == "--json") {
            std::ostringstream body;
            body << std::cin.rdbuf();
            std::cout << to_json(calculate(parse(body.str()))) << '\n';
        } else if (argc == 1) {
            std::cout << "Дебиторская задолженность | целые рубли\n";
            print(calculate(readInput()));
        } else {
            throw Error("Допустимы режимы --test или --json.");
        }
        return 0;
    } catch (const Error& e) {
        if (mode == "--json")
            std::cout << "{\"error\":\"" << e.what() << "\"}\n";
        else std::cerr << "Ошибка: " << e.what() << '\n';
        return 2;
    }
}
