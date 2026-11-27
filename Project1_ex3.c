#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>
#define NUM_THREADS 4

long thread_count=NUM_THREADS;

typedef struct {
    long long int nr_of_elements_equal_to_zero;
    long long int nr_of_elements_equal_to_one;
    long long int nr_of_elements_greater_than_one;
} array_stats;

typedef struct {
    long rank;
    int* A;
    int array_size;
    array_stats* stats;
} inputs;

array_stats all_stats[NUM_THREADS];

void* analyze_parallel(void* arguments) {
    inputs v=*(inputs*)arguments;
    long rank = v.rank;
    int* A = v.A;
    int array_size = v.array_size;
    array_stats* stats = v.stats;
    int z = 0;
    int o = 0;
    int gto = 0;
    for (int i=0; i<array_size; i++) {
        if (A[i]==0) {
            z++;
        }
        else if (A[i]==1) {
            o++;
        }
        else {
            gto++;
        }
    }
    stats->nr_of_elements_equal_to_zero=z;
    stats->nr_of_elements_equal_to_one=o;
    stats->nr_of_elements_greater_than_one=gto;
    return NULL;
}

void analyze_serial(int* A1, int* A2, int* A3, int* A4, int size, array_stats* all_stats_serial) {
    
    for (int i=0; i<size; i++) {
        if (A1[i]==0) {
            all_stats_serial[0].nr_of_elements_equal_to_zero++;
        }
        else if (A1[i]==1) {
            all_stats_serial[0].nr_of_elements_equal_to_one++;
        }
        else {
            all_stats_serial[0].nr_of_elements_greater_than_one++;
        }
        // 
        if (A2[i]==0) {
            all_stats_serial[1].nr_of_elements_equal_to_zero++;
        }
        else if (A2[i]==1) {
            all_stats_serial[1].nr_of_elements_equal_to_one++;
        }
        else {
            all_stats_serial[1].nr_of_elements_greater_than_one++;
        }
        // 
        if (A3[i]==0) {
            all_stats_serial[2].nr_of_elements_equal_to_zero++;
        }
        else if (A3[i]==1) {
            all_stats_serial[2].nr_of_elements_equal_to_one++;
        }
        else {
            all_stats_serial[2].nr_of_elements_greater_than_one++;
        }
        // 
        if (A4[i]==0) {
            all_stats_serial[3].nr_of_elements_equal_to_zero++;
        }
        else if (A4[i]==1) {
            all_stats_serial[3].nr_of_elements_equal_to_one++;
        }
        else {
            all_stats_serial[3].nr_of_elements_greater_than_one++;
        }
    }
}

bool same_result_check(array_stats* P, array_stats* S) {
    for (int i=0; i<4; i++) {
        if (P[i].nr_of_elements_equal_to_zero != S[i].nr_of_elements_equal_to_zero
        && P[i].nr_of_elements_equal_to_one != S[i].nr_of_elements_equal_to_one
        && P[i].nr_of_elements_greater_than_one != S[i].nr_of_elements_greater_than_one) return false;
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc!=2) {printf("Wrong amount of arguments. Expected <array_size>\n"); return 1;}

    int array_size=atoi(argv[1]);
    int* A1=malloc(array_size*sizeof(int));
    int* A2=malloc(array_size*sizeof(int));
    int* A3=malloc(array_size*sizeof(int));
    int* A4=malloc(array_size*sizeof(int));
    
    srand(time(NULL));
    for (int i=0; i<array_size; i++) {
        A1[i] = rand()%10;
        A2[i] = rand()%10;
        A3[i] = rand()%10;
        A4[i] = rand()%10;
    }
    
    // printf("A1: \n");
    // for (int i=0; i<array_size; i++) {
    //     printf("%d ", A1[i]);
    // }
    // printf("\n");
    // printf("A2: \n");
    // for (int i=0; i<array_size; i++) {
    //     printf("%d ", A2[i]);
    // }
    // printf("\n");
    // printf("A3: \n");
    // for (int i=0; i<array_size; i++) {
    //     printf("%d ", A3[i]);
    // }
    // printf("\n");
    // printf("A4: \n");
    // for (int i=0; i<array_size; i++) {
    //     printf("%d ", A4[i]);
    // }
    // printf("\n");
    
    struct timespec parallel_start, parallel_end;
    clock_gettime(CLOCK_MONOTONIC, &parallel_start);
    pthread_t* thread_handles = malloc(thread_count*sizeof(pthread_t));
    inputs* input = malloc(thread_count*sizeof(inputs));
    for (long thread=0; thread<thread_count; thread++) {
        switch(thread) {
            case 0: input[thread].A=A1; break;
            case 1: input[thread].A=A2; break;
            case 2: input[thread].A=A3; break;
            case 3: input[thread].A=A4; break;
        }
        input[thread].rank=thread;
        input[thread].array_size=array_size;
        (input[thread].stats) = &all_stats[thread];
        pthread_create(&thread_handles[thread], NULL, analyze_parallel, &input[thread]);
    }
    for (long thread=0; thread<thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &parallel_end);
    double p_time=(double)(parallel_end.tv_sec - parallel_start.tv_sec)+ (parallel_end.tv_nsec - parallel_start.tv_nsec) / 1e9;

    // clock_t p_end = clock();
    // double p_time=(double)(p_end-p_start)/CLOCKS_PER_SEC;
    
    for (int i=0; i<4; i++) {
        printf("A%d zeros: %lld", i, (input[i].stats)->nr_of_elements_equal_to_zero);
        printf("|ones: %lld", (input[i].stats)->nr_of_elements_equal_to_one);
        printf("|gtones: %lld\n", (input[i].stats)->nr_of_elements_greater_than_one);
        
    }

    array_stats* all_stats_serial = malloc(4*sizeof(array_stats));
    // clock_t s_start=clock();
    struct timespec s_start, s_end;
    clock_gettime(CLOCK_MONOTONIC, &s_start);
    for (int i=0; i<4; i++) {
        all_stats_serial[i] = (array_stats){0,0,0};
    }
    analyze_serial(A1, A2, A3, A4, array_size, all_stats_serial);
    clock_gettime(CLOCK_MONOTONIC, &s_end);
    double s_time=(double)(s_end.tv_sec - s_start.tv_sec)+ (s_end.tv_nsec - s_start.tv_nsec) / 1e9;
    // clock_t s_end=clock();
    // double s_time=(double)(s_end-s_start)/CLOCKS_PER_SEC;
    
    printf("Serial: \n");
    for (int i=0; i<4; i++) {
        printf("A%d zeros: %lld", i, all_stats_serial[i].nr_of_elements_equal_to_zero);
        printf("|ones: %lld", all_stats_serial[i].nr_of_elements_equal_to_one);
        printf("|gtones: %lld\n", all_stats_serial[i].nr_of_elements_greater_than_one);
        
    }
    printf("Time for parallel: %lfs\n", p_time);
    printf("Time for serial: %lfs\n", s_time);
    printf("Got same results: %d\n", same_result_check(all_stats, all_stats_serial));


    free(thread_handles);
    return 0;   
}