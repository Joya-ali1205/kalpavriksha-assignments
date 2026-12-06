#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define HASH_SIZE 1000
#define MAX_PROCESSES 100
#define MAX_KILLS 100

typedef enum{
    READY,
    RUNNING,
    WAITING,
    TERMINATED
}State;

typedef struct PCB{
    int pid;
    char name[50];
    int burst_time;
    int remaining_time;
    int io_start_time;
    int io_duration;
    int io_remaining;
    int io_done;
    int executed_time;
    int completion_time;
    int waiting_time;
    int killed;
    int kill_time;
    State state;
}PCB;

typedef struct QueueNode{
    PCB *process;
    struct QueueNode *next;
}QueueNode;

typedef struct Queue{
    QueueNode *front;
    QueueNode *rear;
}Queue;

typedef struct HashNode{
    PCB *process;
    struct HashNode *next;
}HashNode;

typedef struct KillEvent{
    int pid;
    int kill_time;
    int applied;
}KillEvent;

HashNode *hashTable[HASH_SIZE];
Queue readyQueue;
Queue waitingQueue;
Queue terminatedQueue;
KillEvent killEvents[MAX_KILLS];
int processCount=0;
int killCount=0;
int systemTime=0;

int hashFunction(int pid){
    return pid%HASH_SIZE;
}

void initializeHashMap(){
    for(int i=0;i<HASH_SIZE;i++){
        hashTable[i]=NULL;
    }
}

void insertProcess(PCB *process){
    int index=hashFunction(process->pid);
    HashNode *newNode=malloc(sizeof(HashNode));
    if(newNode==NULL){
        printf("Memory allocation failed.\n");
        exit(1);
    }
    newNode->process=process;
    newNode->next=hashTable[index];
    hashTable[index]=newNode;
}

PCB *searchProcess(int pid){
    int index=hashFunction(pid);
    HashNode *temp=hashTable[index];
    while(temp!=NULL){
        if(temp->process->pid==pid){
            return temp->process;
        }
        temp=temp->next;
    }
    return NULL;
}

void initializeQueue(Queue *q){
    q->front=NULL;
    q->rear=NULL;
}

int isEmpty(Queue *q){
    return q->front==NULL;
}

void enqueue(Queue *q, PCB *process){
    QueueNode *newNode=malloc(sizeof(QueueNode));
    if(newNode==NULL){
        printf("Memory allocation failed.\n");
        exit(1);
    }
    newNode->process=process;
    newNode->next=NULL;
    if(q->rear==NULL){
        q->front=newNode;
        q->rear=newNode;
    }else{
        q->rear->next=newNode;
        q->rear=newNode;
    }
}

PCB *dequeue(Queue *q){
    if (isEmpty(q)){
        return NULL;
    }
    QueueNode *temp=q->front;
    PCB *process=temp->process;
    q->front=q->front->next;
    if(q->front==NULL){
        q->rear=NULL;
    }
    free(temp);
    return process;
}

void removeProcessFromQueue(Queue *q,PCB *process){
    QueueNode *current=q->front;
    QueueNode *previous=NULL;
    while(current!=NULL){
        if(current->process==process){
            if(previous==NULL){
                q->front=current->next;
            }else{
                previous->next=current->next;
            }
            if(q->rear==current){
                q->rear=previous;
            }
            free(current);
            return;
        }
        previous=current;
        current=current->next;
    }
}

PCB *createProcess(char name[],int pid,int burst,int ioStart,int ioDuration){
    PCB *process=malloc(sizeof(PCB));
    if(process==NULL){
        printf("Memory allocation failed.\n");
        exit(1);
    }
    process->pid=pid;
    strcpy(process->name,name);
    process->burst_time=burst;
    process->remaining_time=burst;
    process->io_start_time=ioStart;
    process->io_duration=ioDuration;
    process->io_remaining=0;
    process->io_done=0;
    process->executed_time=0;
    process->completion_time=0;
    process->waiting_time=0;
    process->killed=0;
    process->kill_time=-1;
    process->state=READY;
    return process;
}

void terminateProcess(PCB *process,int killed){
    if(process->state==TERMINATED){
        return;
    }
    removeProcessFromQueue(&readyQueue,process);
    removeProcessFromQueue(&waitingQueue,process);
    process->state=TERMINATED;
    process->killed=killed;
    process->completion_time=systemTime;
    if(killed){
        process->kill_time=systemTime;
    }
    enqueue(&terminatedQueue,process);
    printf("Time %d: Process %s (PID %d) terminated%s\n",systemTime,process->name,process->pid,killed ? " by KILL":" successfully");
}

void processKillEvents(){
    for(int i=0;i<killCount;i++){
        if(killEvents[i].applied==0&&killEvents[i].kill_time==systemTime){
            PCB *process=searchProcess(killEvents[i].pid);
            killEvents[i].applied=1;
            if(process!=NULL&&process->state!=TERMINATED){
                printf("Time %d: KILL event for PID %d\n",systemTime,process->pid);
                terminateProcess(process, 1);
            }
        }
    }
}

void updateIO(){
    QueueNode *current=waitingQueue.front;
    while(current!=NULL){
        PCB *process=current->process;
        process->io_remaining--;
        if(process->io_remaining==0){
            process->state=READY;
            printf("Time %d: I/O completed for PID %d\n",systemTime,process->pid);
            enqueue(&readyQueue,process);
            QueueNode *next=current->next;
            removeProcessFromQueue(&waitingQueue,process);
            current=next;
        }else{
            current=current->next;
        }
    }
}

void executeProcess(PCB *process){
    process->state=RUNNING;
    printf("Time %d: PID %d (%s) started execution\n",systemTime,process->pid,process->name);
    while(process->remaining_time>0){
        processKillEvents();
        if(process->state==TERMINATED){
            return;
        }
        sleep(1);
        process->remaining_time--;
        process->executed_time++;
        systemTime++;
        printf("Time %d: PID %d executing\n",systemTime,process->pid);
        updateIO();
        if(!process->io_done&&process->io_duration>0&&process->executed_time==process->io_start_time){
            process->io_done=1;
            process->io_remaining=process->io_duration;
            process->state=WAITING;
            printf("Time %d: PID %d requested I/O\n",systemTime,process->pid);
            enqueue(&waitingQueue,process);
            return;
        }
        if(process->remaining_time==0){
            terminateProcess(process,0);
            return;
        }
    }
}

void displayStatistics(){
    printf("\n\n========FINAL PROCESS STATISTICS========\n");
    printf("%s \t %s \t %s \t %s \t %s \t %s \t %s\n","PID","Name","CPU","IO","Turnaround","Waiting","Status");
    QueueNode *temp=terminatedQueue.front;
    while(temp!=NULL){
        PCB *p=temp->process;
        if(p->killed){
            printf("%d \t %s \t %d \t %d \t %s \t %s KILLED at %d\n",p->pid,p->name,p->burst_time,p->io_duration,"-","-",p->kill_time);
        }else{
            int turnaround=p->completion_time;
            int waiting=turnaround-p->burst_time-p->io_duration;
            if(waiting<0){
                waiting=0;
            }
            printf("%d \t %s \t %d \t %d \t %d \t %d \tOK\n",p->pid,p->name,p->burst_time,p->io_duration,turnaround,waiting);
        }
        temp=temp->next;
    }
}

int main(){
    initializeHashMap();
    initializeQueue(&readyQueue);
    initializeQueue(&waitingQueue);
    initializeQueue(&terminatedQueue);
    printf("========FCFS OS PROCESS SCHEDULER========\n");
    printf("\nEnter process details:\n");
    printf("Format: Name PID Burst IO_Start IO_Duration\n");
    printf("Enter -1 as PID to stop.\n\n");
    while(processCount<MAX_PROCESSES){
        char name[50];
        int pid,burst,ioStart,ioDuration;
        printf("> ");
        if(scanf("%49s",name)!=1){
            break;
        }
        if(scanf("%d",&pid)!=1){
            break;
        }
        if(pid==-1){
            break;
        }
        if(scanf("%d %d %d",&burst,&ioStart,&ioDuration)!=3){
            printf("Invalid input.\n");
            return 1;
        }
        if(burst<=0||ioDuration<0||ioStart<0||(ioDuration>0&&ioStart>=burst)){
            printf("Invalid process details.\n");
            continue;
        }
        if(searchProcess(pid)!=NULL){
            printf("PID already exists.\n");
            continue;
        }
        PCB *process=createProcess(name,pid,burst,ioStart,ioDuration);
        insertProcess(process);
        enqueue(&readyQueue,process);
        processCount++;
    }
    printf("\nEnter KILL events (KILL PID Kill_Time):\n");
    printf("Enter DONE to stop.\n");
    char command[20];
    while (killCount<MAX_KILLS) {
        int pid,killTime;
        printf("> ");
        scanf("%19s",command);
        if(strcmp(command,"DONE")==0){
            break;
        }
        if(strcmp(command,"KILL")==0){
            scanf("%d %d",&pid,&killTime);
            killEvents[killCount].pid=pid;
            killEvents[killCount].kill_time=killTime;
            killEvents[killCount].applied=0;
            killCount++;
        }
        else{
            printf("Invalid command!\n");
        }
    }
    printf("\n=======SCHEDULING STARTED========\n");
    while(!isEmpty(&readyQueue)||!isEmpty(&waitingQueue)){
       processKillEvents();
        if(!isEmpty(&readyQueue)){
            PCB *process=dequeue(&readyQueue);
            executeProcess(process);
        }else{
            sleep(1);
            systemTime++;
            printf("Time %d: CPU IDLE\n",systemTime);
            updateIO();
        }
    }
    processKillEvents();
    printf("\n========SCHEDULING COMPLETED========\n");
    displayStatistics();
    for(int i=0;i<HASH_SIZE;i++){
        HashNode *current=hashTable[i];
        while(current!=NULL){
            HashNode *next=current->next;
            free(current->process);
            free(current);
            current=next;
        }
    }
    while(!isEmpty(&terminatedQueue)){
        dequeue(&terminatedQueue);
    }
    return 0;
}
