#define NWAITING  16
struct israelilock {
  uint locked;       // Is the lock held?
  struct spinlock lk;
  struct proc* waiting_procs[NWAITING];
  int waiting_number;
  int next_pid;
  int favoritism;
  int lid;
  // For debugging:
  char *name;        // Name of lock.
  int pid;           // Process holding lock
};