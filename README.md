# Calculator (C++ / Qt)

เครื่องคิดเลขสำหรับ macOS และ Linux เขียนด้วย C++17 + Qt Widgets (รองรับทั้ง Qt 6 และ Qt 5)

| ไฟล์ | หน้าที่ |
|---|---|
| `calc_engine.hpp` | ตรรกะทั้งหมด: อ่านนิพจน์, คูณโดยนัย `85(5)`, `%`, `^`, `√`, สัญกรณ์วิทยาศาสตร์ (ไม่พึ่ง Qt) |
| `main.cpp` | หน้าต่างและปุ่ม (Qt) |
| `test_engine.cpp` | ชุดทดสอบตรรกะ (ไม่ต้องมี Qt) |
| `icons/` | ไอคอน (`icon.svg` ต้นฉบับ, PNG หลายขนาด, `icon.icns` สำหรับ macOS) |

## Build

### macOS
```bash
brew install qt cmake
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
open build/Calculator.app
```

### Ubuntu / Debian
```bash
sudo apt install build-essential cmake qt6-base-dev     # หรือ qtbase5-dev สำหรับ Qt 5
cmake -S . -B build
cmake --build build
./build/calculator
```

### Fedora
```bash
sudo dnf install gcc-c++ cmake qt6-qtbase-devel
```

ติดตั้งลงเมนูแอปบน Linux (พร้อมไอคอน): `sudo cmake --install build`

## ทดสอบตรรกะ (ไม่ต้องมี Qt)
```bash
g++ -std=c++17 -Wall -Wextra test_engine.cpp -o test_engine && ./test_engine
```

## กติกาการแสดงผล
- ค่าสัมบูรณ์ ≥ 100,000,000 หรือ < 0.001 แสดงเป็น `a × 10ⁿ` (1 ≤ |a| < 10)
- ทศนิยมของ a สูงสุด 3 ตำแหน่ง ปัดแบบ half-up และตัดศูนย์ท้ายออก
- ค่าที่ใช้คำนวณต่อยังเป็นค่าเต็ม ไม่ใช่ค่าที่ปัดแล้ว
- ช่วงตัวเลขที่คำนวณได้อยู่ที่ประมาณ ±1.8 × 10³⁰⁸ (double) เกินจากนี้ขึ้น ERROR

### Windows
ติดตั้ง Qt (MSVC), CMake และ Visual Studio Build Tools แล้วเปิด "Qt 6.x (MSVC 2022 64-bit)" command prompt
```bat
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2022_64
cmake --build build --config Release
windeployqt build\Release\calculator.exe
```
ไฟล์ที่เปิดโปรแกรมคือ `build\Release\calculator.exe`

## Build อัตโนมัติด้วย GitHub Actions (ไม่ต้องติดตั้ง Qt เอง)
อัปโหลดโปรเจกต์ทั้งหมด (รวมโฟลเดอร์ `.github`) ขึ้น GitHub แล้วไปที่แท็บ **Actions → Build → Run workflow**
เมื่อเสร็จ ให้ดาวน์โหลดไฟล์จากหัวข้อ **Artifacts** ของการรันนั้น
(`Calculator-Windows` มี `calculator.exe` พร้อม DLL ครบ)

## Android (APK)
ใช้ workflow `.github/workflows/android.yml` (แท็บ Actions → Build Android → Run workflow)
ดาวน์โหลด `Calculator-Android` จาก Artifacts → แตก zip → ได้ไฟล์ `.apk` โอนเข้ามือถือแล้วติดตั้ง
(ต้องอนุญาตให้ติดตั้งแอปจากแหล่งอื่นในมือถือ) รองรับมือถือ ARM64 (เครื่องส่วนใหญ่ในปัจจุบัน)
