#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "skiplist.h"

// -- user code --

int NumberListCompare(void *a, void *b)
{
    int _a = *(int *)a;
    int _b = *(int *)b;

    return _a - _b;
}

const char *NumberList_ItemToString(void *data)
{
    int _data = *(int *)data;

    static char buff[32];

    snprintf(buff, sizeof(buff), "%d", _data);

    return buff;
}

struct KVP
{
    int k, v;
};

typedef struct KVP KVP;

const char *KVPList_ToString(void *data)
{
    struct KVP _data = *(struct KVP *)data;

    static char buff[32];

    snprintf(buff, sizeof(buff), "{%d,%d}", _data.k, _data.v);

    return buff;
}

int KVCompare(void *a, void *b)
{
    struct KVP _a = *(struct KVP *)a;
    struct KVP _b = *(struct KVP *)b;

    return _a.k - _b.k;
}

struct timespec diff_timespec(const struct timespec *time1,
                              const struct timespec *time0)
{
    struct timespec diff = {
        .tv_sec = time1->tv_sec - time0->tv_sec,
        .tv_nsec = time1->tv_nsec - time0->tv_nsec,
    };

    if (diff.tv_nsec < 0)
    {
        diff.tv_nsec += 1000000000; // nsec/sec
        diff.tv_sec--;
    }

    return diff;
}


// ---------------------- MY DynamicArray Type -------------------
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>

#define ListDef(TYPE)                                                     \
    typedef struct ListOf##TYPE                                           \
    {                                                                     \
        TYPE *items;                                                      \
        ssize_t count, cap;                                               \
    } ListOf##TYPE;                                                       \
    void TYPE##_ListPush(ListOf##TYPE *list, TYPE item);                  \
    TYPE TYPE##_ListPop(ListOf##TYPE *list);                              \
    void TYPE##_ListRemoveAt(ListOf##TYPE *list, size_t idx);             \
    void TYPE##_ListInsertAt(ListOf##TYPE *list, size_t idx, TYPE value); \
    size_t TYPE##_ListLength(ListOf##TYPE *list);                         \
    void TYPE##_ListFree(ListOf##TYPE *list);                             \
    TYPE *TYPE##_ListAt(ListOf##TYPE *list, size_t idx)

#define ListImpl(TYPE)                                                            \
    void TYPE##_ListPush(ListOf##TYPE *list, TYPE item)                           \
    {                                                                             \
        if (list->count >= list->cap)                                             \
        {                                                                         \
            list->cap = list->cap ? list->cap * 2 : 4;                            \
            list->items = (TYPE *)realloc(list->items, list->cap * sizeof(TYPE)); \
            assert(list->items);                                                  \
        }                                                                         \
        list->items[list->count++] = item;                                        \
    }                                                                             \
                                                                                  \
    TYPE TYPE##_ListPop(ListOf##TYPE *list)                                       \
    {                                                                             \
        assert(list->count > 0);                                                  \
        return list->items[--list->count];                                        \
    }                                                                             \
                                                                                  \
    void TYPE##_ListRemoveAt(ListOf##TYPE *list, size_t idx)                      \
    {                                                                             \
        assert(idx < list->count);                                                \
        for (size_t i = idx; i < list->count - 1; ++i)                            \
        {                                                                         \
            list->items[i] = list->items[i + 1];                                  \
        }                                                                         \
        --list->count;                                                            \
    }                                                                             \
                                                                                  \
    void TYPE##_ListInsertAt(ListOf##TYPE *list, size_t idx, TYPE value)          \
    {                                                                             \
        assert(idx <= list->count);                                               \
        if (list->count >= list->cap)                                             \
        {                                                                         \
            list->cap = list->cap ? list->cap * 2 : 4;                            \
            list->items = (TYPE *)realloc(list->items, list->cap * sizeof(TYPE)); \
            assert(list->items);                                                  \
        }                                                                         \
        for (size_t i = list->count; i > idx; --i)                                \
        {                                                                         \
            list->items[i] = list->items[i - 1];                                  \
        }                                                                         \
        list->items[idx] = value;                                                 \
        ++list->count;                                                            \
    }                                                                             \
                                                                                  \
    size_t TYPE##_ListLength(ListOf##TYPE *list)                                  \
    {                                                                             \
        return list->count;                                                       \
    }                                                                             \
                                                                                  \
    void TYPE##_ListFree(ListOf##TYPE *list)                                      \
    {                                                                             \
        free(list->items);                                                        \
        list->items = NULL;                                                       \
        list->count = list->cap = 0;                                              \
    }                                                                             \
    TYPE *TYPE##_ListAt(ListOf##TYPE *list, size_t idx)                           \
    {                                                                             \
        assert(idx < list->count);                                                \
        return &list->items[idx];                                                 \
    }                                                                             \
    TYPE *TYPE##_ListAtRef(ListOf##TYPE *list, size_t idx)                        \
    {                                                                             \
        assert(idx < list->count);                                                \
        return &list->items[idx];                                                 \
    }



ListDef(KVP);
ListImpl(KVP)

    int main()
{
    srand(time(0));

#define AMOUNT_OF_ITEMS 10000000
#define LOOPS 1000
    ;

    char fnamebuf[1024] = {0};

    snprintf(fnamebuf, sizeof(fnamebuf), "test_%d_items_%d_loops.csv",
             AMOUNT_OF_ITEMS, LOOPS);

    FILE *results_out = fopen(fnamebuf, "w+");

    if (!results_out)
    {
        perror("fopen");
        return 1;
    }

    fprintf(results_out, "looking for,array,skip list\n");

    // #define AMOUNT_OF_ITEMS 1000
    printf("loading %d items\n", AMOUNT_OF_ITEMS);

    SkipList test_list;
    SkipList_Init(&test_list, KVCompare);
    for (size_t i = 0; i < 10000000; i++)
    {
        struct KVP *v = malloc(sizeof(struct KVP));
        v->k = i;
        v->v = rand();

        SkipList_Insert(&test_list, v);
    }

    ListOfKVP kvpList = {0};

    for (size_t i = 0; i < AMOUNT_OF_ITEMS; i++)
    {
        KVP_ListPush(&kvpList, (KVP){.k = i, .v = rand()});
    }

    struct KVP findme = {.k = AMOUNT_OF_ITEMS - 1};

MORE_TESTS:;

    struct
    {
        struct timespec array_list_worst_case[LOOPS];
        struct timespec skip_list_worst_case[LOOPS];
    } test_res = {0};

    printf("starting test...\n");

    for (size_t loop = 0; loop < LOOPS; loop++)
    {
        /* code */

        // -------------------- skip list --------------------

        struct timespec start = {0}, end = {0};
        clock_gettime(CLOCK_MONOTONIC, &start);
        SkipList_Contains(&test_list, &findme);
        clock_gettime(CLOCK_MONOTONIC, &end);
        struct timespec diff = diff_timespec(&end, &start);
        test_res.skip_list_worst_case[loop] = diff;
        // printf("SkipList_Contains: %d in %lu.%ld ns\n", has, diff.tv_sec, diff.tv_nsec);

        // -------------------- Dynamic Array List ---------------

        clock_gettime(CLOCK_MONOTONIC, &start);
        for (size_t i = 0; i < KVP_ListLength(&kvpList); i++)
        {
            if (kvpList.items[i].k == findme.k)
                break;
        }
        clock_gettime(CLOCK_MONOTONIC, &end);
        diff = diff_timespec(&end, &start);
        test_res.array_list_worst_case[loop] = diff;
        // printf("ArrayList_LinearSearch_WorstCase: %d in %lu.%ld ns\n", has, diff.tv_sec, diff.tv_nsec);
    }

    long avg_skip = 0;
    long avg_array = 0;

    for (size_t i = 0; i < LOOPS; i++)
    {
        avg_array += test_res.array_list_worst_case[i].tv_nsec;
        avg_skip += test_res.skip_list_worst_case[i].tv_nsec;
    }

    avg_array = avg_array / LOOPS;
    avg_skip = avg_skip / LOOPS;
    printf("%d loops, looking for %d \\ %d\n\tarray: %lu ns\n\tskip : %lu ns\n",
           LOOPS, findme.k, AMOUNT_OF_ITEMS, avg_array, avg_skip);

    // looking for,array,skip list
    fprintf(results_out, "%d,%lu,%lu\n", findme.k, avg_array, avg_skip);

    findme.k /= 2;

    if (1 > findme.k)
        goto DONE;
    goto MORE_TESTS;

DONE:;
    fclose(results_out);
    return 0;
}