#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define NUM_ACCOUNTS 2
#define NUM_THREADS 4
#define TRANSACTIONS_PER_THREAD 10
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;
    int transaction_count;
} Account;

Account accounts[NUM_ACCOUNTS];

// GIVEN unsafe deposit
void deposit_unsafe(int account_id, double amount) {
    double current_balance = accounts[account_id].balance;
    usleep(1);
    double new_balance = current_balance + amount;
    accounts[account_id].balance = new_balance;
    accounts[account_id].transaction_count++;
}

// TODO 1: unsafe withdrawal
void withdrawal_unsafe(int account_id, double amount) {
    double current_balance = accounts[account_id].balance;
    usleep(1);
    double new_balance = current_balance - amount;
    accounts[account_id].balance = new_balance;
    accounts[account_id].transaction_count++;
}

void *teller_thread(void *arg) {
    int teller_id = *(int *)arg;

    // TODO 2a: thread-safe seed (rand_r)
    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)pthread_self();

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        // TODO 2b: account
        int account_idx = (int)(rand_r(&seed) % NUM_ACCOUNTS);

        // TODO 2c: amount 1-100
        double amount = (double)((rand_r(&seed) % 100) + 1);

        // TODO 2d: op 0/1
        int operation = (int)(rand_r(&seed) % 2);

        // TODO 2e: call appropriate
        if (operation == 1) {
            deposit_unsafe(account_idx, amount);
            printf("Teller %d: Deposited $%.2f to Account %d\n",
                   teller_id, amount, account_idx);
        } else {
            withdrawal_unsafe(account_idx, amount);
            printf("Teller %d: Withdrew   $%.2f from Account %d\n",
                   teller_id, amount, account_idx);
        }
    }
    return NULL;
}

int main() {
    printf("=== Phase 1: Race Conditions Demo ===\n\n"); // :contentReference[oaicite:5]{index=5}

    // TODO 3a: init
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;
    }

    printf("Initial State:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }

    // TODO 3b: expected total stays constant (sum of initial balances)
    double expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;
    printf("\nExpected total: $%.2f\n\n", expected_total); // :contentReference[oaicite:6]{index=6}

    // TODO 3c
    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    // TODO 3d create threads (don’t pass &i) :contentReference[oaicite:7]{index=7}
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        int rc = pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create failed (%d)\n", rc);
            exit(1);
        }
    }

    // TODO 3e join :contentReference[oaicite:8]{index=8}
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    // Results :contentReference[oaicite:9]{index=9}
    printf("\n=== Final Results ===\n");
    double actual_total = 0.0;
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f (%d transactions)\n",
               i, accounts[i].balance, accounts[i].transaction_count);
        actual_total += accounts[i].balance;
    }

    printf("\nExpected total: $%.2f\n", expected_total);
    printf("Actual total:   $%.2f\n", actual_total);
    printf("Difference:     $%.2f\n", actual_total - expected_total);

    // TODO 3g detect
    if (actual_total != expected_total) {
        printf("\nRACE CONDITION DETECTED! Run it multiple times to see different totals.\n");
    } else {
        printf("\n(You may need to run again; races can sometimes “look” correct by chance.)\n");
    }

    return 0;
}