// Processes and Shared Memory: Strict Alternation (Tanenbaum) example
// Shared layout: [0] BankAccount, [1] Turn

#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include  <unistd.h>
#include  <sys/wait.h>
#include  <time.h>

static void  runParent(int *sharedMem);
static void  runChild(int *sharedMem);

int  main(int  argc, char *argv[])
{
     int    ShmID;
     int    *ShmPTR;      // ShmPTR[0] = BankAccount, ShmPTR[1] = Turn
     pid_t  pid;
     int    status;

     ShmID = shmget(IPC_PRIVATE, 2*sizeof(int), IPC_CREAT | 0666);
     if (ShmID < 0) {
          printf("*** shmget error (server) ***\n");
          exit(1);
     }

     ShmPTR = (int *) shmat(ShmID, NULL, 0);
     if ((void *)ShmPTR == (void *)-1) {
          printf("*** shmat error (server) ***\n");
          exit(1);
     }

     // Initialize shared variables
     ShmPTR[0] = 0; // BankAccount
     ShmPTR[1] = 0; // Turn: 0 -> Parent, 1 -> Child

     pid = fork();
     if (pid < 0) {
          printf("*** fork error (server) ***\n");
          exit(1);
     } else if (pid == 0) {
          runChild(ShmPTR);
          shmdt((void *) ShmPTR);
          exit(0);
     }

     runParent(ShmPTR);
     wait(&status);
     shmdt((void *) ShmPTR);
     shmctl(ShmID, IPC_RMID, NULL);
     return 0;
}

static void  runParent(int *sharedMem)
{
     // Dear Old Dad
     srand((unsigned int)(time(NULL) ^ getpid()));
     for (int i = 0; i < 25; i++) {
          sleep(rand() % 6); // 0-5 seconds

          int account = sharedMem[0];

          // wait while Turn != 0
          while (sharedMem[1] != 0) {
               // no-op busy wait
          }

          if (account <= 100) {
               // Deposit Money attempt
               int balance = rand() % 101; // 0-100
               if ((balance % 2) == 0) {
                    account += balance;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", balance, account);
               } else {
                    printf("Dear old Dad: Doesn't have any money to give\n");
               }
          } else {
               printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", account);
          }

          sharedMem[0] = account; // write back
          sharedMem[1] = 1;       // Turn -> Child
     }
}

static void  runChild(int *sharedMem)
{
     // Poor Student
     srand((unsigned int)(time(NULL) ^ getpid()));
     for (int i = 0; i < 25; i++) {
          sleep(rand() % 6); // 0-5 seconds

          int account = sharedMem[0];

          // wait while Turn != 1
          while (sharedMem[1] != 1) {
               // no-op busy wait
          }

          int balance = rand() % 51; // 0-50
          printf("Poor Student needs $%d\n", balance);
          if (balance <= account) {
               account -= balance;
               printf("Poor Student: Withdraws $%d / Balance = $%d\n", balance, account);
          } else {
               printf("Poor Student: Not Enough Cash ($%d)\n", account);
          }

          sharedMem[0] = account; // write back
          sharedMem[1] = 0;       // Turn -> Parent
     }
}
