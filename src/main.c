#include <ssm_freelist.h>
#include <ssm_platform.h>
#include <stdio.h>
#include <stdlib.h>

int main() {
  SSM_ATOMIC(ssm_u64) *flist = SSM_NULL;
  void *a = malloc(64);

  ssm_freelist_push(flist, a);

  void *b = ssm_freelist_pop(flist);
  printf("0x%p, 0x%p", a, b);
}
