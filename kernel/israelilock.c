#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "israelilock.h"


int getUniqueId(){
    return lcg_rand();
}

void
initisraelilock(struct israelilock *lk, char * name, int favoritism){
  initlock(&lk->lk, "israeli lock");
  lk->lid = getUniqueId();
  lk->name = name;
  lk->locked = 0;
  lk->pid = 0;
  lk->next_pid = 0;       
  lk->waiting_number = 0; 
  lk->favoritism = favoritism;
  
  for(int i = 0; i < 15; i++) {
    lk->waiting_procs[i] = 0;
  }
}

void
acquireisraeli(struct israelilock *lk)
{
  acquire(&lk->lk);

  if (lk->waiting_number < 15) {
    lk->waiting_procs[lk->waiting_number] = myproc();
    lk->waiting_number++;
  }

  while (lk->locked || (lk->next_pid != 0 && lk->next_pid != myproc()->pid)) {
    sleep(lk, &lk->lk);
  }

  lk->locked = 1;
  lk->pid = myproc()->pid;

  lk->next_pid = 0;

  int procIndex = -1;
  for(int i = 0; i < lk->waiting_number; i++){
    if (lk->waiting_procs[i] != 0 && lk->waiting_procs[i]->pid == myproc()->pid){
        procIndex = i;
        break;
    }
  }

  if(procIndex != -1){
    for(int i = procIndex; i < lk->waiting_number - 1; i++){
      lk->waiting_procs[i] = lk->waiting_procs[i+1];
    }
    lk->waiting_number--;
    lk->waiting_procs[lk->waiting_number] = 0; 
  }

  release(&lk->lk);
}

void
releaseisraeli(struct israelilock *lk)
{
  acquire(&lk->lk);

  int holder_gid = myproc()->gid;

  lk->locked = 0;
  lk->pid = 0;

  if(lk->waiting_number > 0) {
      int next_group_proc_index = -1;
      
      for(int i = 0; i < lk->waiting_number; i++) {
        struct proc *p = lk->waiting_procs[i];
        
        if(p != 0 && p->state != UNUSED && p->gid == holder_gid){
            next_group_proc_index = i;
            break;
        }
      }
      
      if (next_group_proc_index != -1 && lk->waiting_procs[next_group_proc_index] != 0 && (lcg_rand() % 100) <= lk->favoritism) {
        lk->next_pid = lk->waiting_procs[next_group_proc_index]->pid;
      } else if (lk->waiting_procs[0] != 0) {
        lk->next_pid = lk->waiting_procs[0]->pid; 
      } else {
        lk->next_pid = 0;
      }
  } else {
      lk->next_pid = 0; 
  }

  wakeup(lk);
  release(&lk->lk);
}

int
holdingisraeli(struct israelilock *lk)
{
  int r;
  
  acquire(&lk->lk);
  r = lk->locked && (lk->pid == myproc()->pid);
  release(&lk->lk);
  return r;
}