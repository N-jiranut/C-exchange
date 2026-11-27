# 📖 คู่มือการใช้งานโปรแกรม C-Exchange (User & Defense Guide)
> **วิชา:** CPE101 Computer Programming  
> **โครงงาน:** C-Exchange: Terminal-Based Educational Trading Simulator & Limit Order Book Engine  
> **ภาษา:** Pure C (C99 Standard) | สถาปัตยกรรม Modular Programming  

---

## 📌 สารบัญ (Table of Contents)
1. [บทนำและภาพรวมระบบ](#1-บทนำและภาพรวมระบบ)
2. [การติดตั้งและคำสั่งเบื้องต้น (Quick Start)](#2-การติดตั้งและคำสั่งเบื้องต้น-quick-start)
3. [โครงสร้างหน้าจอ Terminal Dashboard (TUI Layout)](#3-โครงสร้างหน้าจอ-terminal-dashboard-tui-layout)
4. [คู่มือการใช้งานเมนูคำสั่งทั้ง 8 เมนู (Command Reference)](#4-คู่มือการใช้งานเมนูคำสั่งทั้ง-8-เมนู-command-reference)
5. [สถานการณ์จำลองตลาด (Market Scenarios)](#5-สถานการณ์จำลองตลาด-market-scenarios)
6. [แนวทางการสาธิตเพื่อนำเสนออาจารย์ (Project Defense Walkthrough)](#6-แนวทางการสาธิตเพื่อนำเสนออาจารย์-project-defense-walkthrough)
7. [คำถามและแนวทางการตอบเชิงเทคนิค (Technical Q&A Cheat Sheet)](#7-คำถามและแนวทางการตอบเชิงเทคนิค-technical-qa-cheat-sheet)

---

## 1. บทนำและภาพรวมระบบ

**C-Exchange** คือโปรแกรมจำลองกระดานเทรดสินทรัพย์เดี่ยว (BTC/USD) แบบออฟไลน์ ออกแบบมาเพื่อการเรียนรู้กลไกการจับคู่คำสั่งระดับระบบ (**Limit Order Book - LOB**) ด้วยภาษา C บริสุทธิ์ (Pure C) โดยไม่ใช้ External Library ใดๆ

ระบบมีคุณสมบัติหลัก:
- โครงสร้างข้อมูลแบบ **Doubly Linked List 2 ชั้น** (Price Level & FIFO Queue)
- อัลกอริทึมจับคู่คำสั่งแบบ **Price-Time Priority (FIFO)**
- บอทจำลองสภาพคล่องอัจฉริยะ 3 สภาวะตลาด (**Normal, Bull Run, Panic Dump**)
- การบริหารความเสี่ยง ป้องกันเงินติดลบ และคำนวณกำไรขาดทุนจริง (**Realized & Unrealized P&L**)
- หน้าจอ **Interactive TUI** รองรับทั้งแบบย่างก้าว (**Step-Tick**) และเคลื่อนไหวอัตโนมัติ (**Auto-Tick**)
- การจัดเก็บข้อมูลถาวร (**File I/O Persistence**) ทั้งแบบ Binary และ Transaction Log

---

## 2. การติดตั้งและคำสั่งเบื้องต้น (Quick Start)

โปรแกรมรองรับทั้ง **Linux / macOS** และ **Windows** 100%

---

### 🖥️ บน Windows (Windows 10 / 11)

มี 2 วิธีหลักในการใช้งานบน Windows:

#### ทางเลือกที่ 1 (แนะนำที่สุด): ใช้ WSL (Windows Subsystem for Linux) หรือ Git Bash
- หากเปิดผ่าน **WSL (Ubuntu)** หรือ **Git Bash** สามารถใช้คำสั่งเดียวกับ Linux ได้ทันที 100%:
  ```bash
  make         # คอมไพล์โปรแกรม
  make run     # รันโปรแกรม (หรือ ./c-exchange)
  make test    # รัน Unit Test 6/6 ผ่าน 100%
  make asan    # ตรวจสอบ Zero Memory Leak
  make clean   # ล้างไฟล์ Object
  ```

#### ทางเลือกที่ 2: ใช้ Command Prompt (CMD) หรือ PowerShell (Native Windows)
- หากมี GCC บนเครื่อง (เช่น ติดตั้งผ่าน MinGW, MSYS2, w64devkit, Code::Blocks หรือ Dev-C++):
  1. **คอมไพล์โปรแกรม:**
     - ดับเบิ้ลคลิกไฟล์ `build.bat` หรือพิมพ์ใน CMD:
       ```cmd
       gcc -Wall -Wextra -std=c99 -Iinclude src\*.c -o c-exchange.exe -lm
       ```
  2. **รันโปรแกรม:**
     ```cmd
     c-exchange.exe
     ```
     *(หรือพิมพ์ `.\c-exchange.exe` ใน PowerShell)*
  3. **รัน Unit Test:**
     - ดับเบิ้ลคลิกไฟล์ `test.bat` หรือพิมพ์ใน CMD:
       ```cmd
       gcc -Wall -Wextra -std=c99 -Iinclude src\order.c src\orderbook.c src\portfolio.c src\storage.c src\engine.c src\bot.c src\ui.c tests\test_engine.c -o run_tests.exe -lm
       run_tests.exe
       ```
  4. **กรณีมี `make` หรือ `mingw32-make` ติดตั้งอยู่:**
     - สามารถพิมพ์ `make` หรือ `mingw32-make` ได้ทันที เพราะไฟล์ [Makefile](file:///home/namelaptop/Desktop/C/CPE101_Project/C-exchange/Makefile) ได้รับการปรับแต่งให้ตรวจจับระบบ Windows อัตโนมัติแล้ว

---

### 🐧 บน Linux / macOS (Terminal)

```bash
# 1. คอมไพล์โปรแกรม
make

# 2. เริ่มต้นรันโปรแกรม
make run
# หรือรันผ่านไฟล์ไบนารีโดยตรง:
./c-exchange

# 3. รันชุดทดสอบความถูกต้องของระบบ (Automated Unit Tests 6/6 ผ่าน 100%)
make test

# 4. ทดสอบความปลอดภัยของหน่วยความจำ (Zero Memory Leak Check ผ่าน AddressSanitizer)
make asan

# 5. ล้างไฟล์ Object และ Binary
make clean
```

---

## 3. โครงสร้างหน้าจอ Terminal Dashboard (TUI Layout)

เมื่อรันโปรแกรม หน้าจอจะถูกแบ่งสัดส่วนอย่างชัดเจนสไตล์ Bloomberg Terminal:

```text
+-----------------------------------------------------------------------------------------------------+
|                      C-EXCHANGE v1.0 // TERMINAL EDUCATIONAL TRADING SIMULATOR                      |
+-----------------------------------------------------------------------------------------------------+
| TICKER: BTC/USD | LAST: $50053.99 | HIGH: $50053.99 | LOW: $50000.00 | VOL: 0.31 BTC | SPREAD: $38.94|
| SCENARIO: NORMAL (Balanced Random Walk)                                                             |
+---------------------------------------------------+-------------------------------------------------+
|             ORDER BOOK DEPTH (LOB)                |            RECENT MATCHED TRADES                |
|  Side     Price ($)     Volume     Total ($)      |   Time      Side     Price ($)     Quantity     |
+---------------------------------------------------+-------------------------------------------------+
|  ASK     50153.02     0.5443     27299.68         |   15:35:29  SELL    50015.05     0.1020         |
|  ASK     50063.26     0.5626     28164.18         |   15:35:29  BUY     50053.99     0.3099         |
|  --- SPREAD: $38.94 (Best Bid: $50015.05 / Best Ask: $50053.99) ---                                |
|  BID     50015.05     0.4092     20468.17         |                                                 |
|  BID     49949.88     0.2357     11771.15         |                                                 |
+---------------------------------------------------+-------------------------------------------------+
| PORTFOLIO & RISK MANAGEMENT (User Account #1)                                                       |
|  Available Cash : $7525.00       | Locked Cash  : $2475.00 USD                                      |
|  Available BTC  : 0.0000         | Locked BTC   : 0.0000 BTC                                        |
|  Total Equity   : $10000.00      | Avg Entry    : $0.00                                             |
|  Realized P&L   : $+0.00         | Unrealized P&L: $+0.00         | Win Rate: 0.0% (0/0 trades)     |
+-----------------------------------------------------------------------------------------------------+
| --- YOUR ACTIVE RESTING ORDERS ---                                                                  |
|   [ID: #0018] BUY  LIMIT  Price: $49500.00 | Remaining: 0.0500 BTC                                  |
+-----------------------------------------------------------------------------------------------------+
| [STATUS NOTICE] Advanced market simulation by 1 tick.                                               |
+-----------------------------------------------------------------------------------------------------+
| [1] Limit Order    [2] Market Order   [3] Cancel Order   [4] Step Tick (1x)                         |
| [5] Auto-Tick Run  [6] Set Scenario   [7] Learning Guide [8] Save/Load Data                         |
| [9] Trading Academy (Beginner Tutorial)                   [0] Exit                                  |
+-----------------------------------------------------------------------------------------------------+
```

### รายละเอียดส่วนประกอบ:
1. **Ticker Bar (แถบสถิติบนสุด):** แสดงราคาสุดท้าย (Last Price), ราคาสูงสุด/ต่ำสุดประจำรอบ (High/Low), วอลุ่มรวม (Volume), ส่วนต่างราคาซื้อ-ขาย (Spread) และสภาวะตลาดปัจจุบัน (Scenario)
2. **Order Book Depth (คอลัมน์ซ้าย):** 
   - ฝั่งขาย (Asks สีแดง): แสดงราคาสูงลงมาหาราคาต่ำสุด (Best Ask)
   - เส้น Spread: แสดงส่วนต่างราคาที่ดีที่สุดระหว่างสองฝั่ง
   - ฝั่งซื้อ (Bids สีเขียว): แสดงราคาเสนอซื้อสูงสุด (Best Bid) ลงไปหาราคาต่ำ
3. **Recent Matched Trades (คอลัมน์ขวา):** ประวัติรายการที่จับคู่สำเร็จสดๆ แสดงเวลา (Time), ฝั่งที่จับคู่ (BUY/SELL), ราคา และจำนวน
4. **Portfolio & Risk Management (กล่องบัญชีผู้ใช้):**
   - **Available Cash / Asset:** ยอดเงิน/เหรียญที่พร้อมใช้ส่งคำสั่ง
   - **Locked Cash / Asset:** ยอดเงิน/เหรียญที่ถูกกันไว้ใน Limit Order ที่รออยู่ใน Book
   - **Total Equity:** มูลค่าพอร์ตรวมคำนวณตามราคาตลาด (`Available + Locked Cash + (BTC * Current Price)`)
   - **Avg Entry:** ต้นทุนเฉลี่ยของ BTC ที่ถืออยู่
   - **Realized P&L / Unrealized P&L:** กำไร/ขาดทุนที่เกิดขึ้นจริงจากการขาย และกำไร/ขาดทุนทางบัญชี
5. **Active Resting Orders:** แสดงคำสั่ง Limit Order ของเราที่ยังจับคู่ไม่หมด พร้อม Order ID สำหรับใช้ยกเลิก
6. **Status Notice:** แถบแจ้งเตือนสถานะการทำงานล่าสุด

---

## 4. คู่มือการใช้งานเมนูคำสั่งทั้ง 8 เมนู (Command Reference)

### `[1] Place Limit Order` (ส่งคำสั่งซื้อขายแบบจำกัดราคา)
- **การทำงาน:** กำหนดราคาและจำนวนเหรียญที่ต้องการเทรด
  - หากราคาตรงกับฝั่งตรงข้ามในกระดาน ระบบจะจับคู่ทันที (**Taker**)
  - หากราคายังไม่ถึง ระบบจะนำ Order ไปเข้าคิวรอใน Order Book ตามลำดับเวลา (**Maker**)
- **การบริหารเงิน:** 
  - หากสั่ง BUY ระบบจะย้ายเงินจาก `Available Cash` ไปเป็น `Locked Cash`
  - หากสั่ง SELL ระบบจะย้ายเหรียญจาก `Available BTC` ไปเป็น `Locked BTC`

### `[2] Place Market Order` (ส่งคำสั่งซื้อขายทันทีที่ราคาตลาด)
- **การทำงาน:** สั่งซื้อหรือขายทันทีที่ราคาที่ดีที่สุดบนกระดาน โดยไม่ต้องระบุราคา
- **การเกิด Slippage:** หากจำนวนที่สั่งซื้อมากกว่าปริมาณที่ Best Price มีรองรับ ระบบจะกวาดซื้อข้ามไปยัง Price Level ถัดไปทันที ทำให้ได้ราคาเฉลี่ยที่สูงขึ้นหรือต่ำลงตามสภาพคล่อง

### `[3] Cancel Order` (ยกเลิกคำสั่งที่ค้างอยู่ในกระดาน)
- **การทำงาน:** ใส่เลขรหัสคำสั่ง (Order ID) และฝั่ง (BUY/SELL) เพื่อยกเลิก
- **คืนเงิน:** ระบบจะถอด Order ออกจาก Linked List ทำการ `free()` หน่วยความจำ และปลดล็อคเงิน/เหรียญที่ค้างอยู่กลับเข้า `Available Balance` ทันที

### `[4] Step Tick (1x)` (กดย่างก้าวตลาด 1 รอบ)
- **การทำงาน:** ให้ Market-Maker Bots ปล่อยคำสั่งใหม่ 1 รอบ และขยับราคาตลาด เหมาะสำหรับการทดสอบสังเกตการณ์จับคู่ทีละรอบอย่างละเอียด

### `[5] Auto-Tick Run` (จำลองตลาดเคลื่อนไหวอัตโนมัติ)
- **การทำงาน:** 
  1. ระบุจำนวน Ticks ที่ต้องการรัน (เช่น 10 - 20 Ticks)
  2. ระบุระยะเวลาหน่วงต่อรอบ (Animation Delay ในหน่วย ms แนะนำ 150 - 250 ms)
- **ผลลัพธ์:** หน้าจอจะเคลื่อนไหวและอัปเดตราคาแบบ Real-time เหมือนกระดานเทรดสด

### `[6] Set Scenario` (ปรับเปลี่ยนสภาวะตลาด)
- ปรับเปลี่ยนพฤติกรรมของบอทเพื่อศึกษาผลกระทบต่อราคา:
  1. **Normal Market:** ตลาดสมดุล วิ่งแบบ Random Walk (+/-0.2%)
  2. **Bull Market:** ตลาดกระทิง บอทเน้นเคาะขวา (Market Buy 85%) ราคาวิ่งขึ้นต่อเนื่อง
  3. **Panic Dump:** ตลาดเทขายตื่นตระหนก บอทเทขายรุนแรง (Market Sell 85%) เกิด Slippage สูง

### `[7] Learning Guide` (หน้าต่างทฤษฎีการเงินและวิทยาการคอมพิวเตอร์)
- แสดงคำอธิบายกลไกตลาดและโครงสร้างข้อมูลในภาษา C เหมาะสำหรับศึกษาทำความเข้าใจก่อนนำเสนอ

### `[8] Save/Load Data` (จัดการไฟล์ข้อมูล)
- **1. Save User Portfolio:** บันทึกข้อมูลกระเป๋าเงินลงไฟล์ไบนารี `data/users.dat` ผ่าน `fwrite()`
- **2. Reload User Portfolio:** โหลดข้อมูลบัญชีเดิมกลับมาผ่าน `fread()`
- **3. Reset Portfolio:** รีเซ็ตยอดเงินกลับเป็น $10,000 USD / 0 BTC
- **4. Clear Transaction Audit Log:** ล้างไฟล์ประวัติ `data/transactions.log`

### `[9] Trading Academy` (โหมดสอนเทรดทีละด่านสำหรับผู้เริ่มต้น)
- **การทำงาน:** โหมดเรียนรู้แบบมีปฏิสัมพันธ์ (Interactive Guided Course) พาผู้ใช้ปฏิบัติจริง 5 ด่าน:
  1. *Lesson 1:* เรียนรู้ Bid, Ask, Spread และลองส่ง Market Order ครั้งแรก
  2. *Lesson 2:* เรียนรู้ Limit Order (Maker), การต่อคิว FIFO และการ Lock เงินทุน
  3. *Lesson 3:* เรียนรู้เรื่อง Order Book Depth และผลกระทบของ Slippage
  4. *Lesson 4:* สังเกตราคาดีดตัว และขายทำกำไรปิดรอบ (Realized P&L)
  5. *Lesson 5:* จำลองสภาวะวิกฤต Panic Dump และเรียนรู้การบริหารความเสี่ยง
  - เมื่อผ่านครบทุกด่าน จะได้รับ **Graduation Certificate** แสดงกำไรสุทธิและสถิติการเรียนรู้
  - ทำงานบน Sandbox Engine แยกอิสระ จึงไม่กระทบต่อพอร์ตการเทรดปกติของผู้ใช้

### `[0] Exit` (บันทึกข้อมูลและออกจากโปรแกรม)
- บันทึกสถานะพอร์ตโฟลิโอลงดิสก์อัตโนมัติ และเรียกฟังก์ชัน `engine_cleanup()` เพื่อ `free()` หน่วยความจำของทุกโหนดทั้งหมด ไม่ให้เกิด Memory Leak

---

## 5. สถานการณ์จำลองตลาด (Market Scenarios)

| Scenario | ตรรกะของบอท | อัตราส่วน Buy/Sell | ลักษณะของ Order Book |
| :--- | :--- | :---: | :--- |
| **Normal Market** | สุ่มวางสภาพคล่องทั้งสองฝั่งสมดุล | 50% / 50% | Spread แคบ ราคาแกว่งในกรอบ |
| **Bull Market** | วาง Bid สูงขึ้น ส่ง Market Buy ขนาดใหญ่ | 85% Buy | ฝั่ง Ask ถูกกวาดเรียบ ราคาทะยานขึ้น |
| **Panic Dump** | เทขายตัดหน้า วาง Ask กดราคาลง | 85% Sell | ฝั่ง Bid รับไม่ไหว ราคารูดลง เกิด Slippage กว้าง |

---

## 6. แนวทางการสาธิตเพื่อนำเสนออาจารย์ (Project Defense Walkthrough)

เพื่อให้ได้คะแนนเต็มในส่วนการสาธิต แนะนำให้ดำเนินตามลำดับขั้นตอนดังนี้:

### สเต็ปที่ 1: แสดงสถาปัตยกรรมและการคอมไพล์ที่สะอาด
1. เปิด Terminal และรันคำสั่ง:
   ```bash
   make clean
   make
   ```
2. ชี้แจงอาจารย์ว่า: โปรแกรมคอมไพล์ด้วย Flag `-Wall -Wextra -pedantic -std=c99` ปราศจาก Warning ใดๆ

### สเต็ปที่ 2: รันการทดสอบ Unit Test และความปลอดภัยหน่วยความจำ
1. รันคำสั่งทดสอบ Unit Test:
   ```bash
   make test
   ```
   *ชี้ให้อาจารย์เห็นว่า Unit Test ผ่านทั้ง 6 การทดสอบ (Order, FIFO Queue, Matching, Slippage, Cancel, Persistence)*
2. รันคำสั่งตรวจสอบ Memory Safety:
   ```bash
   make asan
   ```
   *ชี้แจงอาจารย์ว่าระบบผ่าน AddressSanitizer ยืนยัน Zero Memory Leak และไม่มี Undefined Behavior*

### สเต็ปที่ 3: เปิดโปรแกรมและสาธิตการทำงานจริง
1. สั่งรันโปรแกรม:
   ```bash
   make run
   ```
2. **สาธิตการวาง Limit Order (Maker):**
   - กด `1` เลือก BUY ราคาต่ำกว่าตลาด เช่น `$48,000.00` จำนวน `0.05 BTC`
   - ชี้ให้อาจารย์ดูว่ายอดเงินในพอร์ตถูกย้ายไปที่ `Locked Cash` และคำสั่งปรากฏในกล่อง `--- YOUR ACTIVE RESTING ORDERS ---`
3. **สาธิตการยกเลิกคำสั่ง (Cancel Order):**
   - กด `3` ใส่เลข Order ID และฝั่ง BUY
   - ชี้ให้อาจารย์ดูว่าระบบถอด Order ออกจาก Linked List และคืนเงินเข้า `Available Cash` ทันที
4. **สาธิตการจับคู่ทันที (Market Order & Slippage):**
   - สังเกตราคา Best Ask ปัจจุบัน (เช่น $50,050.00)
   - กด `2` สั่ง Market Buy จำนวน `0.05 BTC`
   - ชี้ให้อาจารย์ดูที่คอลัมน์ขวา `RECENT MATCHED TRADES` ว่ามีรายการ Trade เกิดขึ้นทันที และยอด BTC ในพอร์ตเพิ่มขึ้น ต้นทุนเฉลี่ย (Avg Entry) ถูกคำนวณทันที
5. **สาธิตตลาด Bull Run ด้วย Auto-Tick:**
   - กด `6` เลือกสภาวะ `[2] Bull Market`
   - กด `5` รัน Auto-Tick จำนวน `10` รอบ หน่วงเวลา `150 ms`
   - ชี้ให้อาจารย์ดูการเคลื่อนไหวของกระดานเทรดสดที่ราคาพุ่งสูงขึ้นอย่างมีชีวิตชีวา
6. **สาธิตการทำกำไร (Realized P&L):**
   - เมื่อราคาขึ้นไปสูงกว่า Avg Entry ให้กด `2` สั่ง Market SELL เหรียญทั้งหมด
   - ชี้ให้อาจารย์ดูว่า `Realized P&L` แสดงตัวเลขสีเขียว `+$XX.XX` และ Win Rate อัปเดตเป็น `100.0%`
7. **ปิดโปรแกรมและเปิดไฟล์ดู:**
   - กด `0` เพื่อบันทึกและออก
   - เปิดดูไฟล์ [transactions.log](file:///home/namelaptop/Desktop/C/CPE101_Project/data/transactions.log) ให้อาจารย์ดูว่าทุกการจับคู่ถูกบันทึกเป็น Audit Trail ลงดิสก์จริง

---

## 7. คำถามและแนวทางการตอบเชิงเทคนิค (Technical Q&A Cheat Sheet)

#### Q1: ทำไมถึงเลือกใช้ Doubly Linked List แทนที่จะเป็น Array ธรรมดา?
> **แนวคำตอบ:**  
> ในระบบ Matching Engine ความถี่ในการเพิ่ม (Insert) และลบ (Delete) คำสั่งเกิดขึ้นตลอดเวลา หากใช้ Dynamic Array เมื่อออเดอร์หน้าสุดจับคู่สำเร็จ การลบหัวแถวจะต้อง Shift สมาชิกที่เหลือทั้งหมด ทำให้ใช้เวลา $O(N)$ แต่เมื่อใช้ Doubly Linked List การแทรกและถอดโหนด Order หรือ PriceLevel ใช้เวลาเพียง $O(1)$ ผ่าน Pointer `prev` และ `next` ซึ่งมีประสิทธิภาพสูงกว่าและสะท้อนการทำงานของระบบกระดานเทรดจริง

#### Q2: โครงสร้าง Price-Time Priority ถูกจัดการอย่างไรในโค้ด?
> **แนวคำตอบ:**  
> โครงสร้างแบ่งเป็น 2 ลำดับ:  
> 1. **Price Priority (ระดับราคา):** จัดการโดย Linked List ของ `PriceLevel` ฝั่งซื้อเรียงราคาสูงไปต่ำ ฝั่งขายเรียงราคาต่ำไปสูง  
> 2. **Time Priority (ลำดับเวลา):** ภายในแต่ละ `PriceLevel` จะมี `Order* head` และ `Order* tail` ทำหน้าที่เป็น FIFO Queue ออเดอร์ที่มาถึงก่อนจะถูกต่อไว้ที่ `head` และได้รับสิทธิ์จับคู่ก่อนเสมอ

#### Q3: มั่นใจได้อย่างไรว่าไม่มี Memory Leak?
> **แนวคำตอบ:**  
> ทุกครั้งที่มีการ `malloc()` สร้าง Order หรือ PriceLevel เมื่อคำสั่งถูก Match ครบจำนวนหรือถูกยกเลิก ระบบจะเรียก `order_free()` คืนหน่วยความจำทันที และหาก PriceLevel ไม่มีคำสั่งเหลืออยู่ ก็จะถูกถอดจาก List และ `free()` ทันที นอกจากนี้เมื่อปิดโปรแกรมจะมีการเรียก `engine_cleanup()` ล้างข้อมูลที่เหลือทั้งหมด โดยได้รับการตรวจสอบยืนยันผ่าน **AddressSanitizer (ASan)** และชุดทดสอบ `make test`

#### Q4: ระบบจัดการเรื่อง Risk Management ป้องกันเงินติดลบอย่างไร?
> **แนวคำตอบ:**  
> มีฟังก์ชัน `portfolio_can_afford_buy()` และ `portfolio_can_afford_sell()` ใน [portfolio.c](file:///home/namelaptop/Desktop/C/CPE101_Project/src/portfolio.c) เพื่อตรวจสอบ Available Balance ก่อนส่งเข้า Engine เสมอ หากเป็น Limit Order จะมีการ Lock เงินไว้ล่วงหน้าเพื่อป้องกัน Double Spending และหากเป็น Market Order ฝั่งซื้อ ระบบจะคำนวณและจำกัดไม่ให้ซื้อเกินเงินสดที่มีอยู่ในกระเป๋าจริง

---
*เอกสารนี้จัดทำขึ้นสำหรับโปรเจกต์ CPE101 สามารถใช้เป็นเอกสารประกอบการส่งงานและเตรียมตัวสอบสัมภาษณ์ได้ทันที*
