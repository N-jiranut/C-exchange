# 📈 C-Exchange: High-Performance Limit Order Book & Educational Trading Simulator
> **โปรเจกต์ปลายภาควิชาการเขียนโปรแกรม (Computer Programming - CPE ปี 1)**  
> **หมวดหมู่:** Financial System & Simulation Engine (Offline Educational Trading Simulator)  
> **สัดส่วนคะแนน:** ~30% | **ภาษาที่ใช้:** Pure C (C99 / C11 Standard)  

---

## 📌 1. ภาพรวมโปรเจกต์ (Project Overview)

**C-Exchange** คือระบบจำลองกระดานเทรดสินทรัพย์และเครื่องมือจับคู่คำสั่งซื้อขาย (**Limit Order Book - LOB & Matching Engine**) ที่จำลองกลไกการทำงานระดับลึกของตลาดหลักทรัพย์และกระดานเทรดระดับโลก (เช่น SET, NASDAQ, Binance)

ระบบถูกออกแบบโดยเน้นการใช้ **Data Structures และ Pointer ในภาษา C** อย่างเต็มประสิทธิภาพ จัดการคิวคำสั่งซื้อขายแบบ **Price-Time Priority (FIFO)** และมีระบบบริหารความเสี่ยง/พอร์ตการลงทุนของผู้ใช้ พร้อมหน้าจอแสดงผล **Terminal Dashboard (TUI)** สไตล์ Bloomberg Terminal

---

## 🎯 2. วัตถุประสงค์และการตอบโจทย์เกณฑ์คะแนน (30%)

| เกณฑ์การประเมินวิชาคอมพ์ | สิ่งที่โปรเจกต์นี้นำมาใช้จริง |
| :--- | :--- |
| **Pointers & Memory** | Dynamic Memory Allocation (`malloc`, `free`) จัดการคิว Order และไม่มี Memory Leak (ตรวจผ่าน `valgrind`) |
| **Data Structures** | Nested Structs, Doubly Linked List, Queue (FIFO) สำหรับจัดการระดับราคาและเวลา |
| **File I/O Persistence** | บันทึก Transaction Log แบบ Append-only และมีฟังก์ชัน Replay กู้คืนสถานะตลาดจากไฟล์ |
| **Modular Programming** | แบ่งโมดูลชัดเจนเป็นไฟล์ Header (`.h`) และ Source (`.c`) พร้อมคอมไพล์ผ่าน `Makefile` |
| **Algorithm & Math** | อัลกอริทึม Price-Time Matching, การคำนวณ Weighted Average Price, Realized/Unrealized P&L |
| **User Experience** | Interactive Terminal Dashboard ใช้ ANSI Escape Codes แสดงสีและจัดหน้าจอสวยงาม |

---

## 🏗️ 3. สถาปัตยกรรมระบบ (System Architecture)

```
[ User Input / CLI ]        [ Market-Maker Bots (สุ่มสภาพคล่อง) ]
         │                                   │
         └───────────────┬───────────────────┘
                         ▼
             [ Order Validator & Router ]
                         │
                         ▼
        ┌───────────────────────────────────┐
        │       Matching Engine (Core)      │
        │  - Price-Time Priority Algorithm  │
        │  - Bids: เรียงจากราคาสูง -> ต่ำ    │
        │  - Asks: เรียงจากราคาต่ำ -> สูง    │
        └─────────────────┬─────────────────┘
                          │
         ┌────────────────┴────────────────┐
         ▼                                 ▼
[ Portfolio & Ledger ]             [ Persistence Layer ]
- คำนวณยอดเงิน Cash                 - บันทึก `transactions.log`
- คำนวณ Asset & กำไรขาดทุน P&L      - โหลด/เซฟข้อมูลผู้ใช้
         │                                 │
         └────────────────┬────────────────┘
                          ▼
             [ ANSI Terminal Dashboard ]
             - แสดง Order Book เขียว/แดง
             - แสดงราคาล่าสุดและประวัติการเทรด
```

---

## 📂 4. โครงสร้างโฟลเดอร์ที่วางแผนไว้ (Project Structure)

```text
CPE101_Project/
├── Makefile                # คำสั่งสำหรับคอมไพล์โปรเจกต์อัตโนมัติ (Cross-platform)
├── README.md               # เอกสารรายละเอียดโปรเจกต์ (ไฟล์นี้)
├── USER_GUIDE.md           # คู่มือการใช้งานระบบและการนำเสนอโปรเจกต์อย่างละเอียด
├── PROPOSAL.md             # ข้อเสนอโครงการวิชา CPE101
├── build.bat               # สคริปต์คอมไพล์บน Windows คลิกเดียว
├── test.bat                # สคริปต์รัน Unit Test บน Windows
├── include/                # Header Files (.h) - ประกาศ Structs & Prototype ฟังก์ชัน
│   ├── common.h            # ค่าคงที่ Enum และ Configuration รวม
│   ├── order.h             # โครงสร้างคำสั่ง Order (BUY/SELL, LIMIT/MARKET)
│   ├── orderbook.h         # โครงสร้าง Linked List สำหรับสมุดคำสั่งซื้อขาย
│   ├── engine.h            # ฟังก์ชันจับคู่คำสั่ง (Matching Engine)
│   ├── portfolio.h         # จัดการกระเป๋าเงินและพอร์ตโฟลิโอผู้ใช้
│   ├── bot.h               # บอทจำลองสภาพคล่อง (Market-Maker Bots)
│   ├── storage.h           # จัดการ File I/O (บันทึก/อ่านไฟล์ Log และ State)
│   ├── ui.h                # ฟังก์ชันวาด Terminal TUI และ ANSI Colors
│   ├── chart.h             # ฟังก์ชันวาดกราฟราคา OHLC Candlestick / Line / Sparkline
│   └── tutorial.h          # ระบบคอร์สจำลองการเทรด Interactive Trading Academy
├── src/                    # Source Files (.c) - ตรรกะการทำงานจริง
│   ├── main.c              # จุดเริ่มต้นโปรแกรมและ Main Loop
│   ├── order.c             # การสร้างและทำลาย Memory ของ Order
│   ├── orderbook.c         # การ Insert, Delete, Search ใน Order Book
│   ├── engine.c            # ตรรกะการจับคู่ Order
│   ├── portfolio.c         # ฟังก์ชันหักเงิน/เพิ่มเหรียญ/คำนวณกำไร
│   ├── bot.c               # ตรรกะ Random Walk ของบอท
│   ├── storage.c           # ฟังก์ชัน File I/O
│   ├── ui.c                # ฟังก์ชัน printf จัดรูปแบบ Dashboard
│   ├── chart.c             # ตรรกะวาดกราฟราคาและ Volume แบบ Pure C ใน Terminal
│   └── tutorial.c          # ตรรกะบทเรียนสอนเทรดทีละด่าน (5 Missions)
├── tests/
│   └── test_engine.c       # ชุดทดสอบ Unit Test อัตโนมัติ (100% Pass)
└── data/                   # โฟลเดอร์เก็บข้อมูลไฟล์
    ├── users.dat           # ข้อมูลเงินในกระเป๋าจำลอง (Binary)
    └── transactions.log    # ประวัติการซื้อขายที่จับคู่สำเร็จ (Text Log)
```

---

## 🧩 5. Data Structures หลักในภาษา C

```c
// 1. ประเภทของคำสั่งซื้อขาย
typedef enum { SIDE_BUY, SIDE_SELL } OrderSide;
typedef enum { ORDER_LIMIT, ORDER_MARKET } OrderType;

// 2. Struct เก็บคำสั่งแต่ละรายการ
typedef struct Order {
    int id;                     // รหัสคำสั่ง
    int user_id;                // รหัสผู้ใช้
    OrderSide side;             // ฝั่งซื้อ หรือ ฝั่งขาย
    OrderType type;             // Limit หรือ Market
    double price;               // ราคาที่ตั้งซื้อ/ขาย
    double quantity;            // จำนวนที่ต้องการเทรด
    double filled_quantity;     // จำนวนที่จับคู่สำเร็จแล้ว
    long timestamp;             // เวลาที่ส่งคำสั่ง (สำหรับ Time Priority)
    struct Order* next;         // Pointer ชี้ไปยังออเดอร์ถัดไปในคิว (Linked List)
    struct Order* prev;         // Pointer ชี้กลับออเดอร์ก่อนหน้า
} Order;

// 3. ระดับราคา (Price Level) ที่มีคิว Order เรียงกันแบบ FIFO
typedef struct PriceLevel {
    double price;               // ราคาในระดับนี้
    double total_volume;        // ปริมาณรวมในราคานี้
    Order* head;                // ออเดอร์แรกในคิว (ได้สิทธิ์ก่อน)
    Order* tail;                // ออเดอร์ท้ายสุดในคิว
    struct PriceLevel* next;
} PriceLevel;

// 4. กระเป๋าเงินผู้ใช้ (Portfolio)
typedef struct {
    int user_id;
    double cash_balance;        // ยอดเงินสดจำลอง (USD)
    double asset_balance;       // ยอดเหรียญ/หุ้นจำลอง (BTC)
    double realized_pnl;        // กำไร/ขาดทุนที่เกิดขึ้นจริง
} Portfolio;
```

---

## 🗺️ 6. แผนการพัฒนาและสถานะความคืบหน้า (Development Status)

- [x] **Phase 1: Core Data Structures & Basic Order Placement**
  - สร้าง [common.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/common.h), [order.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/order.h), และ [order.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/order.c)
  - จัดการหน่วยความจำแบบพลวัต (`malloc` / `free`) อย่างปลอดภัย
- [x] **Phase 2: Order Book & Matching Engine Logic**
  - สร้างโครงสร้าง Linked List สำหรับ Bids (เรียงมากไปน้อย) และ Asks (เรียงน้อยไปมาก) ใน [orderbook.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/orderbook.h) และ [orderbook.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/orderbook.c)
  - เขียนตรรกะ Price-Time Priority FIFO Matching ใน [engine.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/engine.h) และ [engine.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/engine.c)
- [x] **Phase 3: Portfolio, Balance & Market Bots**
  - ระบบตรวจสอบยอดเงิน ป้องกันเงินติดลบ และคำนวณ Realized/Unrealized P&L ใน [portfolio.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/portfolio.h) และ [portfolio.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/portfolio.c)
  - บอทจำลองสภาพคล่อง 3 สภาวะตลาด (Normal, Bull Run, Panic Dump) ใน [bot.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/bot.h) และ [bot.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/bot.c)
- [x] **Phase 4: ANSI Terminal Dashboard & File Persistence**
  - หน้าจอ Terminal UI สไตล์ Bloomberg Terminal ใน [ui.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/ui.h) และ [ui.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/ui.c)
  - ระบบบันทึก `users.dat` (Binary) และ `transactions.log` (Append-only Audit Log) ใน [storage.h](file:///home/namelaptop/Desktop/C/CPE101_Project/include/storage.h) และ [storage.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/storage.c)
- [x] **Phase 5: Automated Testing & Zero Memory Leak Verification**
  - ชุดทดสอบ Unit Test ครอบคลุมทุกระบบหลักใน [test_engine.c](file:///home/namelaptop/Desktop/C/CPE101_Project/tests/test_engine.c)
  - ตรวจสอบความปลอดภัยหน่วยความจำด้วย AddressSanitizer (ASan) & Valgrind (Zero Memory Leak)

---

## 🚀 7. คำสั่งการคอมไพล์และใช้งาน (How to Build & Run)

### 🐧 บน Linux / WSL / macOS:
```bash
# 1. คอมไพล์โปรแกรมหลัก
make

# 2. เริ่มต้นรันโปรแกรมจำลองการเทรด
make run
# หรือรันผ่านไบนารีโดยตรง:
./c-exchange

# 3. รันชุดทดสอบ Unit Test อัตโนมัติ (8/8 ผ่าน 100%)
make test

# 4. ทดสอบความปลอดภัยของหน่วยความจำ (Zero Memory Leak / AddressSanitizer)
make asan

# 5. ล้างไฟล์ Object และ Binary
make clean
```

### 🖥️ บน Windows (Command Prompt / PowerShell):
- **วิธีที่ 1 (สะดวกที่สุด):**
  - ใน **PowerShell**: พิมพ์ `.\build.bat` แล้วรัน `.\c-exchange.exe`
  - ใน **CMD**: ดับเบิ้ลคลิกหรือพิมพ์ `build.bat` แล้วรัน `c-exchange.exe`
- **วิธีที่ 2 (คอมไพล์ด้วยคำสั่ง GCC โดยตรง — ใช้ได้ทั้ง CMD และ PowerShell):**
  ```powershell
  gcc -Wall -Wextra -std=c99 -Iinclude src/order.c src/orderbook.c src/portfolio.c src/storage.c src/engine.c src/bot.c src/ui.c src/chart.c src/tutorial.c src/main.c -o c-exchange.exe -lm
  .\c-exchange.exe
  ```
- **รัน Unit Test บน Windows (8/8 ผ่าน 100%):** พิมพ์ `.\test.bat` (PowerShell) หรือดับเบิ้ลคลิก `test.bat` (CMD)
- **กรณีมี WSL หรือ Git Bash:** สามารถใช้คำสั่ง `make`, `make run`, `make test` ได้เหมือน Linux 100%

---

## 💡 8. จุดเด่นที่จะใช้พรีเซนต์กับอาจารย์ (Selling Points & CPE Defense)

1. **Deterministic & Robust:** ระบบคำนวณแบบแม่นยำ มีการตรวจสอบความเสี่ยง (Risk Validation) ป้องกันยอดเงินและเหรียญติดลบ
2. **Zero Memory Leak:** มีการจัดการ Pointer สะอาด ทุกครั้งที่ Order จับคู่สำเร็จหรือถูกยกเลิก จะคืนหน่วยความจำทันที ตรวจผ่าน AddressSanitizer 100%
3. **True Systems Programming:** ออกแบบโครงสร้างข้อมูล 2 ชั้น (Price Level Doubly Linked List + Order FIFO Queue) แสดงให้เห็นทักษะการประยุกต์ใช้ Pointer ระดับสูง
4. **Interactive Hybrid Mode:** ผู้ใช้สามารถส่งคำสั่งเองได้ และสั่งให้บอทเดินตลาดทีละสเต็ป (Step-Tick) เพื่อดูการจับคู่แบบเจาะลึก หรือรันแบบเคลื่อนไหวอัตโนมัติ (Auto-Tick) สวยงามสไตล์ Bloomberg Terminal

---
*เอกสารนี้จัดทำขึ้นเป็นพิมพ์เขียว (Blueprint) สำหรับโปรเจกต์ CPE101 สามารถเริ่มเขียนโค้ดต่อได้ทันทีในครั้งถัดไป*
