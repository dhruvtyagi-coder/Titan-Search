#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <linux/stat.h>
#include <stdint.h>

#define BUF_SIZE (512 * 1024)
#define OUTBUF   (1024 * 1024)
#define PATH_MAX_LEN 4096
#define PAGE_SIZE (1 << 20) // 1MB per page

// -------- Linked Arena --------
typedef struct Page {
    char *data;
    size_t used;
    struct Page *next;
} Page;

static Page *global_pages = NULL;
static pthread_mutex_t arena_lock = PTHREAD_MUTEX_INITIALIZER;

// Thread-local current page
static __thread Page *local_page = NULL;

static char* arena_alloc(const char *path) {
    size_t len = strnlen(path, PATH_MAX_LEN - 1) + 1;

    if (!local_page || local_page->used + len >= PAGE_SIZE) {
        Page *p = malloc(sizeof(Page));
        if (!p) return NULL;

        p->data = aligned_alloc(64, PAGE_SIZE);
        p->used = 0;

        pthread_mutex_lock(&arena_lock);
        p->next = global_pages;
        global_pages = p;
        pthread_mutex_unlock(&arena_lock);

        local_page = p;
    }

    char *dest = local_page->data + local_page->used;
    memcpy(dest, path, len);
    local_page->used += len;

    return dest;
}

// -------- Queue --------
typedef struct {
    char **data;
    size_t head, tail, count, cap, active;
    int shutdown;
    pthread_mutex_t lock;
    pthread_cond_t ne, nf;
} Queue;

static Queue q;

static void queue_init(size_t cap) {
    q.data = malloc(sizeof(char*) * cap);
    q.cap = cap;
    pthread_mutex_init(&q.lock, NULL);
    pthread_cond_init(&q.ne, NULL);
    pthread_cond_init(&q.nf, NULL);
}

static void queue_push(char *p) {
    pthread_mutex_lock(&q.lock);

    while (q.count == q.cap && !q.shutdown)
        pthread_cond_wait(&q.nf, &q.lock);

    if (q.shutdown) {
        pthread_mutex_unlock(&q.lock);
        return;
    }

    q.data[q.tail] = p;
    q.tail = (q.tail + 1) % q.cap;
    q.count++;

    pthread_cond_signal(&q.ne);
    pthread_mutex_unlock(&q.lock);
}

static int queue_pop(char **out) {
    pthread_mutex_lock(&q.lock);

    while (q.count == 0 && !q.shutdown)
        pthread_cond_wait(&q.ne, &q.lock);

    if (q.shutdown && q.count == 0) {
        pthread_mutex_unlock(&q.lock);
        return 0;
    }

    *out = q.data[q.head];
    q.head = (q.head + 1) % q.cap;
    q.count--;
    q.active++;

    pthread_cond_signal(&q.nf);
    pthread_mutex_unlock(&q.lock);
    return 1;
}

static void worker_done() {
    pthread_mutex_lock(&q.lock);
    q.active--;

    if (q.active == 0 && q.count == 0) {
        q.shutdown = 1;
        pthread_cond_broadcast(&q.ne);
    }

    pthread_mutex_unlock(&q.lock);
}

// -------- Output --------
static pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;
static __thread char outbuf[OUTBUF];
static __thread size_t opos = 0;

static inline void flush_out() {
    if (!opos) return;
    pthread_mutex_lock(&print_lock);
    write(STDOUT_FILENO, outbuf, opos);
    pthread_mutex_unlock(&print_lock);
    opos = 0;
}

static inline void emit(const char *path, uint32_t len, uint64_t size, int64_t mtime) {
    size_t need = 20 + len + 1;
    if (opos + need > OUTBUF) flush_out();

    memcpy(outbuf + opos, &len, 4);
    memcpy(outbuf + opos + 4, &size, 8);
    memcpy(outbuf + opos + 12, &mtime, 8);
    memcpy(outbuf + opos + 20, path, len + 1);

    opos += need;
}

// -------- Scanner --------
static void scan(const char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) return;

    char *buf;
    posix_memalign((void**)&buf, 64, BUF_SIZE);

    size_t plen = strlen(path);

    while (1) {
        long n = syscall(SYS_getdents64, fd, buf, BUF_SIZE);
        if (n <= 0) break;

        for (long b = 0; b < n;) {
            struct linux_dirent64 {
                uint64_t ino; int64_t off;
                unsigned short reclen;
                unsigned char type;
                char name[];
            } *d = (void*)(buf + b);

            if (d->name[0]=='.' &&
               (d->name[1]==0 || (d->name[1]=='.' && d->name[2]==0))) {
                b += d->reclen;
                continue;
            }

            char full[PATH_MAX_LEN];
            size_t nlen = strlen(d->name);

            if (plen + nlen + 2 >= PATH_MAX_LEN) {
                b += d->reclen;
                continue;
            }

            memcpy(full, path, plen);
            full[plen] = '/';
            memcpy(full + plen + 1, d->name, nlen + 1);

            if (d->type == DT_DIR) {
                queue_push(arena_alloc(full));
            }
            else if (d->type == DT_REG) {
                struct statx stx;
                if (syscall(SYS_statx, AT_FDCWD, full,
                    AT_SYMLINK_NOFOLLOW,
                    STATX_SIZE | STATX_MTIME, &stx) == 0) {

                    emit(full, plen+nlen+1,
                         stx.stx_size,
                         stx.stx_mtime.tv_sec);
                }
            }
            else if (d->type == DT_UNKNOWN) {
                struct statx stx;
                if (syscall(SYS_statx, AT_FDCWD, full,
                    AT_SYMLINK_NOFOLLOW,
                    STATX_TYPE | STATX_SIZE | STATX_MTIME, &stx) == 0) {

                    if (S_ISDIR(stx.stx_mode))
                        queue_push(arena_alloc(full));
                    else if (S_ISREG(stx.stx_mode))
                        emit(full, plen+nlen+1,
                             stx.stx_size,
                             stx.stx_mtime.tv_sec);
                }
            }

            b += d->reclen;
        }
    }

    free(buf);
    close(fd);
}

// -------- Worker --------
static void* worker(void *arg) {
    char *p;

    while (queue_pop(&p)) {
        scan(p);
        worker_done();
    }

    flush_out();
    return NULL;
}

// -------- Main --------
int main(int argc, char **argv) {
    if (argc < 2) return 1;

    int threads = sysconf(_SC_NPROCESSORS_ONLN);
    if (threads < 2) threads = 2;

    queue_init(65536);
    queue_push(arena_alloc(argv[1]));

    pthread_t t[threads];
    for (int i = 0; i < threads; i++)
        pthread_create(&t[i], NULL, worker, NULL);

    for (int i = 0; i < threads; i++)
        pthread_join(t[i], NULL);

    return 0;
}
