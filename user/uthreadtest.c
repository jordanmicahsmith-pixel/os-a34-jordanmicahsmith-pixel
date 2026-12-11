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

static struct mutex m;
static int counter;

static void worker(void *arg) {
  int id = (int)(uint64)arg;
  for (int i = 0; i < 3; i++) {
    printf("thread %d (self=%d) step %d\n", id, thread_self(), i);
    thread_yield();
  }
  for (int i = 0; i < 100; i++) {
    mutex_lock(&m);
    int c = counter;
    thread_yield();          // try to provoke a race
    counter = c + 1;
    mutex_unlock(&m);
  }
}

int main(void) {
  thread_init();
  int t1 = thread_create(worker, (void *)1);
  int t2 = thread_create(worker, (void *)2);
  printf("created %d and %d\n", t1, t2);
  thread_join(t1);
  thread_join(t2);
  printf("counter = %d (expect 200)\n", counter);
  exit(0);
}