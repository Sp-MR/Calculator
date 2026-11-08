// calc_engine.hpp
// ตรรกะของเครื่องคิดเลข (ไม่พึ่ง GUI ใด ๆ ใช้ C++17 มาตรฐานล้วน)
//  - ตัวอ่านนิพจน์ (+ - * / ^ % วงเล็บ และการคูณโดยนัย เช่น 85(5) = 85*5)
//  - การจัดรูปแบบผลลัพธ์ (สัญกรณ์วิทยาศาสตร์ a × 10ⁿ)
//  - Model: สถานะของเครื่องคิดเลข (ปุ่มกดต่าง ๆ)
#pragma once

#include <cctype>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

namespace calc {

struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

namespace detail {

inline double checked(double v) {
    if (!std::isfinite(v)) throw Error("overflow or undefined");
    return v;
}

// ลำดับความสำคัญ (ต่ำ -> สูง):  + -   <   * / และคูณโดยนัย   <   เครื่องหมายหน้าตัวเลข
//                               <   %   <   ^ (ซ้อนจากขวา)   <   ตัวเลข / ( )
class Parser {
public:
    explicit Parser(const std::string& text) : s_(text) {}

    double run() {
        double v = expr();
        if (peek() != '\0' || i_ != s_.size()) throw Error("syntax error");
        return v;
    }

private:
    static constexpr int kMaxDepth = 400;

    struct DepthGuard {
        int& d;
        explicit DepthGuard(int& x) : d(x) { ++d; }
        ~DepthGuard() { --d; }
    };

    const std::string& s_;
    std::size_t i_ = 0;
    int depth_ = 0;

    char peek() {
        while (i_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[i_]))) ++i_;
        return i_ < s_.size() ? s_[i_] : '\0';
    }

    static bool startsNumber(char c) {
        return std::isdigit(static_cast<unsigned char>(c)) || c == '.';
    }

    double expr() {
        double v = term();
        for (;;) {
            char c = peek();
            if (c == '+') { ++i_; v = checked(v + term()); }
            else if (c == '-') { ++i_; v = checked(v - term()); }
            else return v;
        }
    }

    double term() {
        double v = unary();
        for (;;) {
            char c = peek();
            if (c == '*') {
                ++i_;
                v = checked(v * unary());
            } else if (c == '/') {
                ++i_;
                double d = unary();
                if (d == 0) throw Error("division by zero");
                v = checked(v / d);
            } else if (c == '(' || startsNumber(c)) {
                // คูณโดยนัย: 85(5), (2+3)(4), (2)3, 50%3
                v = checked(v * unary());
            } else {
                return v;
            }
        }
    }

    double unary() {
        DepthGuard guard(depth_);
        if (depth_ > kMaxDepth) throw Error("too deeply nested");
        char c = peek();
        if (c == '-') { ++i_; return -unary(); }
        if (c == '+') { ++i_; return unary(); }
        return percent();
    }

    double percent() {
        double v = power();
        while (peek() == '%') {
            ++i_;
            v /= 100.0;
        }
        return v;
    }

    double power() {
        double base = primary();
        if (peek() == '^') {
            ++i_;
            return checked(std::pow(base, exponent()));
        }
        return base;
    }

    // เลขชี้กำลังรับเครื่องหมายได้ (2^-3) แต่ไม่กลืน % ที่อยู่ท้าย (2^3% = (2^3)/100)
    double exponent() {
        DepthGuard guard(depth_);
        if (depth_ > kMaxDepth) throw Error("too deeply nested");
        char c = peek();
        if (c == '-') { ++i_; return -exponent(); }
        if (c == '+') { ++i_; return exponent(); }
        return power();
    }

    double primary() {
        char c = peek();
        if (c == '(') {
            ++i_;
            double v = expr();
            if (peek() != ')') throw Error("missing )");
            ++i_;
            return v;
        }
        if (startsNumber(c)) return number();
        throw Error("syntax error");
    }

    double number() {
        std::size_t start = i_;
        bool dot = false, digit = false;
        while (i_ < s_.size()) {
            char c = s_[i_];
            if (std::isdigit(static_cast<unsigned char>(c))) { digit = true; ++i_; }
            else if (c == '.' && !dot) { dot = true; ++i_; }
            else break;
        }
        if (!digit) throw Error("syntax error");
        if (i_ < s_.size() && s_[i_] == '.') throw Error("syntax error");  // 1.2.3

        // อ่านด้วย locale มาตรฐาน (จุดทศนิยมเป็น '.' เสมอ ไม่ขึ้นกับภาษาของเครื่อง)
        std::istringstream in(s_.substr(start, i_ - start));
        in.imbue(std::locale::classic());
        double v = 0;
        in >> v;
        if (in.fail()) throw Error("bad number");
        return checked(v);
    }
};

// เลขทศนิยมแบบสั้นที่สุดที่แปลงกลับได้ค่าเดิมพอดี (เหมือน repr ของ Python)
// ค่า = d0.d1d2d3... × 10^exp10
struct Decimal {
    bool zero = true;
    bool negative = false;
    std::string digits = "0";
    int exp10 = 0;
};

inline Decimal shortestDecimal(double v) {
    Decimal d;
    if (v == 0) return d;
    d.zero = false;
    d.negative = std::signbit(v);
    v = std::fabs(v);

    for (int prec = 0; prec <= 16; ++prec) {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << std::scientific << std::setprecision(prec) << v;
        std::string s = out.str();  // เช่น 1.2345e+05

        std::istringstream in(s);
        in.imbue(std::locale::classic());
        double back = 0;
        in >> back;

        if (back == v || prec == 16) {
            std::size_t e = s.find('e');
            std::string mant = s.substr(0, e);
            std::string digits;
            for (char c : mant)
                if (c != '.') digits += c;
            while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
            d.digits = digits;
            d.exp10 = std::stoi(s.substr(e + 1));
            break;
        }
    }
    return d;
}

inline std::string superscript(int n) {
    static const char* const kDigits[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
    std::string out;
    for (char c : std::to_string(n)) {
        if (c == '-') out += "⁻";
        else out += kDigits[c - '0'];
    }
    return out;
}

}  // namespace detail

// ---------------------------------------------------------------- API

// คำนวณนิพจน์ ถ้าผิดพลาดจะ throw calc::Error
inline double evaluate(const std::string& expression) {
    detail::Parser parser(expression);
    return parser.run();
}

// ข้อความตัวเลขธรรมดา (ไม่ใช้ e-notation) ใช้เก็บไว้คำนวณต่อ เช่น 0.0000123456
inline std::string toPlain(double v) {
    detail::checked(v);
    detail::Decimal d = detail::shortestDecimal(v);
    if (d.zero) return "0";

    const int n = static_cast<int>(d.digits.size());
    const int pos = d.exp10 + 1;  // จำนวนหลักก่อนจุดทศนิยม
    std::string out = d.negative ? "-" : "";
    if (pos >= n) out += d.digits + std::string(static_cast<std::size_t>(pos - n), '0');
    else if (pos > 0) out += d.digits.substr(0, pos) + "." + d.digits.substr(pos);
    else out += "0." + std::string(static_cast<std::size_t>(-pos), '0') + d.digits;
    return out;
}

struct Display {
    std::string text;      // ข้อความสำหรับแสดง (สัญกรณ์วิทยาศาสตร์ใช้ตัวยก Unicode)
    bool sci = false;      // เป็นสัญกรณ์วิทยาศาสตร์หรือไม่
    std::string mantissa;  // เช่น "-1.235"   (เมื่อ sci)
    int exponent = 0;      // เช่น 8           (เมื่อ sci)
};

// >= 100,000,000 หรือ < 0.001 -> a × 10ⁿ  (1 <= |a| < 10, ทศนิยมสูงสุด 3 ตำแหน่ง ปัดแบบ half-up)
inline Display toDisplay(double v) {
    detail::checked(v);
    Display out;
    const double a = std::fabs(v);

    if (v != 0 && (a >= 1e8 || a < 1e-3)) {
        detail::Decimal d = detail::shortestDecimal(v);
        std::string m = d.digits;
        while (m.size() < 5) m += '0';
        std::string head = m.substr(0, 4);  // d0 d1 d2 d3
        int e = d.exp10;

        if (m[4] >= '5') {  // ปัดขึ้นตามหลักคณิตศาสตร์
            int k = 3;
            while (k >= 0) {
                if (head[k] == '9') { head[k] = '0'; --k; }
                else { ++head[k]; break; }
            }
            if (k < 0) { head = "1000"; ++e; }  // 9.9996 -> 10.000 -> 1 × 10^(n+1)
        }

        std::string frac = head.substr(1);
        while (!frac.empty() && frac.back() == '0') frac.pop_back();

        out.sci = true;
        out.mantissa = std::string(d.negative ? "-" : "") + head[0] + (frac.empty() ? "" : "." + frac);
        out.exponent = e;
        out.text = out.mantissa + " × 10" + detail::superscript(e);
    } else {
        out.text = toPlain(v);
    }
    return out;
}

// สถานะของเครื่องคิดเลข: GUI แค่เรียกเมธอดเหล่านี้แล้วแสดง display()
class Model {
public:
    Model() { showExpression(); }

    const Display& display() const { return display_; }
    const std::string& expression() const { return expression_; }

    void press(const std::string& s) { expression_ += s; showExpression(); }
    void clear() { expression_.clear(); showExpression(); }
    void backspace() {
        if (!expression_.empty()) expression_.pop_back();
        showExpression();
    }

    void equal() {
        try {
            finish(evaluate(expression_));
        } catch (const std::exception&) {
            fail();
        }
    }

    void squareRoot() {
        try {
            double v = evaluate(expression_);
            if (v < 0) throw Error("square root of a negative number");
            finish(std::sqrt(v));
        } catch (const std::exception&) {
            fail();
        }
    }

private:
    std::string expression_;
    Display display_;

    void showExpression() {
        display_ = Display();
        display_.text = expression_.empty() ? "0" : expression_;
    }

    // เก็บค่าเต็มไว้ในนิพจน์ (คิดต่อได้) แต่แสดงผลแบบจัดรูปแล้ว
    void finish(double v) {
        Display d = toDisplay(v);
        expression_ = toPlain(v);
        display_ = d;
    }

    void fail() {
        expression_.clear();
        display_ = Display();
        display_.text = "ERROR";
    }
};

}  // namespace calc
