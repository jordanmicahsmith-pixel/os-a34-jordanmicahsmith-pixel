#include "kernel/types.h"
#include "user/user.h"

struct mutex { int locked; };

void thread_init(void);
int  thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
void thread_exit(void) __attribute__((noreturn));
int  thread_join(int tid);
int  thread_self(void);
void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);


#define MAXTHREAD  8
#define STACK_SIZE 8192

struct context {
  uint64 ra, sp;
  uint64 s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
};

enum { T_FREE, T_RUNNABLE, T_RUNNING, T_ZOMBIE };

struct thread {
  struct context ctx;
  int state;
  void (*fn)(void *);
  void *arg;
};

static struct thread threads[MAXTHREAD];
static char stacks[MAXTHREAD][STACK_SIZE] __attribute__((aligned(16)));
static int cur;

extern void thread_switch(struct context *old, struct context *new);

void thread_init(void) {
  cur = 0;
  threads[0].state = T_RUNNING;
}

static void thread_start(void) {
  struct thread *t = &threads[cur];
  t->fn(t->arg);
  thread_exit();
}

int thread_create(void (*fn)(void *), void *arg) {
  for (int i = 1; i < MAXTHREAD; i++) {
    if (threads[i].state == T_FREE) {
      struct thread *t = &threads[i];
      memset(&t->ctx, 0, sizeof(t->ctx));
      t->fn = fn;
      t->arg = arg;
      t->ctx.ra = (uint64)thread_start;
      t->ctx.sp = (uint64)(stacks[i] + STACK_SIZE);
      t->state = T_RUNNABLE;
      return i;
    }
  }
  return -1;
}

// next runnable thread after cur, wrapping, excluding cur; -1 if none
static int pick_next(void) {
  for (int i = 1; i < MAXTHREAD; i++) {
    int n = (cur + i) % MAXTHREAD;
    if (threads[n].state == T_RUNNABLE)
      return n;
  }
  return -1;
}

void thread_yield(void) {
  int n = pick_next();
  if (n < 0) return;
  int prev = cur;
  threads[prev].state = T_RUNNABLE;
  threads[n].state = T_RUNNING;
  cur = n;
  thread_switch(&threads[prev].ctx, &threads[n].ctx);
}

void thread_exit(void) {
  if (cur == 0) exit(0);          // thread 0 exiting ends the process
  int n = pick_next();
  if (n < 0) exit(0);
  int prev = cur;
  threads[prev].state = T_ZOMBIE;
  threads[n].state = T_RUNNING;
  cur = n;
  thread_switch(&threads[prev].ctx, &threads[n].ctx);
  for (;;) ;                      // never reached
}

int thread_join(int tid) {
  if (tid < 0 || tid >= MAXTHREAD || tid == cur || threads[tid].state == T_FREE)
    return -1;
  while (threads[tid].state != T_ZOMBIE)
    thread_yield();
  threads[tid].state = T_FREE;
  return 0;
}

int thread_self(void) { return cur; }

void mutex_lock(struct mutex *m) {
  while (__sync_lock_test_and_set(&m->locked, 1))
    thread_yield();
}

void mutex_unlock(struct mutex *m) {
  __sync_lock_release(&m->locked);
}