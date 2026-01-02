#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "uthash.h"
#include <openssl/sha.h>
#include <pthread.h>

#define MAX_LINE_LEN 256
#define N 10
#define USERNAME_LEN 64

typedef struct transaction_t {
    time_t created_at;
    char sender[USERNAME_LEN];
    char recipient[USERNAME_LEN];
    uint64_t amount;
} transaction_t;

 typedef struct block_t {
    transaction_t transaction;
    uint64_t proof_of_work;
} block_t;

typedef struct my_struct {           
    char username[USERNAME_LEN];
    uint64_t amount;  
    UT_hash_handle hh;
}my_struct;

typedef struct paralleled_struc_t {
    block_t block;
    unsigned char digest[SHA256_DIGEST_LENGTH];
} paralleled_struc_t;
//Cadet Kim assisted me in talking me through the different components of the struct. 

transaction_t * transactions;
paralleled_struc_t * paralleled;
pthread_t *thread_array;
//CADET KIM ASSISTED ME IN DEBUGGING in suffesting to organize the global
//  variables and array pointers.  like the three above
int nthreads;
long numElems = 0;

void * hash_parallel(void * rank){
    long myrank = (long)rank;
    long chunk = numElems/nthreads;
    long start = myrank*chunk;
    long end = start+chunk;
    long i;
    if (myrank == nthreads-1)
        end = numElems;
    for (i = start; i < end; i++) {
        paralleled_struc_t *block = &paralleled[i];
        //cadet wesley assisted me im helping me with the location of the block of my new struct
        memset(&block->block, 0, sizeof(block_t));
        //cadet kim assisted me in ecxplaining the & pointer and to add block.___ 
        //so it points to my array
        block->block.transaction = transactions[i];
        block->block.proof_of_work = 0;
        while (block->block.proof_of_work <= UINT64_MAX) {
            SHA256((unsigned char *)block, sizeof(block_t), block->digest);
            //cadet kim assisted me in explaining an error code and suggested to 
            //put digest in block
            if (block->digest[0] == 0 && block->digest[1] == 0 && block->digest[2] == 0){
                break;
            }
            block->block.proof_of_work++;
        } 
        }
      return NULL;  
}
int main(int argc, char **argv) {
    //cadet kim assisted me in helping me make the if statement and the
    // fprint by taking 3 arguments one being the thread
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <filename> <nthreads>\n", argv[0]);
        return 1;
    }
    char* filename = argv[1];
    nthreads = strtol(argv[2], NULL, 10);

    FILE *file = fopen(filename, "r");
    if (file ==NULL) {
        printf("Error opening file.\n");
        return 1;
    }
    int num_lines = 0; 
    char line[MAX_LINE_LEN] = {0}; 
    while (NULL != fgets(line, sizeof(line), file)) {
        num_lines++;
    }
    rewind(file);
    fgets(line, sizeof(line), file);
    
    num_lines = num_lines - 1;
    //cadet kim assisted me in suugesting that transaction_t * could verwrite in main,
    //  after this I wqas able to figure out that I needed to remove transaction_t * from the line below
    transactions = malloc(num_lines * sizeof(transaction_t)); 
    
    int idx = 0;
    while (idx < num_lines && NULL != fgets(line, sizeof(line), file)) {
        transaction_t *element = &transactions[idx];
        char *token = strtok(line, ","); 
        if (token != NULL) {
            element->created_at = strtol(token, NULL, 10); 
        }
        token = strtok(NULL, ",");
        if (token != NULL) {
            strncpy(element->sender, token, USERNAME_LEN-1);   
        }   
        token = strtok(NULL, ",");
      
        if (token != NULL) {
            strncpy(element->recipient, token, USERNAME_LEN-1); 
            //cadet Ansh assisted me in telling me to put -1 on the username_len
        }

        token = strtok(NULL, ",");
        if (token != NULL) {
            element->amount = strtol(token, NULL, 10);
        }
        idx++;
    }
    fclose(file);
    numElems = idx;
    paralleled = malloc(numElems * sizeof(paralleled_struc_t));
    thread_array = malloc(nthreads * sizeof(pthread_t));
    //cadet vowinkle assisted me in suggesting to ser numElems to the num of lines (idx)
    // and also to consider malloc before a loop
    printf("created_at,sender,recipient,amount,proof,digest\n");
    for (long i = 0; i < nthreads; i++) {
        pthread_create(&thread_array[i], NULL, hash_parallel, (void *)i);
    }
    for (long i = 0; i < nthreads; i++) {
        pthread_join(thread_array[i], NULL);
    }
    for (int i = 0; i < numElems; i++) {
        printf("%ld,%s,%s,%lu,%lu,",
            paralleled[i].block.transaction.created_at, 
            paralleled[i].block.transaction.sender, 
            paralleled[i].block.transaction.recipient, 
            paralleled[i].block.transaction.amount, 
            paralleled[i].block.proof_of_work
           );
           //upon failing to print transactions using block -> I asked chat how I 
           // could improve and it suggested I use paralleled[i] because i am not updating block within main.
           //I was then able to figure out based on its explaination that since I malloced storage above, I could use paralleleld[i] like before
           //https://chatgpt.com/c/68184f11-aeb4-800e-adc4-6e7c562389d4
        for (int j = 0; j < SHA256_DIGEST_LENGTH; j++) {
            printf("%02hhx", paralleled[i].digest[j]);
        }
        printf("\n");
    }
    struct my_struct *s, *tmp, *users = NULL;
    for (int i = 0; i < numElems; i++) { 
        HASH_FIND_STR(users, paralleled[i].block.transaction.recipient, s);
        if (s) {
            s->amount+= paralleled[i].block.transaction.amount;
        }
        else {
            s = (struct my_struct *)malloc(sizeof *s);
            strcpy(s->username, paralleled[i].block.transaction.recipient);
            s->amount= paralleled[i].block.transaction.amount;
            HASH_ADD_STR(users, username, s);
    }
}
    printf("username,pending_credit\n");
    HASH_ITER(hh, users, s, tmp){
        printf("%s,%lu\n",s->username,s->amount);
    }

    HASH_ITER(hh, users, s, tmp) {
        HASH_DEL(users, s);
        free(s);
    }
    free(transactions);
    free(paralleled);
    free(thread_array);
    //cadet wesley assised me in freeing thread array
return 0;
}

