#ifndef XV6_PSTAT_H
#define XV6_PSTAT_H

// Include types.h and param.h before this header.
struct pstat {
  int inuse[NPROC];
  int pid[NPROC];
  int tickets[NPROC];
  uint64 runtime_ticks[NPROC];
};

#endif
