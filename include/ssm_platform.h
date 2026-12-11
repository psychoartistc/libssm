#ifndef SSM_PLATFORM_H_
#define SSM_PLATFORM_H_

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

/* integer types, change if you dont use cstdint */
typedef uint64_t ssm_u64;
typedef uint32_t ssm_u32;
typedef uint16_t ssm_u16;
typedef uint8_t ssm_u8;

typedef int64_t ssm_i64;
typedef int32_t ssm_i32;
typedef int16_t ssm_i16;
typedef int8_t ssm_i8;

/* atomics */

#define SSM_ATOMIC_RELAXED memory_order_relaxed
#define SSM_ATOMIC_LOAD(obj, order) atomic_load_explicit(obj, order)
#define SSM_ATOMIC_CAS(obj, old, desired, order1, order2)                      \
  atomic_compare_exchange_weak_explicit(obj, old, desired, order1, order2)

#endif
