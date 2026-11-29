#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define Hash_size 1000

//structure for cache queue
typedef struct Node{
    int key;
    char data[100];
    struct Node *prev;
    struct Node *next;

}Node;

//structure for the Hash Table
typedef struct HashMap{
    int index;
    Node *node;
    struct HashMap *next;
}HashMap;

int capacity;
int size=0;
HashMap * hashTable[Hash_size];

Node *head=NULL;
Node *tail=NULL;

//initialising the cache and hash table
void createCache(int cap){
    if(cap<=0){
        printf("Capacity must be greater than zero.\n");
        return;
    }
    capacity=cap;
    size=0;
    head=NULL;
    tail=NULL;
    for(int i=0;i<Hash_size;i++){
        hashTable[i]=NULL;
    }
}

//calculating the hash index 
int hash_fxn(int key){
    int hash_index=key % Hash_size;
    return hash_index;
}

//helper fxn for moving a node to head for marking it the MRU
void moveToHead(Node *node){
    if(node==head){
            return;
        }
        node->prev->next=node->next;
        if(node==tail){
            tail=node->prev;
        }
        else{
            node->next->prev=node->prev;
        }
        node->next=head;
        node->prev=NULL;
        head->prev=node;
        head=node;
        return;
}

//finding the key value from the hash table
char *get(int key){
    int index=hash_fxn(key);
    HashMap *temp=hashTable[index];
    while(temp!=NULL){
        if(temp->node->key==key){
            moveToHead(temp->node);
            return temp->node->data;
        }
        temp=temp->next;
    }
    return NULL;
}

//helper fxn for removing a value from the hashtable
void removeFromHashTable(int key){
    int index=hash_fxn(key);
    HashMap *current=hashTable[index];
    HashMap *previous=NULL;
    while(current!=NULL && current->node->key!=key){
        previous=current;
        current=current->next;
    }
    if(current==NULL){
        return;
    }
    if(previous==NULL){
        hashTable[index]=current->next;
    }
    else{
        previous->next=current->next;
    }
    free(current);
}


void put(int key,char data[]){
    int index=hash_fxn(key);
    if(get(key)!=NULL){
        HashMap *temp=hashTable[index];
        while(temp!=NULL && temp->node->key!=key){
            temp=temp->next;
        }
        //updating the data from the node and adding it to the most recently used
        strcpy(temp->node->data,data);
        moveToHead(temp->node);
        return;
    }
    //allocating memory for the the hash table entry
    HashMap * newhash=malloc(sizeof(HashMap));
    if(newhash==NULL){
        printf("Memory Allocation failed.\n");
        return;
    }
    //for the queue node
    Node * newnode=malloc(sizeof(Node));
    if(newnode==NULL){
        printf("Memory Allocation failed.\n");
        free(newhash);
        return;
    }
    //adding the hash entry to the hash table
    newhash->index=index;
    newhash->node=newnode;
    newhash->next=NULL;
    if(hashTable[index]==NULL){
        hashTable[index]=newhash;
    }
    else{
        HashMap *temp=hashTable[index];
        while(temp->next!=NULL){
            temp=temp->next;
        }
        temp->next=newhash;
    }
    //adding the queue node to the LRU cache
    newnode->key=key;
    strcpy(newnode->data,data);
    newnode->prev=NULL;
    newnode->next=NULL;
    //if the cache is not full
    if(size < capacity){
        //if the cache is empty
        if(head==NULL){
        head=newnode;
        tail=newnode;
        }
        //if the cache is not empty
        else{
            head->prev=newnode;
            newnode->next=head;
            head=newnode;
        }
        size++;
    }
    //if the cache is full then remove the Last Recently Used (last node) then add the new node to the front
    else{
        Node *temp=tail;
        //if the cache had capacity of 1 node
        if(head==tail){
            head=NULL;
            tail=NULL;
        }
        //if the cache had capacity more than 1
        else{
            tail=temp->prev;
            tail->next=NULL;
        }
        //adding the newnode
        if(head==NULL){
            head=newnode;
            tail=newnode;
        }
        else{
            head->prev=newnode;
            newnode->next=head;
            head=newnode;
        }
        //free the memory of the node and remove from the hash table also
        removeFromHashTable(temp->key);
        free(temp);
    }
}

int main(){
    char command[100];
    char arg[20];
    char key[10];
    char content[60];
    while(1) {
        if(fgets(command, sizeof(command), stdin) == NULL) {
            break;
        }
        command[strcspn(command, "\n")] = '\0';
        if(strcmp(command, "exit") == 0) {
            break;
        }
        if(sscanf(command, "%19s", arg) != 1) {
            continue;
        }
        if(strcmp(arg, "createCache") == 0) {
            if(sscanf(command, "%*s %9s", content) == 1) {
                createCache(atoi(content));
            }
            else {
                printf("Usage: createCache <capacity>\n");
            }
        }
        else if(strcmp(arg, "put") == 0) {
            if(sscanf(command, "%*s %9s %59s", key, content) == 2) {
                put(atoi(key), content);
            }
            else {
                printf("Usage: put <key> <data>\n");
            }
        }
        else if(strcmp(arg, "get") == 0) {
            if(sscanf(command, "%*s %9s", key) == 1) {
                char *result = get(atoi(key));
                if(result != NULL) {
                    printf("%s\n", result);
                }
                else {
                    printf("NULL\n");
                }
            }
            else {
                printf("Usage: get <key>\n");
            }
        }
        else {
            printf("Invalid Command.\n");
        }
    }
    return 0;
}


