#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <string.h>
#include <time.h>

union semun{
    int val;
    struct semid_ds *buf;
    ushort *array;
};

struct sembuf lock = {0, -1, 0};
struct sembuf unlock = {0 , 1, 0};
#define SEG 10001
#define SEM1 10002
#define SEM2 10003

int main(){
    srand(time(NULL));
    int m, n;
    printf("Unesite dimenzije matrice m pa n: ");
    scanf("%d %d", &m, &n);
    int brojeva = m*n;
    int memid = shmget(SEG, sizeof(int) * brojeva, IPC_CREAT | 0666);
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
        int* mem = shmat(memid, NULL, 0);
        semop(sem1, &lock, 1);
        for(int i = 0; i < brojeva; i++){
            mem[i] = rand() % 31;
        }
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++)
                printf("%3d ", mem[i * n + j]);
            printf("\n");
        }
        semop(sem2, &unlock, 1);

        shmdt(mem);
        return 0;
    }

    int* mem = shmat(memid, NULL, 0);
    semop(sem2, &lock, 1);
    for(int i = 0; i < n; i++){
        int max = mem[i];
        for(int j = 0; j < m; j++){
            int x = j * n + i;
            if(max < mem[x]){
                max = mem[x];
            }
        }
        printf("max element %d. kolone je: %d\n", i + 1, max);
    }
    semop(sem1, &unlock, 1);

    shmdt(mem);
    wait(NULL);
    semctl(sem1, 0, IPC_RMID, NULL);
    semctl(sem2, 0, IPC_RMID, NULL);
    shmctl(memid, IPC_RMID, NULL);
    return 0;
}