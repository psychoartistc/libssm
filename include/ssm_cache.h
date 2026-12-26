#ifndef SSM_CACHE_H_
#define SSM_CACHE_H_

#include <ssm_platform.h>
#include <ssm_slab.h>

struct ssm_cache {
  const char *name;

  ssm_u64 id;
};

#endif
