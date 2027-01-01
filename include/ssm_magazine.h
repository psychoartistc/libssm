#ifndef SSM_MAGAZINES_H_
#define SSM_MAGAZINES_H_

#include <ssm_types.h>

struct ssm_magazine {
  void *bullets[SSM_MAGAZINE_CAPACITY];
};

#endif
