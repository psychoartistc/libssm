#ifndef SSM_LIBRARY_H_
#define SSM_LIBRARY_H_

typedef void (*ssm_on_panic)(const char *reason);

struct ssm_library {
  ssm_on_panic on_panic;
};

void ssm_library_initialize(struct ssm_library lib);

void ssm_panic(const char *reason);

#define ssm_assert(condition)                                                  \
  do {                                                                         \
    if (ssm_unlikely(!(condition))) {                                          \
      ssm_panic("assertion failed");                                           \
    }                                                                          \
  } while (0)

#endif
