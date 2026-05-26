# EDA488 MOP — Exam Study Assistant

A Claude Code–powered teaching assistant for **EDA488 Maskinorienterad programmering (MOP)** at Chalmers. Ask exam-level questions about bare-metal RISC-V programming on the MD307 board and get answers grounded in the course's own reference material.

---

## What this is

The repo packages the study material for EDA488 (CH32V307 / MD307 board, RISC-V RV32IMAC) together with a `CLAUDE.md` that turns Claude Code into a domain-specific teaching assistant. When you open this folder in Claude Code, the assistant:

- loads `docs/QUICKREF.md` as its primary source of truth
- falls back to the HTML study guides in `docs/` for deeper detail
- falls back to the original PDF references only when needed
- flags whenever an answer comes from training data rather than the course material
- warns you about known bugs in the official exam solutions (Uppgift 6 PFIC)

---

## Repository layout

```
docs/
  QUICKREF.md            ← dense register reference (load this first)
  01-interrupts.html     ← CSRs, exception entry/exit sequence
  02-pfic.html           ← PFIC register families, IRQ→(register,bit) formula
  03-exti.html           ← EXTI signal path, AFIO routing, 6-step recipe
  04-example-exti.html   ← Uppgift 6 annotated walkthrough + PFIC bug note
  05-gpio.html           ← CNF/MODE table, clock trap, BSHR/BCR atomics
  06-usart.html          ← STATR flags, BRR formula, CTLR1, polling/interrupt
  07-systick.html        ← STK_CTLR bits, CNTIF W0C, timing math
  08-timer.html          ← UE formula, PSC/ATRLR selection, TIM6/7 IRQs
  index.html             ← GitHub Pages index
  styles.css

QuickGuideMD307.pdf                           ← original exam reference (Roger Johansson, 2026-03-15)
MOP-2026-Exempeltentamen-EDA488-Losningsforslag.pdf  ← example exam + solutions
struct.c                                      ← SysTick struct definition example
CLAUDE.md                                     ← assistant persona and source-of-truth rules
```

---

## How to boot your own teaching assistant

### Prerequisites

- [Claude Code CLI](https://claude.ai/code) installed and authenticated
- Git

### Steps

```bash
# 1. Clone the repo
git clone https://github.com/<your-handle>/EDA488-tenta-plugg
cd EDA488-tenta-plugg

# 2. Open Claude Code in this directory
claude
```

That's it. The `CLAUDE.md` in the repo root is loaded automatically by Claude Code when it starts in this directory. The assistant persona, source-of-truth hierarchy, and exam-trap warnings are all defined there — no extra configuration needed.

### Optional: read the PDFs

The PDF files contain image pages that require OCR to extract. If you want Claude Code to be able to read them directly:

```bash
pip install pymupdf pytesseract
# also install Tesseract: https://tesseract-ocr.github.io/tessdoc/Installation.html
```

The HTML study guides in `docs/` cover the same material in a format Claude Code can read natively, so the PDFs are rarely needed.

---

## Asking good questions

The assistant is tuned for exam-style questions. Examples that work well:

- "How do I configure EXTI line 12 on PB12 to trigger on falling edge?"
- "What is the correct PFIC register and bit for EXTI15_10?"
- "Walk me through the PFIC formula for TIM6."
- "What is the difference between W0C and W1C? Which flags use which?"
- "Why does reconfiguring TIM7 break `dbg_delay_ms()`?"
- "Show me how to calculate BRR for 9600 baud at 144 MHz."

---

## Adapting this for another course

1. Replace the content in `docs/` with your own study guides and quick-reference material.
2. Edit `CLAUDE.md`:
   - Update the **Role** section with the course name, board, and context.
   - Update the **Source of Truth Hierarchy** to point at your new files.
   - Update **Critical Exam Traps** with the gotchas specific to your course.
3. Push the repo and open it in Claude Code.

The pattern — a dense `QUICKREF.md` as the LLM-facing anchor plus per-topic HTML guides for depth — works for any hardware-heavy or register-intensive course.

---

## Known issues

- The official *Lösningsförslag* for Uppgift 6 contains a PFIC bug (uses `PFIC_IENR1` bit 24 instead of `PFIC_IENR2` bit 24 for EXTI15_10/IRQ56). The assistant knows about this and will give the correct answer. See `docs/QUICKREF.md` and `docs/04-example-exti.html` for details.
