# ข้อเสนอโครงการ (Project Proposal)
**วิชา:** CPE101 การเขียนโปรแกรมคอมพิวเตอร์ (Computer Programming)  
**หมวดหมู่วิชา:** Financial System / Financial Simulation  
**ชื่อโครงการ (ภาษาไทย):** ระบบจำลองกระดานเทรดออฟไลน์เพื่อการเรียนรู้กลไกตลาดการเงินและบริหารพอร์ตการลงทุน  
**ชื่อโครงการ (ภาษาอังกฤษ):** C-Exchange: Terminal-Based Educational Trading Simulator & Limit Order Book Engine  
**ภาษาที่ใช้:** Pure C (มาตรฐาน C99/C11)  
**รูปแบบระบบ:** Standalone / Offline Application (Terminal TUI)  
**ขอบเขตสินทรัพย์:** 1 สินทรัพย์อ้างอิงเดี่ยว (Single Asset เช่น BTC/USD หรือ STK/USD) เพื่อเน้นประสิทธิภาพของ Data Structure  

---

## 1. ที่มาและความสำคัญ (Background & Rationale)
ในปัจจุบัน ความรู้ด้านการเงินและการลงทุนในสินทรัพย์ (เช่น หุ้น หรือ คริปโทเคอร์เรนซี) ได้รับความสนใจอย่างแพร่หลาย แต่ผู้เริ่มต้นจำนวนมากมักเผชิญกับอุปสรรคสำคัญ 2 ประการ:
1. **ความเสี่ยงทางการเงิน:** การเริ่มฝึกเทรดบนกระดานจริงมีความเสี่ยงที่จะสูญเสียเงินทุนจริง
2. **ความไม่เข้าใจกลไกเบื้องหลัง (Black Box Problem):** แพลตฟอร์มส่วนใหญ่แสดงผลเพียงกราฟและปุ่มซื้อขาย โดยไม่ได้อธิบายว่าคำสั่งซื้อขายถูกจับคู่อย่างไร (Matching Engine), สภาพคล่องเกิดจากไหน (Order Book Depth & Liquidity), และคำว่า Bid/Ask Spread ส่งผลต่อต้นทุนอย่างไร

โครงการนี้จึงถูกพัฒนาขึ้นเพื่อเป็น **เครื่องมือจำลองการเทรดออฟไลน์ที่เน้นการเรียนรู้ (Educational Simulator)** ควบคู่ไปกับการฝึกทักษะการเขียนโปรแกรมเชิงระบบ (Systems Programming) ในระดับต่ำด้วยภาษา C ซึ่งเปิดโอกาสให้ผู้ใช้ได้เห็นภาพกลไกการทำงานของตลาดอย่างโปร่งใส และฝึกฝนการตัดสินใจซื้อขายในสภาวะตลาดต่าง ๆ โดยไม่ต้องกังวลเรื่องความเสี่ยง

---

## 2. วัตถุประสงค์ (Objectives)

### 2.1 วัตถุประสงค์ด้านการเรียนรู้การเทรด (Educational Goals)
1. เพื่อให้ผู้เรียนเข้าใจกลไกสมุดคำสั่งซื้อขาย (**Limit Order Book - LOB**) และความแตกต่างระหว่าง **Limit Order** และ **Market Order**
2. เพื่อให้เห็นการทำงานของระบบคิวจับคู่คำสั่งแบบ **Price-Time Priority (FIFO)** และผลกระทบของ **Bid-Ask Spread** และ **Slippage**
3. เพื่อฝึกทักษะการบริหารความเสี่ยง (Risk Management) และเข้าใจการคำนวณกำไร/ขาดทุนจริง (Realized vs. Unrealized P&L) ผ่านโหมด Sandbox เงินทุนจำลอง
4. เพื่อศึกษาพฤติกรรมตลาดในสถานการณ์จำลองต่าง ๆ (Scenarios) เช่น สภาวะตลาดปกติ (Normal), ตลาดขาขึ้น (Bull Run), หรือสภาวะเทขายอย่างตื่นตระหนก (Panic Sell)

### 2.2 วัตถุประสงค์ด้านวิศวกรรมคอมพิวเตอร์ (Computer Engineering & C Goals)
1. ประยุกต์ใช้โครงสร้างข้อมูล **Doubly Linked List** และ **Queue** ในการจัดการคิวคำสั่งซื้อขายอย่างมีประสิทธิภาพ
2. จัดการหน่วยความจำแบบพลวัต (**Dynamic Memory Allocation**) ผ่าน `malloc` และ `free` อย่างปลอดภัย โดยไม่มีการรั่วไหลของหน่วยความจำ (**Zero Memory Leak**)
3. พัฒนาระบบบันทึกข้อมูลแบบ **File I/O** เพื่อบันทึกประวัติการเทรด (Audit Log) และสถานะบัญชีผู้ใช้
4. ออกแบบโครงสร้างโค้ดแบบแยกโมดูล (**Modular Programming**) ผ่าน Header Files (`.h`) และ Source Files (`.c`) จัดการการคอมไพล์ด้วย `Makefile`

---

## 3. ขอบเขตการทำงานของระบบ (Project Scope)

### 3.1 ระบบหลัก (Core Systems)
- **Limit Order Book & Matching Engine:**  
  - รองรับฝั่งซื้อ (Bids) เรียงราคาสูงไปต่ำ และฝั่งขาย (Asks) เรียงราคาต่ำไปสูง  
  - อัลกอริทึมจับคู่คำสั่งแบบ Price-Time Priority
- **Market-Maker Bots (ระบบสร้างสภาพคล่องจำลอง):**  
  - บอททำงานแบบออฟไลน์ด้วยตรรกะ Random Walk / Geometric Brownian Motion เพื่อวางออเดอร์สลับซื้อขายอย่างต่อเนื่อง ทำให้กระดานมีสภาพคล่องและราคาเคลื่อนไหวตลอดเวลา
- **Portfolio & Balance Management:**  
  - บัญชีเงินสดจำลอง (Cash Balance เช่น 10,000 USD) และสินทรัพย์จำลอง (เช่น BTC)  
  - ระบบตรวจสอบยอดเงินก่อนส่งออเดอร์ (ป้องกันเงินติดลบ) และคำนวณต้นทุนเฉลี่ย (Average Cost)

### 3.2 ฟีเจอร์เพื่อการเรียนรู้ (Educational & Simulation Features)
- **Learning & Sandbox Mode:**  
  - หน้าคำศัพท์และคำอธิบายกลไก (Tooltips/Guide) อธิบายความหมายของ Bid, Ask, Spread, Volume, Limit vs. Market Order  
- **Market Scenarios & Bot Settings (ระบบตั้งค่าสภาวะตลาด):**  
  - มีเมนู **Settings** ให้ผู้ใช้ปรับเปลี่ยนสภาวะตลาดแบบ Real-time เพื่อสังเกตผลกระทบต่อราคา:  
    1. *Normal Drift:* ตลาดสมดุล มีการซื้อ-ขายในกรอบราคาปกติ  
    2. *Bull Market:* ฝั่งซื้อหนาแน่น ราคามีแนวโน้มปรับขึ้นต่อเนื่อง  
    3. *Panic Dump:* ฝั่งขายเทขายอย่างรวดเร็ว ปริมาณฝั่งซื้อไม่พอ เกิดภาวะ Slippage สูง  
    4. *Bot Speed/Volume Setting:* ปรับระดับความเร็วและความถี่ในการส่งคำสั่งของบอท  
- **Post-Trade Performance Analytics (สรุปผลการเทรด):**  
  - รายงานสรุปหลังจบเซสชัน เช่น กำไร/ขาดทุนสุทธิ (Total Return %), อัตราการเทรดสำเร็จ (Win Rate), และประวัติรายการที่ Match ได้ทั้งหมด

### 3.3 ส่วนแสดงผลและจัดเก็บข้อมูล (UI & Persistence)
- **ANSI Terminal Dashboard (TUI):**  
  - หน้าจอสีเขียว-แดง แบ่งสัดส่วนชัดเจน: ด้านซ้ายแสดง Order Book, ด้านขวาแสดงประวัติการ Match ล่าสุด, ด้านล่างแสดงยอดพอร์ตและเมนูควบคุม  
- **File Persistence:**  
  - โหลดและบันทึกประวัติธุรกรรมลงไฟล์ `transactions.log`  
  - บันทึกสถานะพอร์ตและประวัติการเทรดของผู้ใช้ลงไฟล์ข้อมูล `users.dat`

---

## 4. โครงสร้างข้อมูลและสถาปัตยกรรม (Data Structures & Architecture)

```
[ User Input / CLI ]        [ Market-Maker Bots / Scenario Generator ]
         │                                      │
         └──────────────────┬───────────────────┘
                            ▼
             [ Order Validator & Risk Check ]
             - ตรวจสอบยอดเงิน / เช็คปริมาณที่เทรดได้
                            │
                            ▼
         ┌──────────────────────────────────────┐
         │        Matching Engine (FIFO)        │
         │ - Bids: Doubly Linked List (High->Low)│
         │ - Asks: Doubly Linked List (Low->High)│
         └──────────────────┬───────────────────┘
                            │
             ┌──────────────┴──────────────┐
             ▼                             ▼
   [ Portfolio & Ledger ]        [ Persistence Layer ]
   - Update Cash/Asset Balance   - Append to `transactions.log`
   - Calculate Realized P&L      - Save user profile
             │                             │
             └──────────────┬──────────────┘
                            ▼
           [ Educational Terminal TUI ]
           - Order Book Visualizer
           - Learning Tooltips / P&L Status
```

---

## 5. แผนการดำเนินงาน (Timeline & Milestones)

| สัปดาห์ / เฟส | กิจกรรมหลัก | ผลลัพธ์ที่ได้ |
| :---: | :--- | :--- |
| **Phase 1** | วางโครงสร้างโปรเจกต์ กำหนด Header Structs และโมดูล Order | ไฟล์ `order.h`, `order.c` และโครงสร้างหน่วยความจำ |
| **Phase 2** | พัฒนา Order Book (Doubly Linked List) และระบบ Matching Engine | อัลกอริทึม Price-Time Matching พร้อม unit test |
| **Phase 3** | พัฒนาระบบ Portfolio, บอทจำลองสภาพคล่อง (Bots) และโหมดสถานการณ์ | ระบบเทรดจำลองและคำนวณกำไรขาดทุนสมบูรณ์ |
| **Phase 4** | พัฒนา Terminal TUI (ANSI Colors), หน้าจอโหมดการเรียนรู้ และ File I/O | โปรแกรมมี Dashboard สวยงาม โหลด/เซฟข้อมูลได้ |
| **Phase 5** | ทดสอบความเสถียร ตรวจสอบ Memory Leak ด้วย `valgrind` และทำคู่มือ | โค้ดสะอาด Zero Memory Leak พร้อมสไลด์พรีเซนต์ |

---

## 6. ประโยชน์ที่คาดว่าจะได้รับ (Expected Benefits)
1. **สำหรับผู้ใช้/ผู้เรียน:** ได้รับความรู้เชิงลึกเกี่ยวกับกลไกตลาดทุน ฝึกฝนการเทรดในสภาพแวดล้อมจำลองที่ปลอดภัย และเข้าใจศัพท์ทางการเงินอย่างถ่องแท้
2. **สำหรับเกณฑ์การประเมินวิชาคอมพ์:** แสดงทักษะขั้นสูงด้านภาษา C ทั้งการจัดการ Pointer, การออกแบบ Data Structure ที่ซับซ้อน (Linked List/Queue), การบริหาร Memory ที่รัดกุม, และการออกแบบโปรแกรมเป็นโมดูลตามมาตรฐานวิศวกรรมซอฟต์แวร์
