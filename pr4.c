#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "uthash.h"
#include <openssl/sha.h>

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

//the following struct for returning balances, Cadet Garret Vowinkle explained the concept that I had to add username to hashtable
//which was based on the example from the uthash website, also assisted me in explaining to add my_struct on the end. 
typedef struct my_struct {           /* we'll use this field as the key */
    char username[USERNAME_LEN];
    uint64_t amount;  
    UT_hash_handle hh; /* makes this structure hashable */
}my_struct;

//add username to hashtable and every time i get the user name 
//add the transaction amount associated with the username if it is in there already add to exsisting amount

//taje this and put it in where I iterate through transactions 
    
int main(int argc, char **argv) {
    //argc is the number of files you are calling, second parameter is the file name
    if (argc < 2) {
        return 0;
    }
    char* filename = argv[1];
    //pointing to the first character in the array of characters
    FILE *file = fopen(filename, "r");
    if (file ==NULL) {
        printf("Error opening file.\n");
        return 1;
    }
    int num_lines = 0; 
    //count # of lines
    char line[MAX_LINE_LEN] = {0}; 
    while (NULL != fgets(line, sizeof(line), file)) {
        num_lines++;//add 1 after every fget
    }
    //reset file pointer
    rewind(file);

    //https://stackoverflow.com/questions/28142540/reading-text-file-in-c-skip-first-line
    fgets(line, sizeof(line), file);
    num_lines = num_lines - 1;

    transaction_t * transactions = malloc(num_lines * sizeof(transaction_t)); //creating balances array

    int idx = 0;


  
    while (idx < num_lines && NULL != fgets(line, sizeof(line), file)) {
    // cadet ansh assisted me in explaining the concept that implementing idx< num of lines would
    // limit the amount of transactions read to the num of lines
        transaction_t *element = &transactions[idx]; //accessing one element in the arrya
        char *token = strtok(line, ","); 
        /*token points to the token, and each time I call token it changes to the part that I am pointing to */
        if (token != NULL) {
            //changing the amount of the balance (adding amount to balance )
            element->created_at = strtol(token, NULL, 10);  //ediing the balances inthearay  
        }
        token = strtok(NULL, ",");
        if (token != NULL) {
            strncpy(element->sender, token, USERNAME_LEN);   
        }   
        //incrementing token 
        token = strtok(NULL, ",");
        if (token != NULL) {
            strncpy(element->recipient, token, USERNAME_LEN); 
        }
        token = strtok(NULL, ",");
        if (token != NULL) {
            element->amount = strtol(token, NULL, 10);
        }
        //do each item manually, 4 calls to strtoken, call str token 4 times instead of whileloop
        idx++;
    }

    fclose(file);

    printf("created_at,sender,recipient,amount,proof,digest\n");
    for (int idx = 0; idx < num_lines; idx++) {
//https://www.geeksforgeeks.org/memset-c-example/# memset example I used 
//make block t datastructure
//allocate the size of blockt
        block_t *block = malloc(sizeof(block_t));
        //fill with zeros
        memset(block, 0, sizeof(block_t));
        //cadet ansh assisted me in explaining the concept of block again. 
        block -> transaction = transactions[idx];
        //fill with transaction_t
        // copy elements of transsaction into block
        block -> proof_of_work = 0;
        //iterate through numbers up to and including uint64_max
        unsigned char digest[SHA256_DIGEST_LENGTH];
        //chat explained in submission.
        while (block-> proof_of_work <= UINT64_MAX) {
            SHA256((unsigned char *)block, sizeof(block_t), digest);
            //Check if the hash starts with 3 zero bytes. 
            //If it does, you have mined the block successfully 
            // and can stop looping. If not, increment proof_of_work and try again.
            if (digest[0] == 0 && digest[1] == 0 && digest[2] == 0){
                break;
            }
                //chat explained this
                //else if it doesnt, keep bruit forcing through 
            block->proof_of_work++;
        }
        //cadet ansh assisted me in explaining that I could use block-> instead of transactions[idx]
        printf("%ld,%s,%s,%lu,%lu,",
            block->transaction.created_at, 
            block->transaction.sender, 
            block->transaction.recipient, 
            block->transaction.amount, 
            // block->transaction = transactions[idx],
            block->proof_of_work
           );
           //print the digest
           //chatgpt assisted me in explaining that 
        for (int j = 0; j < SHA256_DIGEST_LENGTH; j++) {
            printf("%02hhx", digest[j]);
        }
        printf("\n");
        free(block);
        //cadet ansh assisted me in explaining the conce[t] me to free block as I was not able to free pointers after 
    }
//in creating this, Cadet Vowinkle talked me through the process that was on the UT hash website
//and helped me create a psudocode structure first by explaining adding a username to the hash table and then I was able to figure it out!!!!!
//I then implemented my own structure but in failing chat assisted me in explaining the if (s)
//  statement and what transactions[i] represents in this context.
    struct my_struct *s, *tmp, *users = NULL;
    for (int i = 0; i < num_lines; ++i) {
        HASH_FIND_STR(users, transactions[i].recipient, s);
        if (s) {
            s->amount+= transactions[i].amount;
        }
        else {
            s = (struct my_struct *)malloc(sizeof *s);
            strcpy(s->username, transactions[i].recipient);
            s->amount= transactions[i].amount;
            HASH_ADD_STR(users, username, s);
    //after everything is in hashtable, print
    }
}
    printf("username,pending_credit\n");
    HASH_ITER(hh, users, s, tmp){
        printf("%s,%lu\n",s->username,s->amount);
    }

    //chat assisted me in how to free. cited in submission. 
    HASH_ITER(hh, users, s, tmp) {
        HASH_DEL(users, s);
        free(s);
    }
    free(transactions);
return 0;
}

