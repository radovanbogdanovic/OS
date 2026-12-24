#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <string.h>

union semun{
    int val;
    struct semid_ds *buf;
    ushort *array;
};

struct sembuf lock  = {0, -1, 0};
struct sembuf unlock = {0, 1, 0};
#define SHM 10001
#define SEM1 10002
#define SEM2 10003

int main(){
    int memid = shmget(SHM, 1024, IPC_CREAT | 0666);
    int sem1 = semget(SEM1, 1, IPC_CREAT | 0666);
    int sem2 = semget(SEM2, 1, IPC_CREAT | 0666);
    if(memid < 0 || sem1 < 0 || sem2 < 0){
        return 1;
    }
        union semun opts;
    opts.val = 1;
    semctl(sem1, 0, SETVAL, opts);
    opts.val = 0;
    semctl(sem2, 0, SETVAL, opts);


    if(fork() == 0){
        char *mem = shmat(memid, NULL, 0);
        FILE* f = fopen("stringovi.txt", "a");
        while(1){
            semop(sem2, &lock, 1);
            if(strcmp(mem, "KRAJ") == 0)            
                break;
            fprintf(f, "%s\n", mem);
            fflush(NULL);

            
            semop(sem1, &unlock, 1);
        }
        fclose(f);
        shmdt(mem);
        return 0;
    }

    char *mem = shmat(memid, NULL, 0);
    while(1){
        semop(sem1, &lock, 1);
        char string[1024];
        printf("Unesite string: ");
        fgets(string, sizeof(string), stdin);
        string[strcspn(string, "\n")] = '\0';
        strcpy(mem, string);
        if(strcmp(string, "KRAJ") == 0){            
            semop(sem2, &unlock, 1);
            break;
        }

        semop(sem2, &unlock, 1);
    }

    shmdt(mem);
    wait(NULL);
    shmctl(memid, IPC_RMID, NULL);
    semctl(sem1, 0, IPC_RMID, NULL);
    semctl(sem2, 0, IPC_RMID, NULL);    
    return 0;
}