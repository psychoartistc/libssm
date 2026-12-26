#ifndef SSM_OBJECT_H_
#define SSM_OBJECT_H_

#include <ssm_platform.h>

#define SSM_OBJECT_IN_USE 1
#define SSM_OBJECT_FREE 0

struct ssm_object {
  ssm_u64 size;
  ssm_u64 cache_id;
  /* SSM_OBJECT_*** */
  ssm_u8 state;
};

#endif
