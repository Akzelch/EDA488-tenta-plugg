# CH32V307 / MD307 Quick Reference — EDA488 MOP

**Source of truth:** QuickGuideMD307.pdf (Roger Johansson, Chalmers 2026-03-15)
**Board:** MD307, WCH CH32V307VCT6, RISC-V RV32IMAC
**System clock:** 144 MHz after `dbg_clockinit()`
**CRITICAL clock trap:** `dbg_clockinit()` enables clocks for GPIOA, GPIOD, GPIOE, TIM6, TIM7, AFIO, USART1. GPIOB and GPIOC require manual RCC_APB2ENR enable.
**CRITICAL timer trap:** `dbg_delay_ms()` uses TIM7 internally — do not reconfigure TIM7.
**Exam-pattern catalogue:** see `docs/09-exam-patterns.html` (seven recurring archetypes) and `docs/10-memory-mapped-ports.html` (the Uppgift-4 struct+bitfield+union pattern).
**Old papers:** `old-exams/*.pdf` are all MD407 (ARM); use them for question shapes only. ARM register names (`GPIOx_MODER`, `NVIC_ISERn`, `STK_LOAD`) must be translated to MD307 equivalents — see the table in `CLAUDE.md`.

---

## CSRs

| CSR | Number | Purpose |
|-----|--------|---------|
| mstatus | 0x300 | Global interrupt/privilege state |
| mtvec | 0x305 | Trap vector base + mode |
| mepc | 0x341 | Exception return PC |
| mcause | 0x342 | Exception cause |
| mtval | 0x343 | Faulting address or instruction |
| gintenr | 0x800 | WCH global interrupt enable (non-standard) |

### mstatus bits
| Bit | Name | Description |
|-----|------|-------------|
| 3 | MIE | Machine interrupt enable (current) |
| 7 | MPIE | MIE saved on exception entry |
| 12:11 | MPP | Privilege mode saved on entry (11=M-mode) |

### mtvec bits
| Bits | Name | Behavior |
|------|------|---------|
| 31:2 | BASE | Trap handler base address (4-byte aligned) |
| 1:0 | MODE | 0=direct (PC←BASE), 1=vectored (PC←BASE+cause×4), 3=WCH table (PC←M[BASE+IRQ×4]) |

### mcause
- Bit 31 = 1: interrupt; bit 31 = 0: exception
- Bits 30:0: cause code (interrupt number or exception code)

### Exception entry (hardware, automatic)
1. `mepc` ← PC of interrupted/faulting instruction
2. `mstatus.MPIE` ← `mstatus.MIE`
3. `mstatus.MIE` ← 0 (interrupts disabled)
4. `mstatus.MPP` ← current privilege
5. PC ← dispatch per mtvec MODE

### mret (exception return)
1. PC ← mepc
2. MIE ← MPIE
3. privilege ← MPP

---

## PFIC (Programmable Fast Interrupt Controller)

**IRQ→register formula:** for IRQ number `k`:
- Register index `n` = `k / 32 + 1` (integer division)
- Bit position = `k % 32`

| Register family | Base address | Function |
|----------------|-------------|---------|
| PFIC_IENR1/2/3 | 0xE000E100/104/108 | Enable IRQs (W1S) |
| PFIC_IRER1/2/3 | 0xE000E180/184/188 | Disable IRQs (W1C) |
| PFIC_IPR1/2/3  | 0xE000E200/204/208 | Set pending (W1S) |
| PFIC_IPSR1/2/3 | 0xE000E240/244/248 | Pending status (read) |
| PFIC_IPRR1/2/3 | 0xE000E280/284/288 | Clear pending (W1C) |
| PFIC_IACTR1/2/3| 0xE000E300/304/308 | Active status (read) |

---

## IRQ Number Table

| Peripheral | IRQ | PFIC reg | Bit | PFIC address |
|-----------|-----|---------|-----|-------------|
| EXTI0 | 22 | IENR1 | 22 | 0xE000E100 |
| EXTI1 | 23 | IENR1 | 23 | 0xE000E100 |
| EXTI2 | 24 | IENR1 | 24 | 0xE000E100 |
| EXTI3 | 25 | IENR1 | 25 | 0xE000E100 |
| EXTI4 | 26 | IENR1 | 26 | 0xE000E100 |
| EXTI9_5 | 39 | IENR2 | 7  | 0xE000E104 |
| EXTI15_10 | 56 | IENR2 | 24 | 0xE000E104 |
| USART1 | 53 | IENR2 | 21 | 0xE000E104 |
| USART2 | 54 | IENR2 | 22 | 0xE000E104 |
| USART3 | 55 | IENR2 | 23 | 0xE000E104 |
| TIM6_IRQn | 70 | IENR3 | 6  | 0xE000E108 |
| TIM7_IRQn | 71 | IENR3 | 7  | 0xE000E108 |

IRQ number = vector table Id (PFIC_IENRn formula: n = IRQ/32+1, bit = IRQ%32).

**PFIC bug in official lösningsförslag (Uppgift 6):** Uses `PFIC_IENR1` bit 24 (EXTI2/IRQ24) for EXTI line 12 (PB12). Correct is `PFIC_IENR2` bit 24 (EXTI15_10/IRQ56).

---

## EXTI (External Interrupt)

### AFIO — port routing
| Register | Address | Controls |
|---------|---------|---------|
| AFIO_EXTICR1 | 0x40010008 | EXTI lines 0–3 |
| AFIO_EXTICR2 | 0x4001000C | EXTI lines 4–7 |
| AFIO_EXTICR3 | 0x40010010 | EXTI lines 8–11 |
| AFIO_EXTICR4 | 0x40010014 | EXTI lines 12–15 |

Each EXTI line occupies 4 bits in its CRn register.
Port encoding: A=0, B=1, C=2, D=3, E=4

Field position for EXTI line `n` within CRn: bits `((n%4)*4 + 3) : (n%4)*4`

### EXTI control registers
| Register | Address | Function | Clear method |
|---------|---------|---------|-------------|
| EXTI_INTENR | 0x40010400 | Interrupt enable mask (bit=line) | — |
| EXTI_EVENR  | 0x40010404 | Event enable mask | — |
| EXTI_RTENR  | 0x40010408 | Rising edge trigger enable | — |
| EXTI_FTENR  | 0x4001040C | Falling edge trigger enable | — |
| EXTI_SWIEVR | 0x40010410 | Software interrupt trigger | — |
| EXTI_INTFR  | 0x40010414 | Pending flags | W1C (write 1 to clear) |

### EXTI 6-step recipe
1. RCC: enable AFIO clock (RCC_APB2ENR bit0), enable GPIO port clock
2. GPIO: configure pin as input (floating or pull-up/down)
3. AFIO_EXTICRn: route GPIO port to EXTI line
4. EXTI RTENR/FTENR: select edge(s)
5. EXTI INTENR: enable line
6. PFIC_IENRn: enable IRQ (use formula)
7. mstatus MIE: set bit3 (or use `__enable_irq()`)

---

## RCC

| Register | Address |
|---------|---------|
| RCC_APB2ENR | 0x40021018 |
| RCC_APB1ENR | 0x4002101C |

### RCC_APB2ENR bits
| Bit | Peripheral |
|-----|-----------|
| 0 | AFIO |
| 2 | GPIOA |
| 3 | GPIOB |
| 4 | GPIOC |
| 5 | GPIOD |
| 6 | GPIOE |
| 14 | USART1 |

### RCC_APB1ENR bits
| Bit | Peripheral |
|-----|-----------|
| 4 | TIM6 |
| 5 | TIM7 |
| 17 | USART2 |
| 18 | USART3 |

---

## GPIO

| Port | Base address |
|------|-------------|
| GPIOA | 0x40010800 |
| GPIOB | 0x40010C00 |
| GPIOC | 0x40011000 |
| GPIOD | 0x40011400 |
| GPIOE | 0x40011800 |

### GPIO register offsets
| Offset | Register | Function |
|--------|---------|---------|
| 0x00 | CFGLR | Config pins 0–7 (4 bits each) |
| 0x04 | CFGHR | Config pins 8–15 (4 bits each) |
| 0x08 | INDR  | Input data (read pin states) |
| 0x0C | OUTDR | Output data |
| 0x10 | BSHR  | Bit set/reset: bits[15:0]=set, bits[31:16]=clear (atomic) |
| 0x14 | BCR   | Bit clear: bits[15:0]=clear (atomic) |
| 0x18 | LCKR  | Lock configuration |

### CFGLR/CFGHR pin encoding
Each pin = 4 bits: `CNF[3:2] | MODE[1:0]`
Pin `n` in CFGLR: bits `(n*4+3):(n*4)` for n=0..7
Pin `n` in CFGHR: bits `((n-8)*4+3):((n-8)*4)` for n=8..15

### CNF/MODE table (15 valid combinations; CNF=11,MODE=00 is INVALID)

| CNF[3:2] | MODE[1:0] | Direction | Type |
|---------|---------|-----------|------|
| 00 | 00 | Input | Analog |
| 01 | 00 | Input | Floating (reset state) |
| 10 | 00 | Input | Pull-up/pull-down (OUTDR=1→pull-up, 0→pull-down) |
| **11** | **00** | **—** | **INVALID / DO NOT USE** |
| 00 | 01 | Output ≤10 MHz | Push-pull |
| 01 | 01 | Output ≤10 MHz | Open-drain |
| 10 | 01 | Output ≤10 MHz | Alt-function push-pull |
| 11 | 01 | Output ≤10 MHz | Alt-function open-drain |
| 00 | 10 | Output ≤2 MHz  | Push-pull |
| 01 | 10 | Output ≤2 MHz  | Open-drain |
| 10 | 10 | Output ≤2 MHz  | Alt-function push-pull |
| 11 | 10 | Output ≤2 MHz  | Alt-function open-drain |
| 00 | 11 | Output ≤50 MHz | Push-pull |
| 01 | 11 | Output ≤50 MHz | Open-drain |
| 10 | 11 | Output ≤50 MHz | Alt-function push-pull |
| 11 | 11 | Output ≤50 MHz | Alt-function open-drain |

---

## USART

| Peripheral | Base address |
|-----------|-------------|
| USART1 | 0x40013800 |
| USART2 | 0x40004400 |
| USART3 | 0x40004800 |

### USART register offsets
| Offset | Register | Function |
|--------|---------|---------|
| 0x00 | STATR | Status flags |
| 0x04 | DATAR | Data: write→TDR, read→RDR |
| 0x08 | BRR   | Baud rate divisor |
| 0x0C | CTLR1 | Control 1 |
| 0x10 | CTLR2 | Control 2 |
| 0x14 | CTLR3 | Control 3 |

### STATR bits
| Bit | Name | Description |
|-----|------|-------------|
| 0 | PE   | Parity error |
| 1 | FE   | Framing error |
| 2 | NE   | Noise error |
| 3 | ORE  | Overrun error |
| 4 | IDLE | Idle line detected |
| 5 | RXNE | RX not empty — data ready to read |
| 6 | TC   | Transmission complete |
| 7 | TXE  | TX empty — ready to write next byte |
| 8 | LBD  | LIN break detected |
| 9 | CTS  | CTS flag |

### CTLR1 bits
| Bit | Name | Description |
|-----|------|-------------|
| 2 | RE     | Receiver enable |
| 3 | TE     | Transmitter enable |
| 5 | RXNEIE | RXNE interrupt enable |
| 6 | TCIE   | TC interrupt enable |
| 7 | TXEIE  | TXE interrupt enable |
| 8 | PEIE   | Parity error interrupt enable |
| 10 | PCE   | Parity control enable |
| 12 | M     | Word length (0=8-bit, 1=9-bit) |
| 13 | UE    | USART enable |

### BRR formula
```
BRR = f_CLK / baud_rate
```
Example: 144 MHz, 115200 baud → BRR = 144000000 / 115200 = 1250 = 0x04E2

---

## SysTick

| Register | Address | Function |
|---------|---------|---------|
| STK_CTLR | 0xE000F000 | Control |
| STK_SR   | 0xE000F004 | Status (CNTIF flag) |
| STK_CNTL | 0xE000F008 | Counter low 32 bits |
| STK_CNTH | 0xE000F00C | Counter high 32 bits |
| STK_CMPLR | 0xE000F010 | Compare low 32 bits |
| STK_CMPHR | 0xE000F014 | Compare high 32 bits |

Counter and compare are 64-bit values split across L/H register pairs.

### STK_CTLR bits
| Bit | Name | Description |
|-----|------|-------------|
| 0 | STE   | SysTick enable |
| 1 | STIE  | Interrupt enable (fires when CNT ≥ CMP) |
| 2 | STCLK | Clock source: 0=HCLK/8, 1=HCLK (144 MHz) |
| 3 | STRE  | Auto-reload (1=continuous, 0=one-shot) |
| 4 | MODE  | Count mode: 0=up, 1=down (up is typical) |
| 5 | INIT  | Write 1 to reset CNT to 0 |
| 31 | SWIE | Software interrupt trigger |

### STK_SR bits
| Bit | Name | Clear method |
|-----|------|-------------|
| 0 | CNTIF | **W0C — write 0 to clear** (NOT write 1!) |

### SysTick timing formula
```
CMP = T_seconds × f_CLK    (when STCLK=1, using full 144 MHz)
CMP = T_seconds × (f_CLK / 8)  (when STCLK=0)

Example: 1 ms at 144 MHz, STCLK=1 → CMP = 0.001 × 144000000 = 144000
```

---

## TIMER6 / TIMER7

| Peripheral | Base address |
|-----------|-------------|
| TIM6 | 0x40001000 |
| TIM7 | 0x40001400 |

### Timer register offsets
| Offset | Register | Function |
|--------|---------|---------|
| 0x00 | CTLR1     | Control 1 |
| 0x0C | DMAINTENR | DMA/interrupt enable |
| 0x10 | INTFR     | Interrupt flags |
| 0x14 | SWEVGR    | Software event generation |
| 0x24 | CNT       | Counter value |
| 0x28 | PSC       | Prescaler |
| 0x2C | ATRLR     | Auto-reload register |

### CTLR1 bits
| Bit | Name | Description |
|-----|------|-------------|
| 0 | CEN  | Counter enable |
| 1 | UDIS | Update disable (0=updates enabled) |
| 2 | URS  | Update request source (0=any, 1=overflow only) |
| 3 | OPM  | One-pulse mode (stop after update event) |
| 7 | ARPE | Auto-reload preload enable |

### DMAINTENR bits
| Bit | Name | Description |
|-----|------|-------------|
| 0 | UIE | Update interrupt enable |

### INTFR bits
| Bit | Name | Clear method |
|-----|------|-------------|
| 0 | UIF | Update interrupt flag — **W0C (write 0 to clear)** |

### SWEVGR bits
| Bit | Name | Description |
|-----|------|-------------|
| 0 | UG | Software update event (force reload of PSC/ATRLR, reset CNT) |

### Update event frequency formula
```
UE_Hz = CLK_Hz / ((PSC + 1) × (ATRLR + 1))

Solving for PSC+1 and ATRLR+1 given target frequency:
  product = CLK_Hz / UE_Hz
  choose ATRLR+1 and PSC+1 such that their product = CLK_Hz / UE_Hz

Example: 1 Hz at 144 MHz
  product = 144000000
  PSC+1 = 14400, ATRLR+1 = 10000  → PSC=14399, ATRLR=9999
```

### Timer IRQs
| Timer | IRQ | PFIC_IENR3 bit |
|-------|-----|---------------|
| TIM6 | 70 | 6 |
| TIM7 | 71 | 7 |

---

## W0C vs W1C Reference

| Register | Flag | Clear convention |
|---------|------|-----------------|
| EXTI_INTFR | Pending | **W1C** (write 1 to clear) |
| STK_SR | CNTIF | **W0C** (write 0 to clear) |
| TIMx INTFR | UIF | **W0C** (write 0 to clear) |
| USART STATR | RXNE, TC | Read STATR then read/write DATAR (auto-clear) |

---

## Common Patterns

### Enable a GPIO output pin (e.g., PA5 push-pull 50 MHz)
```c
RCC->APB2ENR |= (1 << 2);                // GPIOA clock
GPIOA->CFGLR &= ~(0xF << (5*4));        // clear pin5 field
GPIOA->CFGLR |=  (0x3 << (5*4));        // CNF=00,MODE=11 → push-pull 50MHz
```

### Enable a GPIO input with pull-up (e.g., PB12)
```c
RCC->APB2ENR |= (1 << 0) | (1 << 3);   // AFIO + GPIOB clock
GPIOB->CFGHR &= ~(0xF << ((12-8)*4));  // clear pin12 field
GPIOB->CFGHR |=  (0x8 << ((12-8)*4));  // CNF=10,MODE=00 → input pull-up/down
GPIOB->OUTDR |=  (1 << 12);            // pull-up (ODR=1)
```

### EXTI falling edge on PB12 → IRQ 56 (EXTI15_10)
```c
// AFIO route PB12 to EXTI12: EXTICR4 bits[3:0] = 1 (port B)
// EXTI line n: field at bits[((n%4)*4+3):((n%4)*4)]; EXTI12→bits[3:0], shift=0
AFIO->EXTICR[3] &= ~(0xF << 0);
AFIO->EXTICR[3] |=  (0x1 << 0);   // port B
EXTI->FTENR  |= (1 << 12);   // falling edge
EXTI->INTENR |= (1 << 12);   // enable interrupt
PFIC->IENR[2-1] |= (1 << 24); // PFIC_IENR2 bit24 (IRQ56)
// Note: PFIC->IENR array is 0-indexed; IENR2 = index 1
```

### SysTick 1 ms periodic interrupt
```c
STK->CMPLR = 144000 - 1;     // 144MHz / 144000 = 1kHz
STK->CMPHR = 0;
STK->CTLR = (1<<5)|(1<<3)|(1<<2)|(1<<1)|(1<<0); // INIT|STRE|STCLK|STIE|STE
// In ISR: STK->SR &= ~(1<<0);  // W0C clear CNTIF
```

### TIM6 1 Hz interrupt
```c
RCC->APB1ENR |= (1 << 4);    // TIM6 clock
TIM6->PSC   = 14399;         // prescaler
TIM6->ATRLR = 9999;          // auto-reload
TIM6->DMAINTENR |= (1 << 0); // UIE
TIM6->CTLR1 |= (1 << 0);     // CEN
PFIC->IENR[3-1] |= (1 << 6); // PFIC_IENR3 bit6 (IRQ70)
// In ISR: TIM6->INTFR &= ~(1<<0);  // W0C clear UIF
```
