# Interviews: why you build this by hand

> **Largely AI-generated (Claude), 2026-11-27.** The sample questions are **illustrative**: the kind of thing
> these teams probe, not leaked or confirmed questions. Facts with a link were checked on that date; the rest are
> motivation. Back to the [workbook index](README.md) · Study list: [FUNDAMENTALS.md](FUNDAMENTALS.md).

## The one-minute version

The interview room has no AI in it. You get a whiteboard or a plain editor, a person, and follow-up questions.
The follow-ups are what decide it: *why that barrier, what happens if this runs on another thread, what does
the compiler emit for that call, how would you measure it.* You can answer them only if you wrote the code and
broke it yourself.

If an AI writes a workbook task for you, you keep the feature and lose the answers to every follow-up question.
That is the trade, every time.

> [!question] Ask yourself before opening an AI chat
> Could I explain this out loud, with no laptop, to someone who will keep asking "why"? If not, this is exactly
> the part to do by hand.

## What has been said publicly about AI in hiring

| Company | What they said | Source |
|---|---|---|
| Anthropic | Asked applicants not to use AI assistants during the application. Later (2025) allowed Claude on take-home tests only when told to | [Fortune, July 2025](https://fortune.com/2025/07/21/billion-dollar-giant-anthropic-ai-ban-hiring-policy-change-job-seekers-interview-process/) |
| Google | Brought back at least one in-person interview round, because of candidates using AI in virtual interviews (Sundar Pichai, 2025) | [Entrepreneur](https://www.entrepreneur.com/business-news/google-mckinsey-reintroduce-in-person-interviews-due-to-ai/496041) |
| Hudson River Trading | Interviews test fundamentals "one layer down", such as how a compiler implements virtual classes. Some candidates cheat with LLMs early; later rounds expose it | [HRT Beat, 2025](https://hudsonrivertrading.com/hrtbeat/engineering-and-interviewing-at-hrt/) |
| Jane Street | Open-ended coding where they watch how you work through a problem; no maths puzzles in the software interview | [Preparing for a SWE interview](https://www.janestreet.com/preparing-for-a-software-engineering-interview/), [What a dev interview is like](https://blog.janestreet.com/what-a-jane-street-dev-interview-is-like/) |

## Where you are aiming (New York)

All of these have engineering in New York and care about how systems really work. Your own notes from
conversations go in the last column.

| Kind | Companies | What this workbook trains for them |
|---|---|---|
| AI lab | **Anthropic** (NYC) | Low-level C++ and understanding the system under the code: memory, threads, performance (your note: the NYC team asks for this) |
| Big tech | **Google** (NYC, including data/infrastructure teams) | Data structures under load, memory layout, concurrency, measuring before changing |
| HFT and quant trading | **Jane Street, Hudson River Trading, Citadel Securities, Jump Trading, Tower Research, Optiver, DRW, Two Sigma, D. E. Shaw, Virtu, IMC** | Latency, cache behaviour, lock-free code, and for quant roles: differential equations, probability and stochastic processes, which Swish already uses |
| GPU drivers and compute | **NVIDIA, AMD** (NYC roles) | Vulkan synchronisation, memory, command submission, what the driver does with your calls |
| Low-level databases and storage | **MongoDB** (HQ), **Bloomberg** (HQ), **Datadog** (HQ), **Cockroach Labs**, **Materialize**, **KX (kdb+)** | Ownership and lifetimes, allocators, buffer pools, concurrency control, C++ systems knowledge (your note: MongoDB asks for low-level C++ too) |

## The kind of question each one probes (illustrative)

Each workbook task has 2-3 of these next to the work. A sample of the style:

- **HFT (HRT, Jane Street, Jump, Tower):** "Your hot loop reads a struct of 12 floats per car. How many cache
  lines is that for 40 cars, and how would you lay it out instead?"
- **Quant (Two Sigma, D. E. Shaw, Citadel Securities):** "Your weather model is a mean-reverting random process.
  Write its update step. What happens to its variance as the time step goes to zero?"
- **GPU driver (NVIDIA, AMD):** "A compute shader writes a buffer and a vertex shader reads it. Name the source
  and destination stage and access masks. What breaks on a tile-based GPU if you get it wrong?"
- **Databases (MongoDB, Cockroach Labs, Materialize):** "You have eleven pools allocating the same kind of object.
  Design one allocator. What happens on exhaustion, and who frees?"
- **Systems C++ (Anthropic, Google, Bloomberg):** "This object owns a GPU handle. Show the move constructor. What
  happens if it is copied by accident, and how do you stop that at compile time?"

## How AI over-reliance shows up in an interview

| What you skipped | What happens in the room |
|---|---|
| Letting AI place the barriers | You cannot say why a stage mask is what it is, so you cannot debug a hazard live |
| Letting AI write the allocator | You do not know what happens on exhaustion or who owns the memory |
| Letting AI fix the validation errors | You never learned to read a validation message, which is the skill being tested |
| Letting AI derive the formula | You cannot redo the derivation on a whiteboard, and quant interviews are whiteboards |
| Pasting AI code you did not run | You did not see it fail, so you do not know its edges |

## How to use AI without losing the skill

Fine: asking it to **review** code you wrote, to explain a validation message **after** you tried, or to quiz you.
Not fine for this workbook: asking it to write the task. In this repository the AI is told to give you the
next hint and an interview nugget first, and the full answer only if you ask a second time.

## Tick as you go

- [ ] I can explain one Vulkan barrier from task 09 or 15 out loud, without notes
- [ ] I can draw the frame loop from task 08 (fences, semaphores, acquire, present) from memory
- [ ] I can write a move-only RAII wrapper on paper (tasks 11, 12, 25)
- [ ] I can write the update step of the weather process in task 24 and say what each term does
- [ ] I can say what each pass costs in milliseconds, from my own task 01 table

Notes (optional):

-
