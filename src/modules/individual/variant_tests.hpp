#pragma once
#include "variant_mine.hpp"
#include <vector>
#include <utility>

namespace TaskVariant {
inline std::vector<std::pair<string, bool>> test_cases() {
    std::vector<std::pair<string, bool>> cases;
    auto check = [&](bool ok, const char* label) {
        cases.emplace_back(label, ok);
    };
    auto bad = [](Input x) {
        try { calculate(x); }
        catch (const Error&) { return true; }
        return false;
    };
    auto broken = [](string_view s) {
        return !parse(s).parse_error.empty();
    };
    Input x{12000000, 900000, 1500000, 300000, 360, 30};
    Output y = calculate(x);
    check(y.average == 1200000 && y.turnover == 10 && y.dso == 36
        && y.gap == 200000 && y.share == 20 && y.status == 1,
        "Контрольный пример");
    x.target = 36;
    check(calculate(x).status == 0, "Равенство");
    x.target = 40;
    check(calculate(x).status == -1, "Ниже цели");
    y = calculate({100, 20, 0, 0, 30, 3});
    check(!y.share && y.dso == 3, "Нет долга на конец");
    check(calculate({1,0,1,1,1,1}).share == 100, "Весь долг просрочен");
    check(calculate({1,0,1,0,1,1}).average == 0.5L, "Полрубля");
    check(calculate({cap,cap,cap,0,366,365}).dso == 366, "Максимум");
    check(calculate({100000,1000,1001,0,100,1}).status == 1,
          "Сравнение до округления");
    check(bad({0,1,1,0,30,1}), "Нулевые продажи");
    check(bad({1,0,0,0,30,1}), "Нулевой средний долг");
    check(bad({1,-1,2,0,30,1}), "Отрицательный долг");
    check(bad({1,1,2,3,30,1}), "Лишняя просрочка");
    check(bad({cap+1,1,1,0,1,1}), "Превышение лимита");
    check(bad({1,1,1,0,0,1}), "Нулевой период");
    check(bad({1,1,1,0,367,1}), "Слишком длинный период");
    check(bad({1,1,1,0,1,0}), "Нулевая цель");
    check(bad({1,1,1,0,1,366}), "Слишком большая цель");
    check(broken("{}"), "Неполный объект");
    check(broken(R"({"sales":1,"sales":2})"), "Повтор поля");
    auto data = R"({"days":30,"closing":0,"opening":20,)"
                R"("overdue":0,"target":3,"sales":100})";
    auto json = to_json(calculate(parse(data)));
    check(json == R"({"average":10,"turnover":10,"dso":3,)"
        R"("gap":0,"share":null,"status":0})", "Полный цикл JSON");
    return cases;
}
}
