#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>

long thread_count;
typedef struct mmp_values { //matrix multiply parallel
    long rank;
    double* A;
    double* B;
    double* O;
    int n, from, to;
} mmp_values;

typedef struct sp_values { //swap_parallel 
    long rank;
    double* A;
    double* B;
    int n, from, to;
} sp_values;

void* Matrix_Multiply_Parallel(void* values) {
    mmp_values v = *(mmp_values*)values;
    long rank = v.rank;
    double* A = v.A;
    double* B = v.B;
    double* O = v.O;
    int n = v.n;
    int from = v.from;
    int to = v.to;
    
    double sum;
    for (int x=from; x<to; x++ ) {
        for (int y=0; y<n; y++) {
            sum=0;
            for (int a =0; a<n; a++) {
                sum+=A[x*n+a]*B[a*n+y];
            }
            O[x*n+y]=sum;
        }
    }
    return NULL;
}
void swap(double* A, double* B, int n) {
    double temp;
    for (int i=0; i<n; i++) {
        for (int j=0; j<n; j++) {
            temp=A[i*n+j];
            A[i*n+j]=B[i*n+j];
            B[i*n+j]=temp;
        }
    }
}
void* swap_p(void* values) {
    sp_values v = *(sp_values*)values;
    long rank = v.rank;
    double* A = v.A;
    double* B = v.B;
    int n = v.n;
    int from = v.from;
    int to=v.to;
    double temp;
    for (int i=from; i<to; i++) {
        for (int j=0; j<n; j++) {
            temp=A[i*n+j];
            A[i*n+j]=B[i*n+j];
            B[i*n+j]=temp;
        }
    }
    return NULL;
}

void parallel_exp(double* A, int n, int p, double* O) {
    double* result = malloc(n*n*sizeof(double));
    double* base = malloc(n*n*sizeof(double));
    double* temp = malloc(n*n*sizeof(double));
    for (int i=0; i<n; i++) {
        for (int j=0; j<n; j++) {
            result[i*n+j]=(i==j) ? 1:0;
            base[i*n+j]=A[i*n+j];
            temp[i*n+j]=0;
        }
    }
    pthread_t* thread_handles;
    thread_handles=malloc(thread_count*sizeof(pthread_t));
    mmp_values* input = malloc(thread_count*sizeof(mmp_values));
    int from, to;
    int diff=(int)(n/thread_count);
    int leftover = n%thread_count;
    sp_values* s_in=malloc(thread_count*sizeof(sp_values));
    printf("Leftover: %d\n", leftover);
    while (p>0) {
        // leftover = n%thread_count;
        if (p%2==1) {
            for (long t=0; t<thread_count; t++) {
                from = t * diff + (t < leftover ? t:leftover);
                to = from + diff + (t < leftover ?  1:0);    
                // printf("thread: %ld| from: %d| to: %d\n", t, from, to);
                input[t].rank=t;
                input[t].A=base;
                input[t].B=result;
                input[t].O=temp;
                input[t].n=n;
                input[t].from=from;
                input[t].to=to;
                pthread_create(&thread_handles[t], NULL, Matrix_Multiply_Parallel, &input[t]);   
            }
            for (long t=0; t<thread_count; t++) {
                pthread_join(thread_handles[t], NULL);
            }

            for (long t=0; t<thread_count; t++) {
                from = t * diff + (t < leftover ? t : leftover);
                to = from + diff + (t < leftover ? 1:0);
                // printf("thread: %ld| from: %d| to: %d\n", t, from, to);
                s_in[t].rank=t;
                s_in[t].A=temp;
                s_in[t].B=result;
                s_in[t].n=n;
                s_in[t].from=from;
                s_in[t].to=to;
                pthread_create(&thread_handles[t], NULL, swap_p, &s_in[t]);   
            }
                        for (long t=0; t<thread_count; t++) {
                pthread_join(thread_handles[t], NULL);
            }
 
        }
        if (p>1) {
            for (long t=0; t<thread_count; t++) {
                from = t * diff + (t < leftover ? t : leftover);
                to = from + diff + (t < leftover ? 1:0);    // printf("thread: %ld| from: %d| to: %d\n", t, from, to);
                input[t].rank=t;
                input[t].A=base;
                input[t].B=base;
                input[t].O=temp;
                input[t].n=n;
                input[t].from=from;
                input[t].to=to;
                pthread_create(&thread_handles[t], NULL, Matrix_Multiply_Parallel, &input[t]);   
            }
            for (long t=0; t<thread_count; t++) {
                pthread_join(thread_handles[t], NULL);
            }

            for (long t=0; t<thread_count; t++) {
                from = t * diff + (t < leftover ? t : leftover);
                to = from + diff + (t < leftover ? 1:0);    // printf("thread: %ld| from: %d| to: %d\n", t, from, to);
                s_in[t].rank=t;
                s_in[t].A=base;
                s_in[t].B=temp;
                s_in[t].n=n;
                s_in[t].from=from;
                s_in[t].to=to;
                pthread_create(&thread_handles[t], NULL, swap_p, &s_in[t]);   
            } 
                        for (long t=0; t<thread_count; t++) {
                pthread_join(thread_handles[t], NULL);
            }

        }
        p=p/2;
    }
    for (long t=0; t<thread_count; t++) {
            from = t * diff + (t < leftover ? t : leftover);
            to = from + diff + (t < leftover ? 1:0);
            // leftover = (leftover>=0) ? leftover-1: leftover;
            // printf("thread: %ld| from: %d| to: %d\n", t, from, to);
            s_in[t].rank=t;
            s_in[t].A=O;
            s_in[t].B=result;
            s_in[t].n=n;
            s_in[t].from=from;
            s_in[t].to=to;
            pthread_create(&thread_handles[t], NULL, swap_p, &s_in[t]);  
    }

    for (long t=0; t<thread_count; t++) {
        pthread_join(thread_handles[t], NULL);
    }

    // printf("Parallel Result:\n");
    // for (int i=0; i<n; i++) {
    //     for (int j=0; j<n; j++) {
    //         printf("%.2f ", O[i*n+j]);
    //     }
    //     printf("\n");
    // }
    free(thread_handles);
    free(input);
    free(s_in);
    free(temp);
    free(base);
    free(result);


}


void matrix_multiply_serial(double* A, double* B, double* O, int n) {
    // O = malloc(n*n*sizeof(double));
    double sum;
    for (int x=0; x<n; x++) {
        for (int y=0; y<n; y++) {
            sum=0;
            for (int a=0; a<n; a++) {
                sum+=A[x*n+a]*B[a*n+y];
            }
            O[x*n+y]=sum;
        }
    }

}

void serial_exp(double* A, int n, int p, double* O) {
    // double* A_exp = malloc(size*size*sizeof(double));
    double* temp=malloc(n*n*sizeof(double));
    double* base = malloc(n*n*sizeof(double));
    double* result = malloc(n*n*sizeof(double));
    for (int i=0; i<n; i++) {
        for (int j=0; j<n; j++) {
            base[i*n+j]=A[i*n+j];
            result[i*n+j] = (i==j) ? 1:0;
            temp[i*n+j]=0;
        }
    }
    while (p>0) {
        if (p%2==1) {
            matrix_multiply_serial(result, base, temp, n);
            swap(result,temp, n);
        } 
        if (p>1) {
            matrix_multiply_serial(base,base,temp, n);
            swap(base, temp, n);
        }
        p=p/2;
    }
    
    swap(O,result, n);
    // printf("Serial Result:\n");
    // for (int i=0; i<n; i++) {
    //     for (int j=0; j<n; j++) {
    //         printf("%.2f ", O[i*n+j]);
    //     }
    //     printf("\n");
    // }

    free(temp);
    free(base);
    free(result);
}

bool equality_check(double* A, double* B, int n) {
    // since I'm using double I only care about up the second decimal point
    // so multiplying by 100 and defining it as an int makes it simpler than
    // using the fabs/DBL_EPSILON thing
    // https://www.thecodingforums.com/threads/comparing-doubles-for-equality.445700/
    for (int i=0; i<n; i++) {
        for (int j=0; j<n; j++) {
            // printf("A: %.2f| B: %.2f\n", A[i*n+j],B[i*n+j]);
            if (fabs(A[i*n+j] - B[i*n+j])>=0.01) return false;
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    // assumed order: dims, power, threads
    printf("%d \n", argc);
    // 3+1 since argc counts the execution filename too :3 
    if (argc!=4) {
        printf("Wrong amount of input. Need <dimensions> <power> <threads>\n");
        return 1;
    }
    // get arguments
    int n = atoi(argv[1]);
    int power = atoi(argv[2]);
    thread_count=strtol(argv[2], NULL, 10);
    if (thread_count>n) {
        printf("Give less threads than size\n");
        return 1;
    }
    printf("n: %d\np: %d\nthreads: %d\n", n, power, thread_count);
    // initialize πινακα n x n
    srand(time(NULL));
    clock_t init_start = clock();
    double* A_p = malloc(n*n*sizeof(double));
    if (A_p==NULL) {
        printf("Allocation failed :\(\n");
        return 1;
    }
    for (int i=0; i<n; i++) {
        for (int j=0; j<n; j++) {
            A_p[i*n+j]=(double)(rand()%100)/100.0;
        }
    }
    clock_t init_end=clock();
    // clock t=init_end-init_start;
    double time_for_matrix_init=(double)(init_end-init_start)/CLOCKS_PER_SEC;
    printf("Time needed to initialize A: %fs\n", time_for_matrix_init);
    // print A just to make sure it works ig
    // for (int i=0; i<n; i++) {
    //     for (int j=0; j<n; j++) {
    //         printf("%.2f ", A_p[i*n+j]);
    //     }
    //     printf("\n");
    // }

    
    double* O_serial=malloc(n*n*sizeof(double));
    clock_t serial_start=clock();
    serial_exp(A_p, n, power, O_serial);
    clock_t serial_end=clock();
    
    double* O_parallel=malloc(n*n*sizeof(double));
    clock_t parallel_start=clock();
    parallel_exp(A_p, n, power, O_parallel);
    clock_t parallel_end=clock();

    
    double time_for_serial_power=(double)(serial_end-serial_start)/CLOCKS_PER_SEC;
    printf("Time needed for serial power: %fs\n", time_for_serial_power);
    double time_for_parallel_power=(double)(parallel_end-parallel_start)/CLOCKS_PER_SEC;
    printf("Time needed for parallel power: %fs\n", time_for_parallel_power);

    printf("Are A and B the same?... %d\n", equality_check(O_serial,O_parallel, n));
    free(A_p);
    free(O_serial);
    free(O_parallel);
    return 0;
}