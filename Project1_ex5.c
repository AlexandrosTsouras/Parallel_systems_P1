#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <stdbool.h>
#include <math.h>
#define K (2)

pthread_barrier_t barrier1;
long thread_count;

typedef struct {
    long rank;
    int n;
} inputs;

void* smth(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    int n= v.n;

    for (int i=0; i<n; i++) {
        printf("Thread %ld waiting on others\n", rank);
        pthread_barrier_wait(&barrier1);
        printf("Thread %ld done\n", rank);
        // _sleep(1000);
    }


    return NULL;
}

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int threads_in;
    int loop;
} barrier_t;
// https://man7.org/linux/man-pages/man3/pthread_cond_init.3.html

void barrier_init(barrier_t* B) {
    B->threads_in=0;
    B->loop = 0;
    pthread_mutex_init(&B->mutex, NULL);
    pthread_cond_init(&B->cond, NULL);
}
void barrier_wait(barrier_t* B) {
    pthread_mutex_lock(&B->mutex);
    // __atomic_fetch_add(&(B->threads_in), 1, __ATOMIC_RELAXED);
    B->threads++;
    int cur_loop = B->loop;
    if (B->threads_in==thread_count) {
        B->threads_in=0;
        __atomic_fetch_add(&(B->loop), 1, __ATOMIC_RELAXED);
        pthread_cond_broadcast(&B->cond);
    }
    else {
        // gotta do smth here cause it wakes up before it should
        while (B->threads_in<thread_count && cur_loop == B->loop) {
            // printf("B: %d\n", B->threads_in);
            pthread_cond_wait(&B->cond, &B->mutex);
        }
    }
    pthread_mutex_unlock(&B->mutex);
}
void barrier_destroy(barrier_t* B) {
    pthread_mutex_destroy(&B->mutex);
    pthread_cond_destroy(&B->cond);  
}

barrier_t barrier2;
void* barrier_way(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    int n= v.n;

    for (int i=0; i<n; i++) {
        printf("Thread %ld waiting on others\n", rank);
        barrier_wait(&barrier2);
        printf("Thread %ld done\n", rank);
    }
    return NULL;
}

// I am only now realizing that naming them "barrier1" "barrier2" and "barrier_way" is the
// worst possible way to name them considering this exercise


typedef struct {
    pthread_mutex_t lock;
    int barrier_count;
    int thread_count;
    bool flag;
} Barrier_type3;

Barrier_type3 barrier3;
void barrier3_init(Barrier_type3* B, int count) {
    B->thread_count=0;
    B->barrier_count=count;
    B->flag=false;
    pthread_mutex_init(&B->lock, NULL);
}
void barrier3_wait(Barrier_type3* B) {
    bool local_flag = B->flag;
    // bool local_sense = local_flag;
    if (!pthread_mutex_lock(&(B->lock))) {
        B->thread_count++;
        local_flag= !local_flag;
        
        if (B->thread_count == B->barrier_count) {
            B->thread_count = 0;
            B->flag = local_flag;
            pthread_mutex_unlock(&(B->lock));
        } else {
            pthread_mutex_unlock(&(B->lock));
            while (B->flag != local_flag) {
            }
        }
    }
}
void barrier3_destroy(Barrier_type3 *B) {
    pthread_mutex_destroy(&(B->lock));
}

void* thread_func(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    int n= v.n;
    printf("Thread ID %ld is waiting at barrier, as insufficient (%ld) threads are running...\n", rank, thread_count);
    barrier3_wait(&barrier3);
    printf("Barrier lifted, thread ID %ld is running now\n", rank);


    return NULL;
}


// each node takes "ok"s
// after k of them they send "ok" to their parent
// https://www.cs.rice.edu/~johnmc/papers/tocs91.pdf
// lowkey sloten from this p.13
// each node needs k "ok"s
typedef struct node {
    int k;
    int count;
    bool unlock_sense;  //I'm lowkey not sure why we have this but it's in the paper so whatever
    struct node* parent;
} node;
typedef struct {
    node* leaves;
    node* nodes;    //all nodes
    bool complete;
    int sum_nodes;
} barrier_tree;
// We will need log_k(thread_count)
// levels, each with 

void node_init(node* n, int k, int count, bool lock_sense, node* parent) {
    n->k=k;
    n->count = count;
    n->unlock_sense = lock_sense;
    n->parent = parent;
}

void barrier_tree_init(barrier_tree* T, int n/*, int k*/) {
    // int levels = ceil(log)
    int leaf_count = ceil((thread_count+K-1)/K);
    T->leaves = malloc(leaf_count*sizeof(node));
    // levels = log_k(N) = log_10(N)/log_10(k)
    int levels = ceil(log(thread_count)/log(K));
    int nodes_per_level;
    node* temp;
    int nodes_sum=0;
    T->complete=false;
    T->nodes=malloc(sizeof(node)); //for the first one
    printf("Here\n");
    for (int i=0; i<=levels; i++) {
        if (i<levels-1){ 
            nodes_per_level = pow(K,i);
        }
        else if (i==levels) nodes_per_level=thread_count;
        else {
            nodes_per_level = leaf_count;
        }
        nodes_sum+=nodes_per_level;
        temp = realloc(T->nodes, nodes_sum*sizeof(node));
        if (temp) {
            T->nodes=temp;
        } else {printf("Damn I really didn't think this would happen What in the edge case\n");
            exit(1);}
        for (int x=0; x<nodes_per_level; x++) {
            node* child_node;
            node* parent_node;
            int nodes_to_wait_for;
            // I mean count and logic is always 0 and false :3
            // write the general cases and then change them if they're
            // exceptions
            child_node = &(T->nodes)[(int)((pow(K,i)-1)/(K-1))+x];
            parent_node = &(T->nodes)[(int)((pow(K,i-1)-1)/(K-1))+(int)(x/K)];
            nodes_to_wait_for=K;
            if (i==0) {
                parent_node=NULL;
            }
            // if (i==levels-1) {
            //     nodes_to_wait_for=1;
            // }
            if (i==levels-1 && x>pow(K,i)-1) {
                parent_node = &(T->nodes)[(int)((pow(K,i)-1)/(K-1))-1];
            }
            if (i==levels-2 && x==nodes_per_level-1) {
                nodes_to_wait_for = K+leaf_count%K;
            }
            if (i==levels) {
                nodes_to_wait_for = 1;
            }
            node_init(child_node, nodes_to_wait_for, 0, false, parent_node);
            
            // if (i==0) {
            //     node_init(&(T->nodes)[0], K, 0, false, NULL);
            // }
            // else if (i==levels-2 && x==nodes_per_level-1) {

            // }
            // else if (x>pow(K,i)-1) {    //for extras
            //     node_init(&(T->nodes)[(int)((pow(K,i)-1)/(K-1))+x], K, 0, false, &(T->nodes)[(int)((pow(K,i)-1)/(K-1))-1]);
            // }
            // else {
            //     node_init(&(T->nodes)[(int)((pow(K,i)-1)/(K-1))+x], K, 0, false, &(T->nodes)[(int)((pow(K,i-1)-1)/(K-1))+(int)(x/K)]);
            // }
        }
        T->leaves = &(T->nodes)[(int)((pow(K,levels-1)-1)/(K-1))];
    }
    T->sum_nodes = nodes_sum;
}

// void node_change(barrier_tree* T, node* n) {
//     if (T->)
// }
void reset(barrier_tree* T) {
    printf("lowkey think the issue is here\n");
    for (int i=0; i<T->sum_nodes; i++) {
        (T->nodes)[i].count=0;
        (T->nodes)[i].unlock_sense=false;
    }
    printf("Am I right?\n");
    T->complete = false;
}

void barrier_send(barrier_tree* T, node* n) {
    // n->count++;
    
    if (__atomic_fetch_add(&n->count, 1, __ATOMIC_RELAXED)==n->k) {
        n->unlock_sense = true;
        if (n->parent!=NULL){ 
            barrier_send(T, n->parent);
        }
        else {
            T->complete = true;
        }
    }

}
barrier_tree* T;
void* combining_tree_way(void* arguments) {
    inputs v = *(inputs*)arguments;
    long rank = v.rank;
    int n = v.n;

    // barrier_tree_init(T, thread_count);

    for (int i=0; i<n; i++) {
        barrier_send(T, &(T->leaves)[(int)(rank/K)]);
        printf("Thread %ld is good\n", rank);
        while (!T->complete) {
            
        }

        reset(T);
        printf("Iteration %d done\n", i);
    }


    return NULL;
}

// I think the idea that each thread says to the respective leaf "Hey dude I'm good I'm here wya"
// and when said leaf is full

int main(int argc, char* argv[]) {
    if (argc!=3) {
        printf("Wrong amout of arguments. Expected <n> <thread_count>\n");
        return 1;
    }
    // pthread_barrier()
    int n=atoi(argv[1]);
    thread_count = atoi(argv[2]);

    // // in case I forget where I found the explanation
    // // https://www.qnx.com/developers/docs/6.4.1/neutrino/lib_ref/p/pthread_barrier_init.html
    
    pthread_t* thread_handles = malloc(thread_count*sizeof(pthread_t));
    inputs* input = malloc(thread_count*sizeof(inputs));
    
    // pthread_barrier_init(&barrier1, NULL, thread_count);
    // for (long thread=0; thread<thread_count; thread++) {
    //     input[thread].rank=thread;
    //     input[thread].n=n;
    //     pthread_create(&thread_handles[thread], NULL, smth, &input[thread]);
    // }

    // for (long thread=0; thread<thread_count; thread++) {
    //     pthread_join(thread_handles[thread], NULL);
    // }
    // pthread_barrier_destroy(&barrier1);


    barrier_init(&barrier2);
    for (long thread=0; thread<thread_count; thread++) {
        input[thread].rank=thread;
        input[thread].n=n;
        pthread_create(&thread_handles[thread], NULL, barrier_way, &input[thread]);
    }
    for (long thread=0; thread<thread_count; thread++) {
        pthread_join(thread_handles[thread], NULL);
    }
    barrier_destroy(&barrier2);

    
    // barrier3_init(&barrier3, thread_count);
    // for (long thread=0; thread<thread_count; thread++) {
    //     input[thread].rank=thread;
    //     input[thread].n=n;
    //     pthread_create(&thread_handles[thread], NULL, thread_func, &input[thread]);
    // }
    // for (long thread=0; thread<thread_count; thread++) {
    //     pthread_join(thread_handles[thread], NULL);
    // }

    
    // T = malloc(sizeof(barrier_tree));   
    // barrier_tree_init(T, thread_count);
    // for (long thread=0; thread<thread_count; thread++) {
    //     input[thread].rank=thread;
    //     input[thread].n=n;
    //     pthread_create(&thread_handles[thread], NULL, combining_tree_way, &input[thread]);
    // }
    // for (long thread=0; thread<thread_count; thread++) {
    //     pthread_join(thread_handles[thread], NULL);
    // }
    return 0;
}