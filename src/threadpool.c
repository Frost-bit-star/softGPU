#include "sg_threadpool.h"
#include <stdlib.h>
#include <unistd.h>

static void *worker(void *arg) {
    SGThreadPool *p = (SGThreadPool *)arg;
    for (;;) {
        pthread_mutex_lock(&p->mutex);
        while (!p->queue_head && !p->shutdown)
            pthread_cond_wait(&p->cond, &p->mutex);
        if (p->shutdown && !p->queue_head) {
            pthread_mutex_unlock(&p->mutex);
            break;
        }
        SGJob *job = p->queue_head;
        if (job) {
            p->queue_head = job->next;
            if (!p->queue_head) p->queue_tail = NULL;
            p->active_jobs++;
        }
        pthread_mutex_unlock(&p->mutex);

        if (job) {
            job->fn(job->data, job->tile_x, job->tile_y, NULL);
            free(job);
            pthread_mutex_lock(&p->mutex);
            p->active_jobs--;
            if (p->active_jobs == 0 && !p->queue_head)
                pthread_cond_broadcast(&p->done_cond);
            pthread_mutex_unlock(&p->mutex);
        }
    }
    return NULL;
}

SGThreadPool *sg_threadpool_create(int threads) {
    if (threads < 1) threads = 1;
    SGThreadPool *pool = (SGThreadPool *)calloc(1, sizeof(SGThreadPool));
    pool->thread_count = threads;
    pool->threads = (pthread_t *)malloc(threads * sizeof(pthread_t));
    pool->queue_head = NULL;
    pool->queue_tail = NULL;
    pool->shutdown = 0;
    pool->active_jobs = 0;
    pthread_mutex_init(&pool->mutex, NULL);
    pthread_cond_init(&pool->cond, NULL);
    pthread_cond_init(&pool->done_cond, NULL);

    for (int i = 0; i < threads; i++)
        pthread_create(&pool->threads[i], NULL, worker, pool);

    return pool;
}

void sg_threadpool_destroy(SGThreadPool *pool) {
    if (!pool) return;
    pthread_mutex_lock(&pool->mutex);
    pool->shutdown = 1;
    pthread_cond_broadcast(&pool->cond);
    pthread_mutex_unlock(&pool->mutex);
    for (int i = 0; i < pool->thread_count; i++)
        pthread_join(pool->threads[i], NULL);
    free(pool->threads);
    pthread_mutex_destroy(&pool->mutex);
    pthread_cond_destroy(&pool->cond);
    pthread_cond_destroy(&pool->done_cond);
    free(pool);
}

void sg_threadpool_submit(SGThreadPool *pool, SGJobFn fn, void *data, int tile_x, int tile_y) {
    SGJob *job = (SGJob *)calloc(1, sizeof(SGJob));
    job->fn = fn;
    job->data = data;
    job->tile_x = tile_x;
    job->tile_y = tile_y;
    job->next = NULL;
    pthread_mutex_lock(&pool->mutex);
    if (pool->queue_tail)
        pool->queue_tail->next = job;
    else
        pool->queue_head = job;
    pool->queue_tail = job;
    pthread_cond_signal(&pool->cond);
    pthread_mutex_unlock(&pool->mutex);
}

void sg_threadpool_wait(SGThreadPool *pool) {
    pthread_mutex_lock(&pool->mutex);
    while (pool->queue_head || pool->active_jobs > 0)
        pthread_cond_wait(&pool->done_cond, &pool->mutex);
    pthread_mutex_unlock(&pool->mutex);
}

int sg_threadpool_cpu_count(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : 4;
}
