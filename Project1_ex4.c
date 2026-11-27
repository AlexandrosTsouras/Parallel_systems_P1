#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>
#include <unistd.h>
// #include <threads.h>

long thread_count;
pthread_mutex_t coarse_mutex=PTHREAD_MUTEX_INITIALIZER;
pthread_rwlock_t coarse_rwlock=PTHREAD_RWLOCK_INITIALIZER;
pthread_mutex_t* fine_mutex;  //=PTHREAD_MUTEX_INITIALIZER;
pthread_rwlock_t* fine_rwlock;    //=PTHREAD_RWLOCK_INITIALIZER;


int* account_balance;
typedef enum  {
    TRANSFER,
    REMAINDER
} TRANSACTION;

typedef struct {
    long rank;
    // TRANSACTION transaction_type;
    int n;
    int transactions;
    int remainders;
} inputs;


//ig coarse locks the whole thing while fine only the accoutns used(???)
// therefore we need one lock (of each type) for the coarse and
// n locks, one for each element/account
// #ifdef _WIN32
// static int rand_r(unsigned int* seed) {
//     *seed = *seed * 1103517643u + 12345u;
//     return (int)((*seed >> 16) & 0x7fff);
// }
// #endif  //remember to delete this when I use ubuntu
void* transfer_mutex_coarse(void* arguments) {
    // printf("In Mutex Coarse\n");
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    int n = v.n;
    int transactions = v.transactions;
    int remainders = v.remainders;

    // printf("Transaction type: %d\n", transaction_type);
    // srand(time(NULL));
    unsigned int seed=rank*rand();
    int balance_read_sum = 0;
    TRANSACTION transaction_type;
    for (int transaction=0; transaction<transactions; transaction++) {
        if (rand_r(&seed)%(transactions-transaction)<remainders) {
            remainders--;       
            transaction_type=REMAINDER;
        }
        else {
            transaction_type=TRANSFER;
        }
        
        if (transaction_type==TRANSFER) {
            // printf("Transfering money from thread %d\n", rank);
            // get two random accounts
            // rand()
            int account_1 = rand_r(&seed)%n;     //assume this works
            int account_2 = rand_r(&seed)%n;
            while (account_1==account_2) {account_2=rand_r(&seed)%n;}
            // printf("Account1: %d | Account2: %d from thread %d\n", account_1, account_2, rank);
            pthread_mutex_lock(&coarse_mutex);
            int amount_to_transfer = (account_balance[account_1]==0) ? 0:rand_r(&seed)%account_balance[account_1];
            account_balance[account_2]+=amount_to_transfer;
            account_balance[account_1]-=amount_to_transfer;
            pthread_mutex_unlock(&coarse_mutex);
            
        }
        else {
            // printf("Reading balance from thread %d\n", rank);
            int account = rand_r(&seed)%n;
            pthread_mutex_lock(&coarse_mutex);    
            balance_read_sum+=account_balance[account];
            // random action
            // usleep(90);
            // sleep(90);
            pthread_mutex_unlock(&coarse_mutex);
        }
    }

    return NULL;
}

void* transfer_mutex_fine(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    // TRANSACTION transaction_type = v.transaction_type;
    int n = v.n;
    int balance_read_sum = 0;
    unsigned int seed = rank*rand();
    int transactions = v.transactions;
    int remainders = v.remainders;
    TRANSACTION transaction_type;
    for (int transaction=0; transaction<transactions; transaction++) {
        if (rand_r(&seed)%(transactions-transaction)<remainders) {
            remainders--;       
            transaction_type=REMAINDER;
        }
        else {
            transaction_type=TRANSFER;
        }
        if (transaction_type==TRANSFER) {
                // get two random accounts
            int account_1 = rand_r(&seed)%n;
            int account_2 = rand_r(&seed)%n;
            while (account_1==account_2) {account_2=rand_r(&seed)%n;}
            // lowkey edge case but if threads want x->y and y->x at the same exact time they just
            // wait on each other forever
            // just swap them if acc1>acc2
            // goes acc1 -> acc2
            bool swapped = false;    
            if (account_1>account_2) {
                swapped=true; 
                int temp=account_1;
                account_1=account_2;
                account_2=temp;
            }
            pthread_mutex_lock(&fine_mutex[account_1]);
            pthread_mutex_lock(&fine_mutex[account_2]);
            int acc = (swapped) ? account_2:account_1;
            int amount_to_transfer =(account_balance[acc]<=0) ? 0:rand_r(&seed)%account_balance[acc];
            account_balance[account_2]+=(!swapped) ? amount_to_transfer:(-amount_to_transfer);
            account_balance[account_1]+=(!swapped) ? (-amount_to_transfer):amount_to_transfer;
            pthread_mutex_unlock(&fine_mutex[account_1]);
            pthread_mutex_unlock(&fine_mutex[account_2]);
        }
        else {
            int account = rand_r(&seed)%n;
            pthread_mutex_lock(&fine_mutex[account]);    
            balance_read_sum+=account_balance[account];
            // usleep(90);
            // sleep(90);
            pthread_mutex_unlock(&fine_mutex[account]);
        }
    }    
    printf("Balance red sum: %d\n", balance_read_sum);
    return NULL;
}

void* transfer_rwlock_coarse(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    // TRANSACTION transaction_type = v.transaction_type;
    int n = v.n;
    int balance_read_sum = 0;
    unsigned int seed = rank*rand();
    int transactions = v.transactions;
    int remainders = v.remainders;
    TRANSACTION transaction_type;
    for (int transaction=0; transaction<transactions; transaction++) {
        if (rand_r(&seed)%(transactions-transaction)<remainders) {
            remainders--;       
            transaction_type=REMAINDER;
        }
        else {
            transaction_type=TRANSFER;
        }
        if (transaction_type==TRANSFER) {
            // get two random accounts
            int account_1 = rand_r(&seed)%n;
            int account_2 = rand_r(&seed)%n;
            while (account_1==account_2) {account_2=rand_r(&seed)%n;}
            pthread_rwlock_wrlock(&coarse_rwlock);
            // pthread_rwlock_rdlock(&coarse_rwlock);
            int amount_to_transfer = (account_balance[account_1]<=0) ? 0:rand_r(&seed)%account_balance[account_1];
            // pthread_rwlock_unlock(&coarse_rwlock);
            account_balance[account_2]+=amount_to_transfer;
            account_balance[account_1]-=amount_to_transfer;
            pthread_rwlock_unlock(&coarse_rwlock);

        }
        else {
            int account = rand_r(&seed)%n;
            pthread_rwlock_rdlock(&coarse_rwlock);    
            balance_read_sum+=account_balance[account];
            // usleep(90);
            pthread_rwlock_unlock(&coarse_rwlock);
        }
    }
    return NULL;
}
void* transfer_rwlock_fine(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    // TRANSACTION transaction_type = v.transaction_type;
    int n = v.n;
    int balance_read_sum = 0;
    unsigned int seed = rank*rand();
    int transactions = v.transactions;
    int remainders = v.remainders;
    TRANSACTION transaction_type;
    for (int transaction=0; transaction<transactions; transaction++) {
        if (rand_r(&seed)%(transactions-transaction)<remainders) {
            remainders--;       
            transaction_type=REMAINDER;
        }
        else {
            transaction_type=TRANSFER;
        }
        if (transaction_type==TRANSFER) {
            // get two random accounts
            int account_1 = rand_r(&seed)%n;
            int account_2 = rand_r(&seed)%n;
            while (account_1==account_2) {account_2=rand_r(&seed)%n;}
            bool swapped=false;
            if (account_1>account_2) {
                swapped=true;
                int temp=account_1;
                account_1=account_2;
                account_2=temp;
            }
            pthread_rwlock_wrlock(&fine_rwlock[account_1]);
            pthread_rwlock_wrlock(&fine_rwlock[account_2]);
            
            // pthread_rwlock_rdlock(&coarse_rwlock);
            int acc = (swapped) ? account_2: account_1;
            int amount_to_transfer = (account_balance[acc]==0) ? 0: rand_r(&seed)%account_balance[acc];
            // pthread_rwlock_unlock(&coarse_rwlock);
            account_balance[account_2]+=(!swapped) ? amount_to_transfer:(-amount_to_transfer);
            account_balance[account_1]+=(!swapped) ? (-amount_to_transfer):amount_to_transfer;
            pthread_rwlock_unlock(&fine_rwlock[account_1]);
            pthread_rwlock_unlock(&fine_rwlock[account_2]);
            

        }
        else {
            int account = rand_r(&seed)%n;
            pthread_rwlock_rdlock(&fine_rwlock[account]);    
            balance_read_sum+=account_balance[account];
            // usleep(90);
            pthread_rwlock_unlock(&fine_rwlock[account]);
        }
    }
    return NULL;
}



int main(int argc, char* argv[]) {
    if (argc!= 6) {
        printf("Wrong amoutn of arguments. Expected <size> <transactions/thread> <remainder/transactions%%> <lock_type> <thread count>\n");
        return 1;
    }
    // btw I assume remainder/transactions is 0-1
    int n = atoi(argv[1]);
    if (n<2) {
        printf("Please give more than one account\n");
        return 1;
    }
    int transactions = atoi(argv[2]);
    double remainder_percent=atof(argv[3]);
    // 0| coarse mutex
    // 1| fine mutex
    // 2| coarse rwlock
    // 3| fine lock
    int lock_type = atoi(argv[4]);  
    if (lock_type<0 || lock_type >3) {
        printf("Lock type has to be between 0 and 3\n");
        return 1;
    }
    // if (type==0) {
    //     TRANSACTION t= TRANSFER;
    // }
    // else {
        //     TRANSACTION = REMAINDER;
        // }
    thread_count = atoi(argv[5]);    
    account_balance = malloc(n*sizeof(int));
        // randommm
        
    srand(time(NULL));
    int sum_start=0;
    for (int i=0; i<n; i++) {
        account_balance[i]=rand()%10000;
        sum_start+=account_balance[i];
    }

    // printf("Account balance before changes\n");
    // for (int i=0; i<n; i++) {
    //     printf("%d: %d$| ", i, account_balance[i]);
    // }
    printf("\n");
    // initliaze the mutexes and rwlocks for fine-grain
    fine_mutex = malloc(n*sizeof(pthread_mutex_t));
    fine_rwlock = malloc(n*sizeof(pthread_rwlock_t));
    for (int i=0;i <n; i++) {
        pthread_mutex_init(&fine_mutex[i], NULL);
        pthread_rwlock_init(&fine_rwlock[i], NULL);
    }
    pthread_t* thread_handles = malloc(thread_count*sizeof(pthread_t));
    inputs* input = malloc(thread_count*sizeof(inputs));
    int remainders_left = (int)(transactions*remainder_percent);
    int transfers_left = transactions-remainders_left; 
    // int count_R=0;
    // int count_T=0;
    // int transactions_left;
    // clock_t start=clock();
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (long thread=0; thread<thread_count; thread++) {
        // int rem_left_per_thread = remainders_left;
        // int trans_left_per_thread = transfers_left; 
        // int transactions_left=transactions;
        input[thread].rank=thread;
        input[thread].n=n;
        input[thread].transactions=transactions;
        input[thread].remainders=remainders_left;
        // TRANSACTION type;
        // for (int c=0; c<transactions; c++) {
        //     if (rand()%transactions_left < rem_left_per_thread) {
        //         type=REMAINDER;
        //         rem_left_per_thread--;
        //         count_R++;
        //     }
        //     else {
        //         type=TRANSFER;
        //         trans_left_per_thread--;
        //         count_T++;
        //     }
        //    transactions_left--;
        // input[thread].transaction_type=type;
        switch (lock_type) {
            case 0:
                pthread_create(&thread_handles[thread], NULL, transfer_mutex_coarse, &input[thread]);
                break;
            case 1:
                pthread_create(&thread_handles[thread], NULL, transfer_mutex_fine, &input[thread]);
                break;
            case 2:
                pthread_create(&thread_handles[thread], NULL, transfer_rwlock_coarse, &input[thread]);
                break;
            case 3:
                pthread_create(&thread_handles[thread], NULL, transfer_rwlock_fine, &input[thread]);
                break;
        }
        // }
    }
    
    for (long thread=0; thread<thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
        // printf("Count_R: %d| count_T: %d\n", count_R, count_T);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time=(double)(end.tv_sec - start.tv_sec)+ (end.tv_nsec - start.tv_nsec) / 1e9;
    // clock_t end=clock();
    // double time=(double)(end-start)/CLOCKS_PER_SEC;
    printf("Needed %lfs\n", time);
    // I assume that if I check for correctness every time I will get way slower results than
    // the tru evalue so I'll just check the sum at the start and end(?)

    printf("Account balance after changes\n");printf("Account balance before changes\n");
    // for (int i=0; i<n; i++) {
    //     printf("%d: %d$| ", i, account_balance[i]);
    // }
    int sum_end=0;
    for (int i=0; i<n; i++) {
        // printf("%d: %d$| ", i, account_balance[i]);
        sum_end+=account_balance[i];
    }
    printf("\n");
    
    // printf("Start sum: %d\n", sum_start);
    // printf("End sum: %d\n", sum_end);
    if (sum_start==sum_end) {
        printf("Probably correct I assume ig\n");
    }
    else {
        printf("Wrongggg\n");
    }
    for (int i = 0; i < n; i++) {
        pthread_mutex_destroy(&fine_mutex[i]);
        pthread_rwlock_destroy(&fine_rwlock[i]);
    }
    pthread_mutex_destroy(&coarse_mutex);
    pthread_rwlock_destroy(&coarse_rwlock);
    free(thread_handles);
    free(fine_mutex);
    free(fine_rwlock);


    return 0;
}