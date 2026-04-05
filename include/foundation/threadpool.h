#pragma once

#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <pthread.h>

/*
 * FdnThreadPool
 *
 * A fixed-size thread pool that executes submitted work items.
 * Uses pthreads and a simple ring-buffer task queue.
 *
 * Example:
 *
 *   FdnThreadPool pool;
 *   fdn_threadpool_init(&pool, 4);          // 4 worker threads
 *
 *   fdn_threadpool_submit(&pool, my_func, my_arg);
 *   fdn_threadpool_submit(&pool, my_func2, my_arg2);
 *
 *   fdn_threadpool_wait(&pool);             // block until all tasks finish
 *   fdn_threadpool_free(&pool);             // join threads, release memory
 */

typedef void (*FdnTaskFn)(void *arg);

typedef struct {
    FdnTaskFn  fn;
    void      *arg;
} FdnTask;

typedef struct {
    pthread_t       *threads;
    size_t           thread_count;

    FdnTask         *queue;
    size_t           queue_cap;
    size_t           queue_head;
    size_t           queue_tail;
    size_t           queue_len;

    size_t           active_count;  /* tasks currently being executed */

    pthread_mutex_t  mutex;
    pthread_cond_t   work_available;
    pthread_cond_t   work_done;
    bool             stop;
} FdnThreadPool;

static void *_fdn_threadpool_worker(void *arg)
{
    FdnThreadPool *pool = (FdnThreadPool *)arg;

    for (;;)
    {
        FdnTask task;

        pthread_mutex_lock(&pool->mutex);
        while (pool->queue_len == 0 && !pool->stop)
            pthread_cond_wait(&pool->work_available, &pool->mutex);

        if (pool->stop && pool->queue_len == 0)
        {
            pthread_mutex_unlock(&pool->mutex);
            return NULL;
        }

        task = pool->queue[pool->queue_head];
        pool->queue_head = (pool->queue_head + 1) % pool->queue_cap;
        pool->queue_len--;
        pool->active_count++;
        pthread_mutex_unlock(&pool->mutex);

        task.fn(task.arg);

        pthread_mutex_lock(&pool->mutex);
        pool->active_count--;
        if (pool->queue_len == 0 && pool->active_count == 0)
            pthread_cond_signal(&pool->work_done);
        pthread_mutex_unlock(&pool->mutex);
    }
}

/* Initialise pool with thread_count worker threads. Queue starts at 256. */
static inline bool fdn_threadpool_init(FdnThreadPool *pool, size_t thread_count)
{
    memset(pool, 0, sizeof(*pool));

    pool->queue_cap = 256;
    pool->queue = (FdnTask *)malloc(sizeof(FdnTask) * pool->queue_cap);
    if (!pool->queue) return false;

    pool->threads = (pthread_t *)malloc(sizeof(pthread_t) * thread_count);
    if (!pool->threads) { free(pool->queue); return false; }

    pthread_mutex_init(&pool->mutex, NULL);
    pthread_cond_init(&pool->work_available, NULL);
    pthread_cond_init(&pool->work_done, NULL);

    pool->thread_count = thread_count;
    for (size_t i = 0; i < thread_count; i++)
        pthread_create(&pool->threads[i], NULL, _fdn_threadpool_worker, pool);

    return true;
}

/* Submit a task. Grows the queue if full. Returns false on OOM. */
static inline bool fdn_threadpool_submit(FdnThreadPool *pool, FdnTaskFn fn, void *arg)
{
    pthread_mutex_lock(&pool->mutex);

    if (pool->queue_len == pool->queue_cap)
    {
        size_t new_cap = pool->queue_cap * 2;
        FdnTask *new_queue = (FdnTask *)malloc(sizeof(FdnTask) * new_cap);
        if (!new_queue)
        {
            pthread_mutex_unlock(&pool->mutex);
            return false;
        }
        /* Linearise the ring buffer into the new allocation. */
        for (size_t i = 0; i < pool->queue_len; i++)
            new_queue[i] = pool->queue[(pool->queue_head + i) % pool->queue_cap];
        free(pool->queue);
        pool->queue      = new_queue;
        pool->queue_cap  = new_cap;
        pool->queue_head = 0;
        pool->queue_tail = pool->queue_len;
    }

    pool->queue[pool->queue_tail] = (FdnTask){ .fn = fn, .arg = arg };
    pool->queue_tail = (pool->queue_tail + 1) % pool->queue_cap;
    pool->queue_len++;

    pthread_cond_signal(&pool->work_available);
    pthread_mutex_unlock(&pool->mutex);
    return true;
}

/* Block until all submitted tasks have completed. */
static inline void fdn_threadpool_wait(FdnThreadPool *pool)
{
    pthread_mutex_lock(&pool->mutex);
    while (pool->queue_len > 0 || pool->active_count > 0)
        pthread_cond_wait(&pool->work_done, &pool->mutex);
    pthread_mutex_unlock(&pool->mutex);
}

/* Signal all threads to stop, join them, and free resources. */
static inline void fdn_threadpool_free(FdnThreadPool *pool)
{
    pthread_mutex_lock(&pool->mutex);
    pool->stop = true;
    pthread_cond_broadcast(&pool->work_available);
    pthread_mutex_unlock(&pool->mutex);

    for (size_t i = 0; i < pool->thread_count; i++)
        pthread_join(pool->threads[i], NULL);

    pthread_mutex_destroy(&pool->mutex);
    pthread_cond_destroy(&pool->work_available);
    pthread_cond_destroy(&pool->work_done);

    free(pool->threads);
    free(pool->queue);
    memset(pool, 0, sizeof(*pool));
}
