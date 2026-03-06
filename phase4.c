#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define NUM_ACCOUNTS 2
#define INITIAL_BALANCE 1000.0

typedef struct {
    int account_id;
    double balance;
    pthread_mutex_t lock;
} Account;

Account accounts[NUM_ACCOUNTS];

void init_accounts() {
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        accounts[i].account_id = i;
        accounts[i].balance = INITIAL_BALANCE;
        pthread_mutex_init(&accounts[i].lock, NULL);
    }
}

// Deadlock-free transfer using lock ordering
int safe_transfer_ordered(int from, int to, double amount) {
    if (from == to) return 0;

    int first = (from < to) ? from : to;
    int second = (from < to) ? to : from;

    pthread_mutex_lock(&accounts[first].lock);
    pthread_mutex_lock(&accounts[second].lock);

    // critical section: do transfer in requested direction
    if (accounts[from].balance < amount) {
        pthread_mutex_unlock(&accounts[second].lock);
        pthread_mutex_unlock(&accounts[first].lock);
        return -1; // insufficient funds
    }

    accounts[from].balance -= amount;
    accounts[to].balance += amount;

    pthread_mutex_unlock(&accounts[second].lock);
    pthread_mutex_unlock(&accounts[first].lock);
    return 0;
}

typedef struct {
    int from;
    int to;
    double amount;
} TransferArgs;

void *transfer_thread(void *arg) {
    TransferArgs *t = (TransferArgs *)arg;
    int rc = safe_transfer_ordered(t->from, t->to, t->amount);
    printf("Thread %ld: transfer(%d -> %d, $%.2f) rc=%d\n",
           pthread_self(), t->from, t->to, t->amount, rc);
    return NULL;
}

int main() {
    printf("=== Phase 4: Deadlock Resolution (Lock Ordering) ===\n");
    init_accounts();

    TransferArgs a = {0, 1, 10.0};
    TransferArgs b = {1, 0, 10.0};

    pthread_t t1, t2;
    pthread_create(&t1, NULL, transfer_thread, &a);
    pthread_create(&t2, NULL, transfer_thread, &b);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Final balances:\n");
    for (int i = 0; i < NUM_ACCOUNTS; i++) {
        printf("  Account %d: $%.2f\n", i, accounts[i].balance);
    }
    return 0;
}