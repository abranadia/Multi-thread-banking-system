#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#define NUM_ACCOUNTS 2
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;
    pthread_mutex_t lock;
} Account;

Account accounts[NUM_ACCOUNTS];

volatile int progress_counter = 0;

void init_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        pthread_mutex_init(&accounts[i].lock, NULL);
    }
}

typedef struct {
    int from;
    int to;
    double amount;
} TransferArgs;

void transfer_deadlock(int from_id, int to_id, double amount) {
    pthread_mutex_lock(&accounts[from_id].lock);
    printf("Thread %ld: Locked account %d\n", pthread_self(), from_id);

    usleep(100);

    printf("Thread %ld: Waiting for account %d\n", pthread_self(), to_id);
    pthread_mutex_lock(&accounts[to_id].lock); // DEADLOCK point :contentReference[oaicite:14]{index=14}

    accounts[from_id].balance -= amount;
    accounts[to_id].balance += amount;

    pthread_mutex_unlock(&accounts[to_id].lock);
    pthread_mutex_unlock(&accounts[from_id].lock);
}

void *transfer_thread(void *arg) {
    TransferArgs *t = (TransferArgs *)arg;
    progress_counter++; // started
    transfer_deadlock(t->from, t->to, t->amount);
    progress_counter++; // finished (won’t happen if deadlocked)
    return NULL;
}

int main() {
    printf("=== Phase 3: Deadlock Demo ===\n");
    init_accounts();

    TransferArgs a = {0, 1, 10.0};
    TransferArgs b = {1, 0, 10.0};

    pthread_t t1, t2;
    pthread_create(&t1, NULL, transfer_thread, &a);
    pthread_create(&t2, NULL, transfer_thread, &b);

    // Simple “no progress” detector: watch progress_counter for 5 seconds :contentReference[oaicite:15]{index=15}
    int last = progress_counter;
    time_t start = time(NULL);
    while (time(NULL) - start < 5) {
        sleep(1);
        if (progress_counter != last) last = progress_counter;
    }

    if (progress_counter < 4) {
        printf("\n*** Suspected DEADLOCK: threads made no completion progress for 5 seconds ***\n");
        printf("Tip: you should see each thread lock one account and wait forever on the other.\n");
    }

    // Don't join forever; program intentionally demonstrates deadlock.
    return 0;
}