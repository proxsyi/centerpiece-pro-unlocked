# Findings, round 2: the RTOS kernel is Zephyr (not FreeRTOS), plus 20 new tool-flagged matches

Firmware `0.6.2-362dfdd`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Static analysis only; no device access, no network, no VCS.
Tooling: `report/tools_v2/` (extends `report/tools_v1/`; the v1 scorer, token format, and HIGH rule are reused unchanged).

**Status:** the five items in "Manually verified" were checked by reading the raw Thumb disassembly against the Zephyr source.
Everything in the generated table below that section is machine-generated and NOT human-verified.

## Headline

Round 1's open question was which RTOS kernel the firmware carries. Compiling Zephyr's kernel and Cortex-M arch code for Cortex-M33 (see SUMMARY_ROUND2.md for how)
and re-scoring produced a clear answer: **the firmware's kernel is Zephyr.** FreeRTOS and ThreadX do not fit; Zephyr fits at the instruction level in the
context-switch handler, the SVC handler, the interrupt init, and the message-queue put path.

This contradicts `firmware_src/FREERTOS-QUEUE-MATCH.md` ("FreeRTOS-shaped, not Zephyr-shaped"). That note matched the ring-buffer idiom, the BASEPRI critical section,
and the full-queue return code against `xQueueGenericSend`, and was compared only against FreeRTOS. Each of those three observations is also exactly what Zephyr's
`k_msgq_put` does (details below), so the note's evidence does not discriminate between the two.
(`docs/KNOWN-UNKNOWNS.md` named in the task brief is not in this sandbox; only `firmware_src/FREERTOS-QUEUE-MATCH.md` was available to read.)

## Manually verified

### `0x13dc4` (172 bytes) = `z_impl_k_msgq_put` (`refs/zephyr/kernel/msg_q.c`)

The tool ranks this `CAND`, top-1 `put_msg_in_queue` (Dice 0.58). That is the static helper that `z_impl_k_msgq_put` inlines at `-O2`, so it is the same code.
Reading the disassembly against `struct k_msgq` and `put_msg_in_queue`:

| Firmware | Zephyr |
|---|---|
| `mrs r7,BASEPRI` / `msr BASEPRI_MAX,#32` / `isb` | `arch_irq_lock()` (`k_spin_lock` on a uniprocessor build); 32 = `_EXC_IRQ_DEFAULT_PRIO` with 3 priority bits |
| `add r8,r0,#8` | `&msgq->lock`: an 8-byte `wait_q` followed by a zero-size `k_spinlock` |
| `[r0+0x20] < [r0+0xc]` | `used_msgs < max_msgs` |
| `[r4+8]`, `[r4+0x10]`, `[r4+0x14]`, `[r4+0x1c]` | `msg_size`, `buffer_start`, `buffer_end`, `write_ptr`, i.e. the `k_msgq` field order at offsets `+8..+0x20` |
| `write_ptr += msg_size; if (== buffer_end) write_ptr = buffer_start; used_msgs++` | identical |
| `bl 0x1d714` then copy to `[thread+0x14]`, `str 0,[thread+0x8c]`, `bl 0x1d64a`, `bl 0x14678` | `z_unpend_first_thread`, `memcpy(thread->base.swap_data,...)`, `arch_thread_return_value_set(t,0)`, `z_ready_thread`, `z_reschedule` (callee identities inferred from argument shapes; not tool-verified) |
| full + no-wait: `mvn r0,#34` (= -35, `0xffffffdd`) | `return -ENOMSG;` (-35). FreeRTOS would return `errQUEUE_FULL` (0) |
| full + wait: `str r6,[_current+0x14]`, `bl 0x145b0(&lock, key, &wait_q, timeout)` | `_current->base.swap_data = (void *)data; z_pend_curr(&msgq->lock, key, &msgq->wait_q, timeout)` |
| `bl 0x1dbc6` with `r0 = msgq+0x24`, `r1 = #16` | `z_handle_obj_poll_events(&msgq->poll_events, K_POLL_STATE_MSGQ_DATA_AVAILABLE)` (`BIT(4)` = 16; `poll_events` follows `used_msgs`) |

FreeRTOS's `Queue_t` keeps `uxMessagesWaiting/uxLength/uxItemSize` at `+0x38..+0x40` and has no poll-event hook, so the field layout alone rules it out.

### `0xbf44` (140 bytes) = `z_arm_pendsv` (`arch/arm/core/cortex_m/swap_helper.S`), tool `HIGH` (Dice 0.60, evidence 17, margin 0.22)

Instruction sequence matches Zephyr's classic PendSV: store `EXC_RETURN` (`lr`) into the outgoing thread, `stmia thread+0x30, {r4-r11, psp}`, lazy-FPU `vstmia s16-s31`
when `EXC_RETURN` bit 4 is clear, `msr BASEPRI_MAX,#32; isb`, `_kernel.cpus[0].current = _kernel.ready_q.cache`, write `0x8000000` (`SCB_ICSR_PENDSVCLR_Msk`) to ICSR,
TLS pointer swap, restore and zero the saved BASEPRI, `vmsr fpscr` or `vldmia`, `bic CONTROL,#4` (clear FPCA), `ldmia` callee-saved, `msr PSP`, `bx lr`.
Score for this function: Zephyr `z_arm_pendsv` 0.60; next best symbol anywhere in the reference set 0.38; FreeRTOS `PendSV_Handler` 0.31; no ThreadX symbol reached the
0.45 pre-filter. The moderate Dice reflects struct-offset differences (firmware `thread.arch` at `+0x88`, `ready_q.cache` at `+0x18`) from my guessed Kconfig, not a structural mismatch.
This also resolves why the handler "calls CMSIS-style named functions instead of inlining raw `mrs`/`msr`" in earlier notes: that comparison was against the wrong kernel.

### `0xbfdc` (32 bytes) = `z_arm_svc` (`svc.S`), tool `HIGH` (Dice 0.97)

Same instruction sequence as the reference, including Zephyr's dead `beq.n +0` and the `[stacked_pc-2]` SVC-number fetch. One difference: the firmware passes two arguments
to `z_do_kernel_oops` (`0x1800c`); the reference (Zephyr 4.5.99-dev per `refs/zephyr/VERSION`) passes three (extra `mov r2, lr`).
So the firmware is built from an **older Zephyr than the reference tree**; the exact version is not determined by this work.

### `0xbe74` (20 bytes) = `z_arm_interrupt_init` (`irq_init.c`), tool `HIGH` (Dice 0.97)

Loop over `CONFIG_NUM_IRQS` = 60 (`cmp #0x3c`) writing priority 32 to the NVIC priority registers (`0xe000e100 + 0x300`), `NVIC_SetPriority` inlined. Matches the source exactly.

### `0x1d5fa` (80 bytes) = `add_to_waitq_locked` (`sched.c`), tool `HIGH` (Dice 0.92, evidence 0)

`unready_thread`, `base.thread_state |= 2` (`_THREAD_PENDING`, byte at `+13`), `pended_on = wait_q` (`+8`), then a priority-ordered `sys_dlist` insert (signed byte priority at `+14`) from the inlined `z_priq_simple_add`.
Evidence score is 0 because the function has no rare constants; the structural match is what carries it.

## Confidence on the rest

The remaining 15 new rows are tool `HIGH` only. All 20 new `HIGH` are Zephyr kernel/arch symbols at consistent address ranges (`0xbe74-0xc09c`, `0x13bec-0x14dcc`, `0x1d584-0x1db3a`),
which is mutually corroborating, but short or borderline-Dice rows (e.g. `0x14d70` Dice 0.55, `0x13f28` 0.52, `0x13c48` 0.53) should be treated as "probably", not confirmed.
Several of the same functions' neighbours remain `CAND` with misleading top-1 names (e.g. `0x1d714` is ranked `z_handle_obj_poll_events` but its call site in `0x13dc4` (argument shapes) suggests `z_unpend_first_thread`).
Do not rename from `CAND` rows.

## New HIGH matches introduced by the Zephyr / ThreadX / extra-mcux references: 20

Rule and thresholds are round 1's, unchanged. Not human-verified unless marked in the manual-verification section.

| Address | Size | Upstream symbol | Source | Dice | Evidence | Margin |
|---|---|---|---|---|---|---|
| `0xbe74` | 20 | `z_arm_interrupt_init` | `refs/zephyr/arch/arm/core/cortex_m/irq_init.c`:26 | 0.97 | 12 | 0.43 |
| `0xbf44` | 140 | `z_arm_pendsv` | `refs/zephyr/arch/arm/core/cortex_m/swap_helper.S` | 0.60 | 17 | 0.22 |
| `0xbfdc` | 32 | `z_arm_svc` | `refs/zephyr/arch/arm/core/cortex_m/svc.S` | 0.97 | 2 | 0.20 |
| `0xc09c` | 60 | `arch_new_thread` | `refs/zephyr/arch/arm/core/cortex_m/thread.c`:90 | 0.85 | 40 | 0.39 |
| `0x13bec` | 88 | `k_mem_slab_alloc` | `refs/zephyr/kernel/mem_slab.c`:218 | 0.93 | 6 | 0.36 |
| `0x13c48` | 126 | `z_setup_new_thread` | `refs/zephyr/kernel/thread.c`:869 | 0.53 | 15 | 0.12 |
| `0x13ccc` | 84 | `z_impl_k_thread_create` | `refs/zephyr/kernel/thread.c`:1054 | 0.86 | 2 | 0.36 |
| `0x13e74` | 176 | `z_impl_k_msgq_get` | `refs/zephyr/kernel/msg_q.c`:326 | 0.63 | 31 | 0.13 |
| `0x13f28` | 236 | `z_impl_k_mutex_lock` | `refs/zephyr/kernel/mutex.c`:202 | 0.52 | 11 | 0.13 |
| `0x140e4` | 74 | `z_impl_k_sem_take` | `refs/zephyr/kernel/sem.c`:149 | 0.87 | 0 | 0.30 |
| `0x14134` | 174 | `submit_to_queue_locked` | `refs/zephyr/kernel/work.c`:320 | 0.64 | 29 | 0.27 |
| `0x141f4` | 112 | `k_work_queue_start` | `refs/zephyr/kernel/work.c`:844 | 0.76 | 11 | 0.24 |
| `0x143d8` | 54 | `z_sched_lock_reschedule` | `refs/zephyr/kernel/sched.c`:247 | 0.69 | 10 | 0.12 |
| `0x14d70` | 88 | `z_impl_k_timer_start` | `refs/zephyr/kernel/timer.c`:297 | 0.55 | 12 | 0.12 |
| `0x14dcc` | 170 | `z_impl_k_poll` | `refs/zephyr/kernel/poll.c`:309 | 0.84 | 22 | 0.43 |
| `0x1d584` | 24 | `k_work_init_delayable` | `refs/zephyr/kernel/work.c`:1028 | 0.90 | 7 | 0.18 |
| `0x1d5fa` | 80 | `add_to_waitq_locked` | `refs/zephyr/kernel/sched.c`:263 | 0.92 | 0 | 0.29 |
| `0x1d98c` | 94 | `clear_event_registrations` | `refs/zephyr/kernel/poll.c`:238 | 0.76 | 25 | 0.28 |
| `0x1da4c` | 222 | `register_events` | `refs/zephyr/kernel/poll.c`:255 | 0.64 | 23 | 0.26 |
| `0x1db3a` | 140 | `signal_poll_event` | `refs/zephyr/kernel/poll.c`:470 | 0.82 | 16 | 0.45 |

### Evidence excerpts

`=` identical token, `?` substitution, `<` firmware-only, `>` reference-only. Registers are not compared.

#### `0xbe74` -> `z_arm_interrupt_init` (Dice 0.97, 5 constant anchors, ref opt O2)

```
   ...
= mov #0                     | mov #0
< mov #32                    | 
>                            | mov
= ldr =0xe000e100            | ldr =0xe000e100
= add                        | add
= add #1                     | add #1
= cmp #60                    | cmp #60
= strb #768                  | strb #768
= bne                        | bne
```

#### `0xbf44` -> `z_arm_pendsv` (Dice 0.60, 9 constant anchors, ref opt O1)

```
   ...
= ldr =ADDR                  | ldr =ADDR
= ldr #8                     | ldr #8
< strb #209                  | 
>                            | strb #185
= mov #48                    | mov #48
= add                        | add
   ...
< isb                        | 
= ldr =0xe000ed04            | ldr =0xe000ed04
= ldr =0x8000000             | ldr =0x8000000
< ldr #24                    | 
>                            | ldr #20
= str #8                     | str #8
= str #0                     | str #0
```

#### `0xbfdc` -> `z_arm_svc` (Dice 0.97, 4 constant anchors, ref opt O1)

```
   ...
= tst #4                     | tst #4
= it                         | it
   ...
= mrs                        | mrs
= ldr #24                    | ldr #24
= ldrb #-2                   | ldrb #-2
= cmp #2                     | cmp #2
= beq                        | beq
```

#### `0xc09c` -> `arch_new_thread` (Dice 0.85, 12 constant anchors, ref opt Os)

```
   ...
>                            | str #184
= str #-32                   | str #-32
= ldr                        | ldr
= ldr =ADDR                  | ldr =ADDR
= str #-28                   | str #-28
= ldr                        | ldr
= bic #1                     | bic #1
= str #-24                   | str #-24
= ldr                        | ldr
= str #-8                    | str #-8
= str #-20                   | str #-20
```

#### `0x13bec` -> `k_mem_slab_alloc` (Dice 0.93, 14 constant anchors, ref opt Os)

```
   ...
< isb                        | 
= ldr #12                    | ldr #12
= cbz                        | cbz
= str #0                     | str #0
= ldr #0                     | ldr #0
= str #12                    | str #12
= ldr #24                    | ldr #24
= add #1                     | add #1
= str #24                    | str #24
```

#### `0x13c48` -> `z_setup_new_thread` (Dice 0.53, 8 constant anchors, ref opt Os)

```
   ...
>                            | ldr
= add #88                    | add #88
>                            | strh #12
>                            | mov #4
= strd #88                   | strd #88
< ldr                        | 
= mov #0                     | mov #0
< strb #12                   | 
   ...
>                            | ldr
= strd #24                   | strd #24
>                            | strd #32
>                            | strd #160
= str #8                     | str #8
>                            | strb #14
= strb #15                   | strb #15
< mov                        | 
```

#### `0x13ccc` -> `z_impl_k_thread_create` (Dice 0.86, 2 constant anchors, ref opt Os)

```
   ...
= push                       | push
= mov #0                     | mov #0
= sub                        | sub
   ...
< ldr =ADDR                  | 
= add #24                    | add #24
>                            | ldr =ADDR
```

#### `0x13e74` -> `z_impl_k_msgq_get` (Dice 0.63, 18 constant anchors, ref opt Os)

```
   ...
< isb                        | 
= ldr #32                    | ldr #32
= cmp #0                     | cmp #0
= beq                        | beq
= ldr #8                     | ldr #8
= ldr #24                    | ldr #24
< bl                         | 
   ...
< add                        | 
= ldr #20                    | ldr #20
< str #24                    | 
   ...
= it                         | it
= ldr #16                    | ldr #16
< str #24                    | 
```

#### `0x13f28` -> `z_impl_k_mutex_lock` (Dice 0.52, 13 constant anchors, ref opt Os)

```
   ...
>                            | ldr =?
= ldr #12                    | ldr #12
< ldr =ADDR                  | 
< cbz                        | 
= ldr #8                     | ldr #8
>                            | cbz
= ldr #8                     | ldr #8
= cmp                        | cmp
   ...
< isb                        | 
= mvn #15                    | mvn #15
< add                        | 
   ...
>                            | b
= add #1                     | add #1
< str #12                    | 
   ...
>                            | bne
= ldr #8                     | ldr #8
>                            | ldr #160
```

#### `0x140e4` -> `z_impl_k_sem_take` (Dice 0.87, 5 constant anchors, ref opt Os)

```
   ...
< isb                        | 
= ldr #8                     | ldr #8
= cbz                        | cbz
= sub #1                     | sub #1
= str #8                     | str #8
= msr                        | msr
   ...
< isb                        | 
= mvn #15                    | mvn #15
= b                          | b
   ...
= mov                        | mov
= ldr =ADDR                  | ldr =ADDR
= bl                         | bl
```

#### `0x14134` -> `submit_to_queue_locked` (Dice 0.64, 25 constant anchors, ref opt Os)

```
   ...
= push                       | push
= ldr #12                    | ldr #12
= mov                        | mov
= lsl #30                    | lsl #30
= mov                        | mov
   ...
= bmi                        | bmi
= lsl #29                    | lsl #29
= bmi                        | bmi
= ldr #0                     | ldr #0
= cbnz                       | cbnz
= ldr #8                     | ldr #8
= str #0                     | str #0
< ldr #12                    | 
```

#### `0x141f4` -> `k_work_queue_start` (Dice 0.76, 11 constant anchors, ref opt Os)

```
   ...
= mov                        | mov
= mov #0                     | mov #0
= sub                        | sub
   ...
= cbz                        | cbz
= ldrb #4                    | ldrb #4
= cmp #0                     | cmp #0
= ldr =0x101                 | ldr =0x101
= it                         | it
= mov #1                     | mov #1
< str #240                   | 
>                            | str #220
= mov #0                     | mov #0
= ldr =0xffffffff            | ldr =0xffffffff
```

#### `0x143d8` -> `z_sched_lock_reschedule` (Dice 0.69, 6 constant anchors, ref opt Os)

```
   ...
= push                       | push
= ldr =ADDR                  | ldr =ADDR
= mov                        | mov
   ...
= cbnz                       | cbnz
= ldr #12                    | ldr #12
= ldr #8                     | ldr #8
< cbnz                       | 
   ...
>                            | ldrb #16
= lsl #27                    | lsl #27
= bne                        | bne
   ...
< cbnz                       | 
= ldrh #14                   | ldrh #14
= cmp #127                   | cmp #127
= bhi                        | bhi
```

#### `0x14d70` -> `z_impl_k_timer_start` (Dice 0.55, 6 constant anchors, ref opt Os)

```
   ...
= cmp #4294967295            | cmp #4294967295
= it                         | it
= cmp #4294967295            | cmp #4294967295
< stmdb                      | 
   ...
>                            | mrs
= mov #0                     | mov #0
< sub #1                     | 
   ...
>                            | ldr =0x80000000
= strd #40                   | strd #40
= str #48                    | str #48
= mov                        | mov
   ...
< ldmia                      | 
= ldr =ADDR                  | ldr =ADDR
< b                          | 
```

#### `0x14dcc` -> `z_impl_k_poll` (Dice 0.84, 9 constant anchors, ref opt Os)

```
   ...
= mov                        | mov
= ldr #8                     | ldr #8
= mov #1                     | mov #1
= strb #96                   | strb #96
= strb #97                   | strb #97
= orr                        | orr
= it                         | it
= mov #1                     | mov #1
= mov #0                     | mov #0
= add #96                    | add #96
```

#### `0x1d584` -> `k_work_init_delayable` (Dice 0.90, 5 constant anchors, ref opt O2)

```
   ...
< push                       | 
= mov #48                    | mov #48
>                            | push
= mov                        | mov
= mov #0                     | mov #0
< mov                        | 
= bl                         | bl
= ldr =0x100                 | ldr =0x100
= str #4                     | str #4
= str #12                    | str #12
= ret                        | ret
```

#### `0x1d5fa` -> `add_to_waitq_locked` (Dice 0.92, 14 constant anchors, ref opt Os)

```
   ...
>                            | ldrb #16
= orr #2                     | orr #2
< strb #13                   | 
   ...
= cbz                        | cbz
= str #8                     | str #8
= ldr #0                     | ldr #0
= cmp                        | cmp
= bne                        | bne
= ldr #4                     | ldr #4
= strd                       | strd
= str #0                     | str #0
= str #4                     | str #4
= b                          | b
```

#### `0x1d98c` -> `clear_event_registrations` (Dice 0.76, 10 constant anchors, ref opt Os)

```
   ...
= mov #20                    | mov #20
= push                       | push
= mov #0                     | mov #0
< ldr =0x116                 | 
   ...
< ldrb #-7                   | 
= sub #20                    | sub #20
< and #63                    | 
< cmp #8                     | 
= str #-12                   | str #-12
>                            | ldrb #13
   ...
= lsr                        | lsr
= lsl #31                    | lsl #31
= bpl                        | bpl
= ldr #-20                   | ldr #-20
= cbz                        | cbz
```

#### `0x1da4c` -> `register_events` (Dice 0.64, 27 constant anchors, ref opt Os)

```
   ...
= stmdb                      | stmdb
= mov #0                     | mov #0
= mov                        | mov
   ...
< isb                        | 
= ldrb #13                   | ldrb #13
= and #63                    | and #63
>                            | cmp #8
   ...
>                            | cbz
= sub #1                     | sub #1
= cmp #7                     | cmp #7
= bhi                        | bhi
   ...
>                            | bne
= ldrb #0                    | ldrb #0
< cbz                        | 
```

#### `0x1db3a` -> `signal_poll_event` (Dice 0.82, 21 constant anchors, ref opt Os)

```
   ...
= stmdb                      | stmdb
= ldr #8                     | ldr #8
= mov                        | mov
   ...
= cbz                        | cbz
= ldrb #1                    | ldrb #1
= cmp #1                     | cmp #1
= bne                        | bne
   ...
>                            | ldrb #-80
= lsl #30                    | lsl #30
= bpl                        | bpl
= sub #96                    | sub #96
= mov                        | mov
= bl                         | bl
= cmp #8                     | cmp #8
= it                         | it
```


## Round 1's "weak-hit cluster in 0x0a00-0x16000": re-assessed

Round 1 reported roughly 30 LOW-confidence FreeRTOS hits concentrated in `0x0a00-0x16000`. Fraction of firmware functions (>= 10 tokens) whose best Dice against a library is >= 0.55, inside vs outside that range:

| Library | in-region fns >=0.55 | in-region mean best Dice | outside fns >=0.55 | outside mean best Dice |
|---|---|---|---|---|
| freertos-kernel | 59/418 (14%) | 0.42 | 69/348 (20%) | 0.43 |
| zephyr | 77/418 (18%) | 0.43 | 77/348 (22%) | 0.44 |
| threadx | 13/418 (3%) | 0.34 | 19/348 (5%) | 0.32 |
| littlefs | 58/418 (14%) | 0.39 | 69/348 (20%) | 0.44 |
| mcux-sdk | 56/418 (13%) | 0.44 | 37/348 (11%) | 0.42 |

Reading: the FreeRTOS hit rate is not elevated inside the range (14% inside vs 20% outside), and the same is true of littlefs; weak hits on short functions occur everywhere, so the
"cluster" was not evidence of FreeRTOS by itself. The real RTOS signal is Zephyr-specific and shows up as `HIGH` matches, not as a regional density. ThreadX is essentially absent (1% both ways).
Per-function detail for the range (best FreeRTOS / Zephyr / ThreadX symbol and Dice for every function) is in `report/CANDIDATES_ROUND2.md`.

## Calibration (unchanged rule, larger reference set)

| Check | Round 1 refs (490 symbols) | Round 1 + round 2 refs (1032 symbols) |
|---|---|---|
| Known matches (18 hand-verified): correct and `HIGH` | 13 / 18 | 13 / 18 |
| Wrong-symbol `HIGH` on those 18 | 0 | 0 |
| `HIGH` on 18 known-different project functions | 0 | 0 |
| Cross-optimisation self-test: `HIGH` that name the wrong symbol | 3 of 257 `HIGH` | 4 of 495 `HIGH` |
| `HIGH` on the firmware | 78 | 98 |

Adding 542 symbols (Zephyr 260, ThreadX 247, mcux 35) did not change any round 1 `HIGH` assignment (0 top-1 changes) and added 20 `HIGH`, all Zephyr.
As in round 1, no parameter setting reaches zero false positives on the self-test; the thresholds are round 1's tuned values, not re-tuned.

## Limits

- **Zephyr was built against hand-written stand-ins for build-generated headers** (`autoconf.h`, devicetree, syscall stubs, kobject enum, offsets, CMSIS-Core shim). My Kconfig guess differs from the firmware's
  (observed: `thread.arch` at `+0x88` in firmware vs `+0xb0` in my build; `ready_q.cache` at `+0x18` vs `+0x14`). Offsets are kept as constants by the tokenizer, so this lowers Dice (and evidence) on
  struct-heavy functions. Recall is therefore understated; precision should be unaffected.
- The reference tree is Zephyr `4.5.99` (development); the firmware is older (see `0xbfdc`). Functions that changed between versions will score lower or not match.
- Five Zephyr units did not compile (`system_work_q.c`, `thread_abort.c`, `fault.c`, `scb.c`, `prep_c.c`: missing Kconfig/CMSIS definitions) and `priority_queues.c` was not attempted (needs the scalable-scheduler config).
  Functions from those files cannot be matched.
- Not verified by hand: 15 of the 20 new `HIGH` rows, and every `CAND`.
