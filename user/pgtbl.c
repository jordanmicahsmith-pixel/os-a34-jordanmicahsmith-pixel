#include "kernel/types.h"
#include "kernel/vmstat.h"
#include "user/user.h"

static void show(const char *tag) {
  struct vmstat st;
  vmstat(&st);
  printf("%s: sz=%ld resident=%ld lazy=%ld ptpages=%ld free=%ld\n",
         tag, st.sz, st.resident, st.lazy, st.ptpages, st.freepages);
}

int main(void) {
  vmprint();
  show("start");
  char *p = sbrklazy(10 * 4096);
  show("after sbrklazy");
  p[0] = 1;
  show("after touching one page");
  exit(0);
}