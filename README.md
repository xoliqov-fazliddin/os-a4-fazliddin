# Protsessor rejalashtirish simulyatori (C)

**Talaba:** Xoliqov Fazliddin  
**Guruh:** SRM003-2  
**Fan:** Operatsion tizimlar  
**Mavzu:** FCFS, SJF, ustuvorlik va Round Robin rejalashtirish algoritmlari

## Loyiha haqida

Bu konsol dasturi operatsion tizimlarda protsessor vaqtini jarayonlarga taqsimlashning to‘rtta usulini simulyatsiya qiladi. Foydalanuvchi har bir jarayonning kelish vaqti, bajarilish davomiyligi va ustuvorlik darajasini kiritadi. Dastur har bir algoritm uchun Gantt jadvalini, kutish, aylanish, javob va yakunlanish vaqtlarini chiqaradi.

Kichikroq ustuvorlik raqami yuqoriroq ustuvorlikni bildiradi. SJF va ustuvorlik algoritmlari bu loyihada uzilishsiz (non-preemptive) ishlaydi. Round Robin uchun vaqt kvanti foydalanuvchidan olinadi.

## Algoritmlar

- **FCFS** — birinchi kelgan jarayon birinchi bajariladi.
- **SJF** — tayyor jarayonlar orasidan bajarilish vaqti eng qisqasi tanlanadi.
- **Priority** — tayyor jarayonlar orasidan ustuvorligi eng yuqorisi tanlanadi.
- **Round Robin** — jarayonlar navbat bilan belgilangan vaqt kvantigacha ishlaydi.

Kelish vaqti bir xil bo‘lsa, kiritish tartibi bo‘yicha tanlanadi. CPU bo‘sh qolgan vaqt Gantt jadvalida `IDLE` sifatida ko‘rsatiladi.
Dastur 1–50 ta jarayonni qabul qiladi; kelish vaqti, bajarilish vaqti, ustuvorlik va vaqt kvanti uchun kiritish chegarasi 0–1 000 000 (bajarilish vaqti va kvant kamida 1).

## Talablar

- C11 standartini qo‘llaydigan kompilyator (GCC, Clang yoki mos MSYS2 MinGW GCC)
- `make` buyrug‘i ixtiyoriy; Makefile mavjud bo‘lgani uchun tavsiya qilinadi

## Kompilyatsiya va ishga tushirish

Linux, macOS yoki MinGW terminalida:

```sh
make
./scheduler
```

Yoki kompilyatsiya va ishga tushirishni bir buyruqda bajarish uchun `make run` dan foydalaning.

Make o‘rnatilmagan bo‘lsa:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o scheduler
./scheduler
```

Windows PowerShell’da GCC mavjud bo‘lsa:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o scheduler.exe
./scheduler.exe
```

## Kiritish namunasi

```text
Jarayonlar soni: 3
P1 kelish vaqti: 0
P1 bajarilish vaqti: 5
P1 ustuvorligi: 2
P2 kelish vaqti: 1
P2 bajarilish vaqti: 3
P2 ustuvorligi: 1
P3 kelish vaqti: 2
P3 bajarilish vaqti: 1
P3 ustuvorligi: 3
Round Robin vaqt kvanti: 2
```

Dastur natijada har bir algoritmning bajarilish tartibi va jarayonlar bo‘yicha vaqt ko‘rsatkichlarini alohida chiqaradi.

## Namuna natijasi

Yuqoridagi kiritish uchun Gantt tartibi va o‘rtacha qiymatlar quyidagicha bo‘ladi:

| Algoritm | Gantt tartibi | O‘rtacha kutish | O‘rtacha aylanish | O‘rtacha javob |
|---|---|---:|---:|---:|
| FCFS | P1 → P2 → P3 | 3.33 | 6.33 | 3.33 |
| SJF | P1 → P3 → P2 | 2.67 | 5.67 | 2.67 |
| Priority | P1 → P2 → P3 | 3.33 | 6.33 | 3.33 |
| Round Robin (q=2) | P1 → P2 → P3 → P1 → P2 → P1 | 3.33 | 6.33 | 1.00 |

## Hisoblashlar

- `Aylanish vaqti = Yakunlanish vaqti − Kelish vaqti`
- `Kutish vaqti = Aylanish vaqti − Bajarilish vaqti`
- `Javob vaqti = Birinchi marta CPU olgan vaqt − Kelish vaqti`

Round Robin’da jarayonlar kesimlarga bo‘linib bajariladi; boshqa uch algoritmda jarayon tugaguncha CPU’ni egallaydi.

## Himoya uchun qisqa savollar

1. FCFS’da uzoq jarayon oldinda tursa, keyingi qisqa jarayonlarga qanday ta’sir qiladi?
2. SJF nega o‘rtacha kutish vaqtini kamaytirishi mumkin va qaysi holatda jarayon uzoq kutib qolishi mumkin?
3. Priority algoritmida kichik raqam nimani anglatadi? Starvation nima?
4. Round Robin’da vaqt kvanti juda kichik yoki juda katta bo‘lsa nima o‘zgaradi?
5. Gantt jadvalidan kutish va aylanish vaqtlarini qanday hisoblash mumkin?

## Muallif

Xoliqov Fazliddin — **SRM003-2**.
