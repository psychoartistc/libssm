#ifndef SSM_PLATFORM_H_
#define SSM_PLATFORM_H_

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* for core counting */
#define _GNU_SOURCE
#include <sched.h>
#include <unistd.h>

/* SMP (multicore) optimizations, magazines, depots, etc */
/* comment this line if you dont have the functions implemented at the end of
 * the file! */
#define SSM_SMP_OPTIMIZATIONS

/* compiler gnostic stuff */
#define ssm_likely(x) __builtin_expect(!!(x), 1)
#define ssm_unlikely(x) __builtin_expect(!!(x), 0)

#define ssm_unreachable() (__builtin_unreachable())

/* your types */

/* !!!!!!!!!! REMOVE THIS IF YOU HAVE YOUR OWN CLASS AND DON'T NEED A BUILTIN
 * SPINLOCK !!!!!!!!!! */
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#define CPU_PAUSE() _mm_pause()
#elif defined(__aarch64__)
#define CPU_PAUSE() __asm__ __volatile__("yield" ::: "memory")
#else
#define CPU_PAUSE() ((void)0)
#endif

#define SSM_SPINLOCK_TYPE atomic_bool

#define SSM_SPINLOCK_INIT(ptr) atomic_init(ptr, false)

#define SSM_SPINLOCK_LOCK(ptr)                                                 \
  for (;;) {                                                                   \
    if (!atomic_exchange_explicit(ptr, true, memory_order_acquire))            \
      break;                                                                   \
    while (atomic_load_explicit(ptr, memory_order_relaxed))                    \
      CPU_PAUSE();                                                             \
  }

#define SSM_SPINLOCK_UNLOCK(ptr)                                               \
  atomic_store_explicit(ptr, false, memory_order_release)

/* #define likely(x) (x) if you use a different compiler */

/* integer types, change if you dont use cstdint */
typedef uint64_t ssm_u64;
typedef uint32_t ssm_u32;
typedef uint16_t ssm_u16;
typedef uint8_t ssm_u8;

typedef int64_t ssm_i64;
typedef int32_t ssm_i32;
typedef int16_t ssm_i16;
typedef int8_t ssm_i8;

#define SSM_NULL NULL

/* atomics */
#define SSM_ATOMIC(x) _Atomic(x)
#define SSM_ATOMIC_INIT(obj, x) atomic_init(obj, x)
#define SSM_ATOMIC_RELAXED memory_order_relaxed
#define SSM_ATOMIC_RELEASE memory_order_release
#define SSM_ATOMIC_ACQUIRE memory_order_acquire
#define SSM_ATOMIC_SEQ_CST memory_order_seq_cst
#define SSM_ATOMIC_ACQ_REL memory_order_acq_rel

#define SSM_ATOMIC_LOAD(obj, order) atomic_load_explicit(obj, order)
#define SSM_ATOMIC_CAS(obj, old, desired, order1, order2)                      \
  atomic_compare_exchange_weak_explicit(obj, old, desired, order1, order2)

#define SSM_ATOMIC_FETCH_ADD(obj, int, order)                                  \
  atomic_fetch_add_explicit(obj, int, order)

#define SSM_ATOMIC_FETCH_SUB(obj, int, order)                                  \
  atomic_fetch_sub_explicit(obj, int, order)

#ifdef SSM_SMP_OPTIMIZATIONS
/* SMP stuff */
#define SSM_MAX_CORES 256

/* this function can be easily cached with static
                              variables, please do so!*/
ssm_u64 ssm_core_count() {
  long count = sysconf(_SC_NPROCESSORS_ONLN);
  return (count > 0) ? (int)count : 1;
}

/* this must return a number belonging to [0; ssm_core_count() ) */
ssm_u64 ssm_current_core_idx() { return sched_getcpu(); }
#endif

#endif
