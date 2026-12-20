#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct Buffer{
    int *buffer;
    int capacity;
    int front;
    int rear;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
    int totalConsumed;
    long long sum;
    int producersDone;
}Buffer;

typedef struct Producer{
    int *values;
    int start;
    int end;
}Producer;

Buffer sharedBuffer;
int numberOfProducers;

int initializeBuffer(int capacity){
    sharedBuffer.buffer=malloc(capacity*sizeof(int));
    if(sharedBuffer.buffer==NULL){
        printf("Memory allocation failed\n");
        return 0;
    }
    sharedBuffer.capacity=capacity;
    sharedBuffer.front=0;
    sharedBuffer.rear=0;
    sharedBuffer.count=0;
    sharedBuffer.totalConsumed=0;
    sharedBuffer.sum=0;
    sharedBuffer.producersDone=0;
    pthread_mutex_init(&sharedBuffer.mutex,NULL);
    pthread_cond_init(&sharedBuffer.not_full,NULL);
    pthread_cond_init(&sharedBuffer.not_empty,NULL);
    return 1;
}

void insert(int value){
    pthread_mutex_lock(&sharedBuffer.mutex);
    while(sharedBuffer.count==sharedBuffer.capacity){
        pthread_cond_wait(&sharedBuffer.not_full,&sharedBuffer.mutex);
    }
    sharedBuffer.buffer[sharedBuffer.rear]=value;
    sharedBuffer.rear=(sharedBuffer.rear+1)%sharedBuffer.capacity;
    sharedBuffer.count++;
    pthread_cond_signal(&sharedBuffer.not_empty);
    pthread_mutex_unlock(&sharedBuffer.mutex);
}

int removeElement(int *value){
    pthread_mutex_lock(&sharedBuffer.mutex);
    while(sharedBuffer.count==0 && sharedBuffer.producersDone<numberOfProducers){
        pthread_cond_wait(&sharedBuffer.not_empty,&sharedBuffer.mutex);
    }
    if(sharedBuffer.count==0 && sharedBuffer.producersDone==numberOfProducers){
        pthread_mutex_unlock(&sharedBuffer.mutex);
        return 0;
    }
    *value=sharedBuffer.buffer[sharedBuffer.front];
    sharedBuffer.front=(sharedBuffer.front+1)%sharedBuffer.capacity;
    sharedBuffer.count--;
    sharedBuffer.totalConsumed++;
    sharedBuffer.sum+=*value;
    pthread_cond_signal(&sharedBuffer.not_full);
    pthread_mutex_unlock(&sharedBuffer.mutex);
    return 1;
}

void *produce(void *arg){
    Producer *p=(Producer*)arg;
    for(int i=p->start;i<p->end;i++){
        insert(p->values[i]);
    }
    pthread_mutex_lock(&sharedBuffer.mutex);
    sharedBuffer.producersDone++;
    pthread_cond_broadcast(&sharedBuffer.not_empty);
    pthread_mutex_unlock(&sharedBuffer.mutex);
    return NULL;
}

void *consume(void *arg){
    int value;

    while(removeElement(&value)){
        // element consumed successfully
    }
    return NULL;
}

void destroyBuffer(){
    pthread_mutex_destroy(&sharedBuffer.mutex);
    pthread_cond_destroy(&sharedBuffer.not_full);
    pthread_cond_destroy(&sharedBuffer.not_empty);
    free(sharedBuffer.buffer);
}

int main(){
    int N,P,C,S;
    if(scanf("%d %d %d %d",&N,&P,&C,&S)!=4){
        printf("Invalid input\n");
        return 1;
    }   
    if(N<1 || N>100000 || P<1 || P>10 || C<1 || C>10 || S<1 || S>1000){
        printf("Invalid input\n");
        return 1;
    }
    int *values=malloc(N*sizeof(int));
    if(values==NULL){
        printf("Memory allocation failed\n");
        return 1;
    }
    for(int i=0;i<N;i++){
        scanf("%d",&values[i]);
        if(values[i]<=0){
            printf("Invalid input\n");
            free(values);
            return 1;
        }
    }
    if(!initializeBuffer(S)){
        free(values);
        return 1;
    }
    numberOfProducers=P;
    pthread_t producers[P];
    pthread_t consumers[C];
    Producer producerArgs[P];
    for(int i=0;i<C;i++){
        pthread_create(&consumers[i],NULL,consume,NULL);
    }
    for(int i=0;i<P;i++){
        producerArgs[i].values=values;
        producerArgs[i].start=(i*N)/P;
        producerArgs[i].end=((i+1)*N)/P;
    }
    for(int i=0;i<P;i++){
        pthread_create(&producers[i],NULL,produce,&producerArgs[i]);
    }
    for(int i=0;i<P;i++){
        pthread_join(producers[i],NULL);
    }
    for(int i=0;i<C;i++){
        pthread_join(consumers[i],NULL);
    }
    printf("Total elements consumed: %d\n",sharedBuffer.totalConsumed);
    printf("Sum of elements: %lld\n",sharedBuffer.sum);
    free(values);
    destroyBuffer();
    return 0;
}
