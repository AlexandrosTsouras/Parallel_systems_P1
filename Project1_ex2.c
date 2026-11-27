#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>


long thread_count;
int gl_value;
pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
pthread_rwlock_t rwlock=PTHREAD_RWLOCK_INITIALIZER;

typedef struct inputs {
    long rank;
    int n;  //add until gl_value=n
} inputs;

void* mutex_way(void* input) {
    inputs v=*(inputs*)input;
    long rank=v.rank;
    int n=v.n;
    // printf("Got in :3 %d\n", rank);
    while (gl_value<n) {
        pthread_mutex_lock(&mutex);
        if (gl_value==n) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        gl_value++;
        // printf("+1 from thread %ld\n", rank);
        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

void* rwlock_way (void* input) {
    inputs v=*(inputs*)input;
    long rank=v.rank;
    int n=v.n;
    // printf("Got in :3 %d\n", rank);
    while (gl_value<n) {
        pthread_rwlock_wrlock(&rwlock);
            if (gl_value==n) {
                pthread_rwlock_unlock(&rwlock);
                break;
            }
            gl_value++;
        pthread_rwlock_unlock(&rwlock);
    }

    return NULL;
}

void* atomic_way (void* input) {
    inputs v=*(inputs*)input;
    long rank=v.rank;
    int n=v.n;
    // printf("Got in :3 %d\n", rank);
    while (gl_value<n) {
        __atomic_fetch_add(&gl_value, 1, __ATOMIC_RELAXED);
        if (gl_value>n) {
            __atomic_fetch_sub(&gl_value,1, __ATOMIC_RELAXED);
            break;
        }
        // gl_value++;
    }

    return NULL;
}



int main(int argc, char* argv[]) {
    // inputs: n, threads
    if (argc!=3) {
        printf("Wrong amount of inputs. Wanted <Add to> <threads>\n");
        return 0;
    }
    int n=atoi(argv[1]);
    thread_count=strtol(argv[2], NULL, 10);
    gl_value=0;
    printf("thread count: %ld\n", thread_count);
    pthread_t* thread_handles;
    thread_handles = malloc(thread_count*sizeof(pthread_t));
    inputs* input = malloc(thread_count*sizeof(inputs));
    
    // mutex /////////////////////////////////////////////////////////
    struct timespec mutex_start, mutex_end;
    clock_gettime(CLOCK_MONOTONIC, &mutex_start);
    for (long thread=0; thread<thread_count; thread++) {
        (input[thread]).rank=thread;
        (input[thread]).n=n;
        pthread_create(&thread_handles[thread], NULL, mutex_way, &(input[thread]));
    }
    
    for (long thread=0; thread<thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }
    // clock_t mutex_end=clock();
    clock_gettime(CLOCK_MONOTONIC, &mutex_end);
    // double mutex_time=(double)(mutex_end-mutex_start)/CLOCKS_PER_SEC;
    double mutex_time=(double)(mutex_end.tv_sec - mutex_start.tv_sec)+ (mutex_end.tv_nsec - mutex_start.tv_nsec) / 1e9;

    printf("mutex got gl_value=%d\n", gl_value);
    // mutex ///////////////////////////////////////////////////////////

    gl_value=0;

    // rwlock ///////////////////////////////////////////////////////////
    // clock_t rwlock_start = clock();
    struct timespec rwlock_start, rwlock_end;
    clock_gettime(CLOCK_MONOTONIC, &rwlock_start);
    for (long thread=0; thread<thread_count; thread++) {
        (input[thread]).rank=thread;
        (input[thread]).n=n;
        pthread_create(&thread_handles[thread], NULL, rwlock_way, &(input[thread]));
    }

    for (long thread=0; thread<thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }
    // clock_t rwlock_end = clock();
    clock_gettime(CLOCK_MONOTONIC, &rwlock_end);
    double rwlock_time=(double)(rwlock_end.tv_sec - rwlock_start.tv_sec)+ (rwlock_end.tv_nsec - rwlock_start.tv_nsec) / 1e9;
    printf("rdlock got gl_value=%d\n", gl_value);
    // rwlock ///////////////////////////////////////////////////////////


    gl_value=0;
    
    // atomic ///////////////////////////////////////////////////////////
    // clock_t atomic_start = clock();
    struct timespec atomic_start, atomic_end;
    clock_gettime(CLOCK_MONOTONIC, &atomic_start);
    for (long thread=0; thread<thread_count; thread++) {
        (input[thread]).rank=thread;
        (input[thread]).n=n;
        pthread_create(&thread_handles[thread], NULL, atomic_way, &(input[thread]));
    }

    for (long thread=0; thread<thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }
    // clock_t atomic_end=clock();
    // double atomic_time=(double)(atomic_end-atomic_start)/CLOCKS_PER_SEC;
    clock_gettime(CLOCK_MONOTONIC, &atomic_end);
    double atomic_time=(double)(atomic_end.tv_sec - atomic_start.tv_sec)+ (atomic_end.tv_nsec - atomic_start.tv_nsec) / 1e9;
   
    printf("atomic got gl_value=%d\n", gl_value);
    // atomic ///////////////////////////////////////////////////////////
    printf("Mutex time: %lfs\n", mutex_time);
    printf("RWLOCK time: %lfs\n", rwlock_time);
    printf("Atomic time: %lfs\n", atomic_time);
    

    free(thread_handles);


    return 0;
}