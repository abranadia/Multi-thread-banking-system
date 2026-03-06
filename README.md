# CS 3502 – Project 1
## Multi-Threaded Banking System

Student: Nadia Akpalu  
Course: CS 3502 – Systems Programming    
Semester: Spring 2026

---

## Project Overview

This project demonstrates important concepts in multithreaded programming using the POSIX threads (pthreads) library in C.

The project is divided into four phases:

1. Race Condition Demonstration
2. Mutex Synchronization
3. Deadlock Creation and Detection
4. Deadlock Prevention

Each phase demonstrates common concurrency problems and their solutions.

## File Structure

```
Multi-Threaded-Banking-System/
│
├── phase1.c
├── phase2.c
├── phase3.c
├── phase4.c
└── README.md
```

## Phase 1 – Race Condition Demonstration

Multiple threads perform deposits and withdrawals on shared accounts without synchronization.

Because there is no mutex protection, race conditions occur when threads read and write balances at the same time.

Result:  
The final balance may differ from the expected total.

---

## Phase 2 – Mutex Synchronization

Mutex locks are added to protect shared account data.

Before modifying an account balance, a thread must acquire the account's mutex lock.  
After the transaction is complete, the lock is released.

This prevents race conditions and ensures correct totals.

---

## Phase 3 – Deadlock Demonstration

Two threads attempt to transfer money between two accounts while locking resources in opposite order.

Thread A locks Account 0 then waits for Account 1.  
Thread B locks Account 1 then waits for Account 0.

This creates a circular wait condition resulting in a deadlock.

---

## Phase 4 – Deadlock Prevention

Deadlocks are prevented by enforcing a lock ordering strategy.

All threads must acquire account locks in ascending account ID order.

This prevents circular waiting and eliminates deadlocks.

---

## Compilation

Compile each program using GCC and pthreads.

```bash
gcc -Wall -Wextra -pthread phase1.c -o phase1
gcc -Wall -Wextra -pthread phase2.c -o phase2
gcc -Wall -Wextra -pthread phase3.c -o phase3
gcc -Wall -Wextra -pthread phase4.c -o phase4

```