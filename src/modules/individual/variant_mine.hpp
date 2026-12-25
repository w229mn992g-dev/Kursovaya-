#ifndef ILIN_VARIANT_MINE_HPP
#define ILIN_VARIANT_MINE_HPP
#include <array>
#include <charconv>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace TaskVariant {
using Int = long long;
using std::string;
using std::string_view;
using Error = std::invalid_argument;
constexpr Int cap = 1'000'000'000'000LL;
struct Input {
    Int sales, opening, closing, overdue, days, target;
    string parse_error{};
};
struct Output {
    long double average, turnover, dso, gap;
    std::optional<long double> share;
    int status; // -1 раньше цели, 0 точно в срок, 1 позже цели
};

inline string validate(const Input& x) {
    if (!x.parse_error.empty()) return x.parse_error;
    if (x.sales < 1 || x.sales > cap)
        return "Продажи должны быть от 1 до 10^12 руб.";
    for (Int v : {x.opening, x.closing, x.overdue})
        if (v < 0 || v > cap)
            return "Сумма долга вне диапазона 0..10^12 руб.";
    if (x.overdue > x.closing)
        return "Просрочка больше конечного остатка.";
    if (x.opening + x.closing == 0)
        return "Оба остатка нулевые. Оборот не определён.";
    if (x.days < 1 || x.days > 366)
        return "Длина периода должна быть от 1 до 366 дней.";
    if (x.target < 1 || x.target > 365)
        return "Целевой срок должен быть от 1 до 365 дней.";
    return {};
}

inline Output calculate(const Input& x) {
    auto err = validate(x);
    if (!err.empty()) throw Error(err);
    const Int sum = x.opening + x.closing;
    const Int diff = sum * x.days - 2 * x.sales * x.target;
    Output y{};
    y.average = sum / 2.0L;
    y.turnover = x.sales / y.average;
    y.dso = y.average * x.days / x.sales;
    y.gap = diff / (2.0L * x.days);
    if (x.closing > 0)
        y.share = 100.0L * x.overdue / x.closing;
    y.status = (diff > 0) - (diff < 0);
    return y;
}

inline Int integer(string_view s) {
    Int n = 0;
    if (s.empty()) throw Error("Пустое поле.");
    auto end = s.data() + s.size();
    auto r = std::from_chars(s.data(), end, n);
    if (r.ec != std::errc{} || r.ptr != end)
        throw Error("Требуется целое число без пробелов.");
    return n;
}

// Плоский объект с шестью целочисленными полями.
inline Input read_fields(string_view s) {
    constexpr std::array<string_view, 6> keys = {
        "sales", "opening", "closing", "overdue", "days", "target"
    };
    std::array<Int, 6> a{};
    std::array<bool, 6> seen{};
    auto skip = [&]() {
        auto n = s.find_first_not_of(" \t\r\n");
        s.remove_prefix(n == s.npos ? s.size() : n);
    };
    auto take = [&](char ch) {
        skip();
        if (s.empty() || s.front() != ch)
            throw Error("Нарушена структура JSON.");
        s.remove_prefix(1);
    };
    take('{');
    for (unsigned i = 0; i < keys.size(); ++i) {
        if (i) take(',');
        take('"');
        auto k = s.find('"');
        if (k == s.npos) throw Error("Нет конца имени.");
        auto key = s.substr(0, k);
        s.remove_prefix(k + 1);
        unsigned j = 0;
        while (j < keys.size() && keys[j] != key) ++j;
        if (j == keys.size() || seen[j])
            throw Error("Неизвестное или повторное поле.");
        seen[j] = true;
        take(':');
        skip();
        auto t = s.find_first_of(",} \n\t\r");
        auto v = s.substr(0, t);
        unsigned pos = !v.empty() && v.front() == '-';
        if (v.size() > pos + 1 && v[pos] == '0')
            throw Error("Лишний ноль слева.");
        a[j] = integer(v);
        s.remove_prefix(v.size());
    }
    take('}');
    skip();
    if (!s.empty()) throw Error("Данные после объекта.");
    return {a[0], a[1], a[2], a[3], a[4], a[5]};
}

inline Input parse(string_view body) {
    try {
        return read_fields(body);
    } catch (const Error& e) {
        Input x{};
        x.parse_error = e.what();
        return x;
    }
}

inline string to_json(const Output& y) {
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << std::setprecision(17)
       << "{\"average\":" << y.average
       << ",\"turnover\":" << y.turnover
       << ",\"dso\":" << y.dso
       << ",\"gap\":" << y.gap << ",\"share\":";
    if (y.share) os << *y.share;
    else os << "null";
    os << ",\"status\":" << y.status << "}";
    return os.str();
}
} // namespace TaskVariant
#endif
