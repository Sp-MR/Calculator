// main.cpp — Calculator (Qt Widgets, ใช้ได้ทั้ง Qt 5 และ Qt 6 บน macOS / Linux)
// ตรรกะการคำนวณอยู่ใน calc_engine.hpp ไฟล์นี้ทำหน้าที่แสดงผลเท่านั้น

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QColor>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPointF>
#include <QPolygonF>
#include <QPushButton>
#include <QResizeEvent>
#include <QSize>
#include <QString>
#include <QTextDocument>
#include <QWidget>

#include <algorithm>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "calc_engine.hpp"

namespace {

// ธีมสี
const QLatin1String kBorderColor("#0A3C8C");      // น้ำเงินเข้ม (กรอบ)
const QLatin1String kBackgroundColor("#2E7BD6");  // น้ำเงินอ่อนกว่า (พื้นหลัง)
const QLatin1String kPressedColor("#4A94EA");     // สีตอนกดปุ่ม
const QLatin1String kTextColor("white");          // ตัวเลขและเครื่องหมาย

const int kMargin = 8;          // ความกว้างกรอบรอบหน้าต่าง
const int kSpacing = 4;         // ช่องว่างระหว่างปุ่ม
const int kDisplayPadding = 10; // ระยะห่างข้อความจากขอบจอ

QIcon makeAppIcon() {
    QIcon icon;
    for (int size : {16, 32, 64, 128, 256, 512})
        icon.addFile(QStringLiteral(":/icons/icon-%1.png").arg(size), QSize(size, size));
    return icon;
}

#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
// ไอคอนปุ่มลบ (ลูกศรกรอบมีกากบาท) วาดเองด้วยโค้ด ไม่พึ่งฟอนต์
// เพราะฟอนต์บนมือถือไม่มีสัญลักษณ์ ⌫ จึงขึ้นเป็นสี่เหลี่ยม
QIcon makeBackspaceIcon(int size, qreal dpr) {
    const int physical = std::max(1, static_cast<int>(size * dpr));
    QPixmap pixmap(physical, physical);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(QColor(Qt::white), size * 0.07, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    const qreal s = size;
    QPolygonF key;
    key << QPointF(0.10 * s, 0.50 * s) << QPointF(0.30 * s, 0.20 * s) << QPointF(0.90 * s, 0.20 * s)
        << QPointF(0.90 * s, 0.80 * s) << QPointF(0.30 * s, 0.80 * s);
    painter.drawPolygon(key);
    painter.drawLine(QPointF(0.46 * s, 0.38 * s), QPointF(0.70 * s, 0.62 * s));
    painter.drawLine(QPointF(0.70 * s, 0.38 * s), QPointF(0.46 * s, 0.62 * s));
    painter.end();

    return QIcon(pixmap);
}
#endif

// แปลงผลลัพธ์เป็น HTML: สัญกรณ์วิทยาศาสตร์ใช้ <sup> จึงไม่ขึ้นกับว่าฟอนต์มีตัวยกหรือไม่
QString toHtml(const calc::Display& d) {
    const QString minus(QChar(0x2212));  // −
    const QString times(QChar(0x00D7));  // ×
    QString body;
    if (d.sci) {
        QString mantissa = QString::fromStdString(d.mantissa);
        if (mantissa.startsWith(QLatin1Char('-'))) mantissa = minus + mantissa.mid(1);
        QString exponent = d.exponent < 0 ? minus + QString::number(-d.exponent)
                                          : QString::number(d.exponent);
        body = mantissa + QStringLiteral(" ") + times + QStringLiteral(" 10<sup>") + exponent +
               QStringLiteral("</sup>");
    } else {
        body = QString::fromStdString(d.text).toHtmlEscaped();
    }
    return QStringLiteral("<span style=\"white-space:nowrap\">") + body + QStringLiteral("</span>");
}

}  // namespace

class CalculatorWindow : public QWidget {
public:
    CalculatorWindow() {
        setObjectName(QStringLiteral("root"));
        setAttribute(Qt::WA_StyledBackground, true);
        setWindowTitle(QStringLiteral("Calculator"));
        resize(420, 640);
        setMinimumSize(300, 460);
        setFocusPolicy(Qt::StrongFocus);  // ให้หน้าต่างรับการกดแป้นพิมพ์ (ปุ่มบนจอไม่แย่งโฟกัส)

        setStyleSheet(QStringLiteral(
                          "#root { background-color: %1; }"
                          "QPushButton { background-color: %2; color: %4; border: none; }"
                          "QPushButton:pressed { background-color: %3; }"
                          "QLabel#display { background-color: %2; color: %4; padding: 0px %5px; }")
                          .arg(kBorderColor, kBackgroundColor, kPressedColor, kTextColor)
                          .arg(kDisplayPadding));

        baseFont_ = QFontDatabase::systemFont(QFontDatabase::FixedFont);

        auto* grid = new QGridLayout(this);
        grid->setContentsMargins(kMargin, kMargin, kMargin, kMargin);
        grid->setSpacing(kSpacing);
        for (int c = 0; c < 4; ++c) grid->setColumnStretch(c, 1);
        for (int r = 0; r < 8; ++r) grid->setRowStretch(r, 1);

        display_ = new QLabel(this);
        display_->setObjectName(QStringLiteral("display"));
        display_->setTextFormat(Qt::RichText);
        display_->setWordWrap(false);
        display_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        display_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        grid->addWidget(display_, 0, 0, 1, 4);

        // (ข้อความบนปุ่ม, แถว, คอลัมน์, จำนวนคอลัมน์ที่ครอบ, การทำงาน)
        auto press = [this](const char* s) {
            return [this, s]() { model_.press(s); };
        };
        addButton(QStringLiteral("clear"), 1, 0, 2, [this]() { model_.clear(); });
        addButton(QStringLiteral("√"), 1, 2, 1, [this]() { model_.squareRoot(); });
        // ปุ่มลบ: มือถือใช้ ← (ฟอนต์ไม่มี ⌫ จึงขึ้นเป็นสี่เหลี่ยม) ส่วนคอมพิวเตอร์ใช้ ⌫ เหมือนเดิม
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
        addButton(QStringLiteral("←"), 1, 3, 1, [this]() { model_.backspace(); });
#else
        addButton(QStringLiteral("⌫"), 1, 3, 1, [this]() { model_.backspace(); });
#endif

        addButton(QStringLiteral("("), 2, 0, 1, press("("));
        addButton(QStringLiteral(")"), 2, 1, 1, press(")"));
        addButton(QStringLiteral("%"), 2, 2, 1, press("%"));
        addButton(QStringLiteral("^"), 2, 3, 1, press("^"));

        addButton(QStringLiteral("7"), 3, 0, 1, press("7"));
        addButton(QStringLiteral("8"), 3, 1, 1, press("8"));
        addButton(QStringLiteral("9"), 3, 2, 1, press("9"));
        addButton(QStringLiteral("/"), 3, 3, 1, press("/"));

        addButton(QStringLiteral("4"), 4, 0, 1, press("4"));
        addButton(QStringLiteral("5"), 4, 1, 1, press("5"));
        addButton(QStringLiteral("6"), 4, 2, 1, press("6"));
        addButton(QStringLiteral("*"), 4, 3, 1, press("*"));

        addButton(QStringLiteral("1"), 5, 0, 1, press("1"));
        addButton(QStringLiteral("2"), 5, 1, 1, press("2"));
        addButton(QStringLiteral("3"), 5, 2, 1, press("3"));
        addButton(QStringLiteral("-"), 5, 3, 1, press("-"));

        addButton(QStringLiteral("0"), 6, 0, 1, press("0"));
        addButton(QStringLiteral("."), 6, 1, 2, press("."));
        addButton(QStringLiteral("+"), 6, 3, 1, press("+"));

        addButton(QStringLiteral("="), 7, 0, 4, [this]() { model_.equal(); });

        updateFonts();
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        updateFonts();  // ปรับขนาดตัวอักษรตามขนาดหน้าต่าง
    }

    // แป้นพิมพ์:  0-9 + - * / . ( ) % ^   พิมพ์ลงจอ
    //             x          = คูณ        r = รากที่สอง (√)
    //             Enter / =  = คำนวณ      Backspace = ลบทีละตัว     Esc / Delete = ล้างทั้งหมด
    void keyPressEvent(QKeyEvent* event) override {
        switch (event->key()) {
            case Qt::Key_Return:
            case Qt::Key_Enter:
            case Qt::Key_Equal:
                model_.equal();
                refreshDisplay();
                return;
            case Qt::Key_Backspace:
                model_.backspace();
                refreshDisplay();
                return;
            case Qt::Key_Escape:
            case Qt::Key_Delete:
                model_.clear();
                refreshDisplay();
                return;
            default:
                break;
        }

        bool handled = false;
        const QString text = event->text();
        for (const QChar qc : text) {
            const char c = qc.toLatin1();  // 0 ถ้าไม่ใช่ตัวอักษร Latin-1
            if (c == 0) continue;
            if (std::strchr("0123456789+-*/.()%^", c) != nullptr) {
                model_.press(std::string(1, c));
                handled = true;
            } else if (c == 'x' || c == 'X') {
                model_.press("*");
                handled = true;
            } else if (c == 'r' || c == 'R') {
                model_.squareRoot();
                handled = true;
            }
        }

        if (handled) refreshDisplay();
        else QWidget::keyPressEvent(event);
    }

private:
    calc::Model model_;
    QLabel* display_ = nullptr;
    std::vector<QPushButton*> buttons_;
    QPushButton* backspaceButton_ = nullptr;  // ใช้เฉพาะบนมือถือ
    QFont baseFont_;

    QPushButton* addButton(const QString& text, int row, int col, int span, std::function<void()> action) {
        auto* button = new QPushButton(text, this);
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
        // Ignored: ให้ layout แบ่งพื้นที่เท่ากันทุกปุ่ม ไม่ขึ้นกับความกว้างของข้อความ
        button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
        connect(button, &QPushButton::clicked, this, [this, action]() {
            action();
            refreshDisplay();
        });
        grid()->addWidget(button, row, col, 1, span);
        buttons_.push_back(button);
        return button;
    }

    QGridLayout* grid() const { return static_cast<QGridLayout*>(layout()); }

    int fontPixelSize() const {
        const int px = static_cast<int>(std::min(width() * 0.085, height() * 0.065));
        return std::clamp(px, 14, 96);
    }

    void updateFonts() {
        QFont font = baseFont_;
        font.setPixelSize(fontPixelSize());
        for (QPushButton* button : buttons_) button->setFont(font);
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
        if (backspaceButton_ != nullptr) {
            const int iconSize = fontPixelSize() * 13 / 10;  // ขนาดไอคอนตามขนาดตัวอักษร
            backspaceButton_->setIcon(makeBackspaceIcon(iconSize, devicePixelRatioF()));
            backspaceButton_->setIconSize(QSize(iconSize, iconSize));
        }
#endif
        refreshDisplay();
    }

    // แสดงผลบนจอ และย่อตัวอักษรอัตโนมัติถ้าข้อความยาวเกินความกว้างจอ
    void refreshDisplay() {
        const QString html = toHtml(model_.display());
        const int available = std::max(20, width() - 2 * kMargin - 2 * kDisplayPadding - 4);

        QFont font = baseFont_;
        int px = fontPixelSize();
        for (; px > 10; px -= 2) {
            font.setPixelSize(px);
            QTextDocument probe;
            probe.setDefaultFont(font);
            probe.setHtml(html);
            if (probe.idealWidth() <= available) break;
        }
        font.setPixelSize(std::max(px, 10));
        display_->setFont(font);
        display_->setText(html);
    }
};

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Calculator"));
    QApplication::setApplicationDisplayName(QStringLiteral("Calculator"));
    QGuiApplication::setDesktopFileName(QStringLiteral("calculator"));  // ให้ Linux (Wayland) จับคู่ไอคอนกับแอป
    app.setWindowIcon(makeAppIcon());                                    // ไอคอนหน้าต่าง / Dock

    CalculatorWindow window;
    window.show();
    return app.exec();
}
