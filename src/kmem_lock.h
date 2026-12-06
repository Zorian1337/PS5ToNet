#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Call first thing in main() before spawning worker threads. */
void kmem_lock_enable(void);
void kmem_lock(void);
void kmem_unlock(void);

#ifdef __cplusplus
}
#endif
