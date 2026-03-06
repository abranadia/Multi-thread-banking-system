#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUM_ACCOUNTS 2
#define NUM_THREADS 4
#define TRANSACTIONS_PER_THREAD 100000
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;
    int transaction_count;
    pthread_mutex_t lock;
} Account;

Account accounts[NUM_ACCOUNTS];

/* Tracks what the final total SHOULD be after all random operations */
double expected_total;
pthread_mutex_t expected_total_lock;

void initialize_accounts(void) {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        accounts[i].transaction_count = 0;
        pthread_mutex_init(&accounts[i].lock, NULL);
    }

    expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;
    pthread_mutex_init(&expected_total_lock, NULL);
}

void cleanup_mutexes(void) {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_destroy(&accounts[i].lock);
    }
    pthread_mutex_destroy(&expected_total_lock);
}

void deposit_safe(int account_id, double amount) {
    /* Protect the account itself */
    pthread_mutex_lock(&accounts[account_id].lock);
    accounts[account_id].balance += amount;
    accounts[account_id].transaction_count++;
    pthread_mutex_unlock(&accounts[account_id].lock);

    /* Protect the shared expected total */
    pthread_mutex_lock(&expected_total_lock);
    expected_total += amount;
    pthread_mutex_unlock(&expected_total_lock);
}

void withdrawal_safe(int account_id, double amount) {
    /* Protect the account itself */
    pthread_mutex_lock(&accounts[account_id].lock);
    accounts[account_id].balance -= amount;
    accounts[account_id].transaction_count++;
    pthread_mutex_unlock(&accounts[account_id].lock);

    /* Protect the shared expected total */
    pthread_mutex_lock(&expected_total_lock);
    expected_total -= amount;
    pthread_mutex_unlock(&expected_total_lock);
}

void *teller_thread(void *arg) {
    int teller_id = *(int *)arg;
    (void)teller_id;

    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)pthread_self();

    for (int i = 0; i < TRANSACTIONS_PER_THREAD; i++) {
        int account_idx = rand_r(&seed) % NUM_ACCOUNTS;
        double amount = (double)((rand_r(&seed) % 100) + 1);
        int operation = rand_r(&seed) % 2; /* 0 = withdrawal, 1 = deposit */

        if (operation == 1) {
            deposit_safe(account_idx, amount);
        } else {
            withdrawal_safe(account_idx, amount);
        }
    }

    return NULL;
}

double elapsed_seconds(struct timespec start, struct timespec end) {
    return (double)(end.tv_sec - start.tv_sec) +
           (double)(end.tv_nsec - start.tv_nsec) / 1e9;
}

int main(void) {
    printf("=== Phase 2: Mutex Protection ===\n\n");

    initialize_accounts();

    double expected_total = NUM_ACCOUNTS * INITIAL_BALANCE;

    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];

    struct timespec start_time, end_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i;
        int rc = pthread_create(&threads[i], NULL, teller_thread, &thread_ids[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create failed for thread %d\n", i);
            cleanup_mutexes();
            return 1;
        }
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end_time);

    printf("=== Final Results ===\n");
    double actual_total = 0.0;

    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f (%d transactions)\n",
               i,
               accounts[i].balance,
               accounts[i].transaction_count);
        actual_total += accounts[i].balance;
    }

    printf("\nExpected total: $%.2f\n", expected_total);
    printf("Actual total:   $%.2f\n", actual_total);
    printf("Difference:     $%.2f\n", actual_total - expected_total);
    printf("Time: %.4f seconds\n", elapsed_seconds(start_time, end_time));

    if (actual_total == expected_total) {
        printf("Synchronization successful: final balances are correct.\n");
    } else {
        printf("ERROR: final balances do not match expected total.\n");
    }

    cleanup_mutexes();
    return 0;
}