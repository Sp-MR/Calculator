// ทดสอบตรรกะเครื่องคิดเลข (ไม่ต้องมี Qt)
//   g++ -std=c++17 -Wall -Wextra test_engine.cpp -o test_engine && ./test_engine
#include <cmath>
#include <iostream>
#include <string>

#include "calc_engine.hpp"

static int failures = 0;
static int checks = 0;

static void expectValue(const std::string& expr, double expected) {
    ++checks;
    try {
        double got = calc::evaluate(expr);
        if (std::fabs(got - expected) > 1e-12 * std::fmax(1.0, std::fabs(expected))) {
            std::cout << "FAIL  " << expr << " = " << got << "  (expected " << expected << ")\n";
            ++failures;
        }
    } catch (const std::exception& e) {
        std::cout << "FAIL  " << expr << " threw: " << e.what() << "\n";
        ++failures;
    }
}

static void expectError(const std::string& expr) {
    ++checks;
    try {
        double got = calc::evaluate(expr);
        std::cout << "FAIL  \"" << expr << "\" should be an error, got " << got << "\n";
        ++failures;
    } catch (const calc::Error&) {
    }
}

static void expectDisplay(double v, const std::string& expected) {
    ++checks;
    std::string got = calc::toDisplay(v).text;
    if (got != expected) {
        std::cout << "FAIL  display(" << calc::toPlain(v) << ") = " << got << "  (expected " << expected << ")\n";
        ++failures;
    }
}

static void expectDisplayOf(const std::string& expr, const std::string& expected) {
    ++checks;
    std::string got = calc::toDisplay(calc::evaluate(expr)).text;
    if (got != expected) {
        std::cout << "FAIL  display(" << expr << ") = " << got << "  (expected " << expected << ")\n";
        ++failures;
    }
}

static void expectText(const std::string& got, const std::string& expected, const char* what) {
    ++checks;
    if (got != expected) {
        std::cout << "FAIL  " << what << ": got \"" << got << "\"  (expected \"" << expected << "\")\n";
        ++failures;
    }
}

int main() {
    // ---- การคำนวณ + คูณโดยนัย
    expectValue("85(5)", 425);
    expectValue("2(3+4)", 14);
    expectValue("(2+3)(4+1)", 25);
    expectValue("(2)3", 6);
    expectValue("2(3)^2", 18);
    expectValue("(1+2)(3+4)(5)", 105);
    expectValue("8/2(2)", 8);
    expectValue("50%", 0.5);
    expectValue("50%3", 1.5);
    expectValue("200+10%", 200.1);
    expectValue("200*10%", 20);
    expectValue("-2^2", -4);
    expectValue("2^-1", 0.5);
    expectValue("2^3^2", 512);
    expectValue("2^3%", 0.08);
    expectValue("5+-3", 2);
    expectValue("5--3", 8);
    expectValue("5*-3", -15);
    expectValue("1.5+.5", 2);
    expectValue("5.+1", 6);
    expectValue("0.1+0.2", 0.30000000000000004);
    expectValue("1/3", 1.0 / 3.0);
    expectValue("2(3+4)", 2 * 3 + 2 * 4);  // แจกแจง

    // ---- ต้อง ERROR
    for (const char* bad : {"", "1/0", "(", ")", "()", "1.2.3", ".", "5+*3", "5+", "*5", "0^-1",
                            "(-8)^(1/3)", "10^400", "10^400*1.5", "1/(2-2)", "2(", "((2)"})
        expectError(bad);

    // ---- สัญกรณ์วิทยาศาสตร์
    expectDisplay(123456789, "1.235 × 10⁸");
    expectDisplay(99999999, "99999999");
    expectDisplay(100000000, "1 × 10⁸");
    expectDisplay(12345678900.0, "1.235 × 10¹⁰");
    expectDisplay(-123456789, "-1.235 × 10⁸");
    expectDisplay(999960000, "1 × 10⁹");        // 9.9996 -> ปัดเป็น 10 -> 1 × 10⁹
    expectDisplay(0.001, "0.001");
    expectDisplay(1.0 / 3.0, "0.3333333333333333");
    expectDisplay(0.0001, "1 × 10⁻⁴");
    expectDisplay(0.0005, "5 × 10⁻⁴");
    expectDisplay(0.00015, "1.5 × 10⁻⁴");
    expectDisplay(0.00099996, "1 × 10⁻³");
    expectDisplay(-0.00012345, "-1.235 × 10⁻⁴");
    expectDisplay(0.0000123456, "1.235 × 10⁻⁵");
    expectDisplay(1.0005 * 100000000, "1.001 × 10⁸");   // 1.0005 -> ปัดขึ้น (half-up)
    expectDisplay(1.2345e8, "1.235 × 10⁸");              // ...ลงท้าย 5 ปัดขึ้น
    expectDisplay(1.2344e8, "1.234 × 10⁸");
    expectDisplay(0, "0");
    expectDisplay(-0.0, "0");
    expectDisplay(1e300, "1 × 10³⁰⁰");
    expectDisplayOf("1000000*1000000", "1 × 10¹²");
    expectDisplayOf("2^100", "1.268 × 10³⁰");
    expectDisplayOf("85(5)", "425");

    // ---- ข้อความธรรมดา (ใช้คิดต่อ ต้องไม่มี e-notation)
    expectText(calc::toPlain(1.23456e-05), "0.0000123456", "toPlain small");
    expectText(calc::toPlain(12345678900.0), "12345678900", "toPlain big");
    expectText(calc::toPlain(-0.5), "-0.5", "toPlain neg");
    expectText(calc::toPlain(0.30000000000000004), "0.30000000000000004", "toPlain 0.1+0.2");

    // ---- Model (ลำดับการกดปุ่ม)
    {
        calc::Model m;
        expectText(m.display().text, "0", "initial");
        m.press("1"); m.press("6"); m.squareRoot();
        expectText(m.display().text, "4", "sqrt(16)");
        m.clear();
        m.press("2"); m.press("^"); m.press("3"); m.equal();
        expectText(m.display().text, "8", "2^3");
        m.press("+"); m.press("2"); m.equal();
        expectText(m.display().text, "10", "continue after =");
        m.backspace();
        expectText(m.display().text, "1", "backspace");
        m.backspace(); m.backspace();
        expectText(m.display().text, "0", "backspace to empty");
        m.press("-"); m.press("4"); m.squareRoot();
        expectText(m.display().text, "ERROR", "sqrt negative");
        m.clear();
        for (const char* d : {"1", "2", "3", "4", "5", "6", "7", "8", "9"}) m.press(d);
        m.equal();
        expectText(m.display().text, "1.235 × 10⁸", "sci shown");
        expectText(m.expression(), "123456789", "raw kept");
        ++checks;
        if (!m.display().sci || m.display().mantissa != "1.235" || m.display().exponent != 8) {
            std::cout << "FAIL  display struct fields\n";
            ++failures;
        }
        m.press("+"); m.press("1"); m.equal();
        expectText(m.expression(), "123456790", "full precision continues");
        m.clear();
        m.press("1"); m.press("/"); m.press("0"); m.equal();
        expectText(m.display().text, "ERROR", "div by zero");
        m.clear();
        m.equal();
        expectText(m.display().text, "ERROR", "empty equal");
    }

    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
