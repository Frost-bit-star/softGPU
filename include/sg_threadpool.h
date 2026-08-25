#ifndef SG_THREADPOOL_H
#define SG_THREADPOOL_H

#include <pthread.h>

typedef void (*SGJobFn)(void *data, int tile_x, int tile_y, void *user_data);

typedef struct SGJob {
    SGJobFn  fn;
    void    *data;
    int      tile_x;
    int      tile_y;
    struct SGJob *next;
} SGJob;

typedef struct {
    pthread_t       *threads;
    int              thread_count;
    SGJob           *queue_head;
    SGJob           *queue_tail;
    pthread_mutex_t  mutex;
    pthread_cond_t   cond;
    int              shutdown;
    int              active_jobs;
    pthread_cond_t   done_cond;
} SGThreadPool;

SGThreadPool *sg_threadpool_create(int threads);
void          sg_threadpool_destroy(SGThreadPool *pool);
void          sg_threadpool_submit(SGThreadPool *pool, SGJobFn fn, void *data, int tile_x, int tile_y);
void          sg_threadpool_wait(SGThreadPool *pool);
int           sg_threadpool_cpu_count(void);

#endif
