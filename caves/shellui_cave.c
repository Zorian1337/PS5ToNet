/* Position-independent hook cave for SceShellUI (Sce.Vsh.DiscordAccessor.dll.sprx).
 * Adapted from gotay2423-sys/ps5-discord-ng for ps5-udpvoice.
 * Compiled freestanding with prospero-clang -O2 -fPIC -ffreestanding -nostdlib.
 */
#include <stddef.h>
#include <stdint.h>

typedef void *(*fn_mono_domain_get)(void);
typedef void *(*fn_mono_string_new)(void *domain, const char *text);
typedef void (*fn_mono_gc_wbarrier)(void *ptr, void *value);
typedef void *(*fn_get_avail_orig)(void *self, void *arg1);
typedef void (*fn_on_np_state)(void *self);

struct shellui_ctx {
    uint64_t magic;                 /* 0x00: "UDPVSH01" */
    uint64_t da_base;               /* 0x08: Sce.Vsh.DiscordAccessor.dll.sprx base */
    uint64_t mono_domain_get;       /* 0x10 */
    uint64_t mono_string_new;       /* 0x18 */
    uint64_t mono_gc_wbarrier;      /* 0x20 */
    uint64_t orig_get_avail_tramp;  /* 0x28: trampoline to GetAvailabilityInfo */
    uint64_t fn_on_np_state;        /* 0x30: onNpStateChangedAction */

    /* Runtime state / counters */
    uint64_t last_accessor;         /* 0x38 */
    uint64_t started_accessor;      /* 0x40 */
    uint64_t cnt_is_signin;         /* 0x48 */
    uint64_t cnt_check_avail;       /* 0x50 */
    uint64_t cnt_get_avail;         /* 0x58 */
    uint64_t cnt_get_token;         /* 0x60 */

    /* Mode flags */
    uint32_t csus_is_dword;         /* 0x68: 0 = <=13.20 (1B bool), 1 = >=13.40 (4B RestrictedStatus) */
    uint32_t reserved;              /* 0x6c */

    /* Placeholder token strings */
    char token[256];                /* 0x70 */
    char token_type[32];            /* 0x170 */
};

_Static_assert(offsetof(struct shellui_ctx, csus_is_dword) == 0x68, "shellui_ctx csus_is_dword offset");
_Static_assert(offsetof(struct shellui_ctx, token) == 0x70, "shellui_ctx token offset");
_Static_assert(offsetof(struct shellui_ctx, token_type) == 0x170, "shellui_ctx token_type offset");

__attribute__((section(".ctx"), used))
volatile struct shellui_ctx g_ctx;

static inline void force_avail_fields(void *self) {
    uint8_t *p = (uint8_t *)self;
    if (!p) return;
    g_ctx.last_accessor = (uint64_t)p;
    *(uint8_t *)(p + 0x1b4) = 1;  /* server-config feature window open */
    *(int32_t *)(p + 0x1b8) = 0;  /* country-config result OK */
    *(uint8_t *)(p + 0x1bc) = 1;  /* IsAvailableAccountLink = true */
    *(int32_t *)(p + 0x1c0) = 0;  /* account-link result OK */
    *(uint8_t *)(p + 0x1c4) = 1;  /* IsAccountLinked = true */
    *(int32_t *)(p + 0x1c8) = 0;  /* restriction result OK */
    if (g_ctx.csus_is_dword)
        *(int32_t *)(p + 0x1cc) = 0; /* RestrictedStatus.NoRestrictions */
    else
        *(uint8_t *)(p + 0x1cc) = 0; /* communicationSuspensionRestricted = false */
}

static inline void maybe_autostart(void *self) {
    if (!self || !g_ctx.fn_on_np_state) return;
    uint8_t *p = (uint8_t *)self;
    if (g_ctx.started_accessor != (uint64_t)p && *(int32_t *)(p + 0x1a0) == -1) {
        g_ctx.started_accessor = (uint64_t)p;
        fn_on_np_state trigger = (fn_on_np_state)g_ctx.fn_on_np_state;
        trigger(self);
    }
}

__attribute__((used))
uint8_t hook_is_signin(void *self) {
    if (self) g_ctx.last_accessor = (uint64_t)self;
    g_ctx.cnt_is_signin++;
    return 1;
}

__attribute__((used))
uint8_t hook_check_avail(void *self, void *cancel_tok) {
    (void)cancel_tok;
    g_ctx.cnt_check_avail++;
    force_avail_fields(self);
    return 1;
}

__attribute__((used))
void *hook_get_avail(void *self, void *arg1) {
    g_ctx.cnt_get_avail++;
    force_avail_fields(self);
    maybe_autostart(self);
    fn_get_avail_orig orig = (fn_get_avail_orig)g_ctx.orig_get_avail_tramp;
    if (!orig) return 0;
    return orig(self, arg1);
}

__attribute__((used))
void hook_keep_alive(void *self) {
    force_avail_fields(self);
    maybe_autostart(self);
}

__attribute__((used))
void hook_get_token(void *self, void *cancel_tok) {
    (void)cancel_tok;
    g_ctx.cnt_get_token++;
    if (!self) return;
    g_ctx.last_accessor = (uint64_t)self;

    fn_mono_domain_get dom_get = (fn_mono_domain_get)g_ctx.mono_domain_get;
    fn_mono_string_new str_new = (fn_mono_string_new)g_ctx.mono_string_new;
    fn_mono_gc_wbarrier wb     = (fn_mono_gc_wbarrier)g_ctx.mono_gc_wbarrier;

    /* All three must be configured before we can build managed strings safely. */
    if (!dom_get || !str_new || !wb) return;

    void *dom = dom_get();
    void *m_tok  = str_new(dom, (const char *)g_ctx.token);
    void *m_type = str_new(dom, (const char *)g_ctx.token_type);

    uint8_t *p = (uint8_t *)self;
    wb(p + 0xb0, m_tok);
    wb(p + 0xb8, m_type);

    /* Far-future UTC DateTime (2099-01-01T00:00:00Z, kind=Utc bit 62 set) */
    *(uint64_t *)(p + 0x1a8) = 0x4931257c3a820000ULL;
    *(int32_t  *)(p + 0x1a0) = 0;
}
