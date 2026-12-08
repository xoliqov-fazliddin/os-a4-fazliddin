#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROCESSES 50
#define MAX_TIME_VALUE 1000000
#define INPUT_SIZE 128

typedef struct {
    int id;
    int arrival;
    int burst;
    int priority;
    int remaining;
    long long first_start;
    long long completion;
} Process;

typedef struct {
    int process_index; /* -1 means the CPU is idle. */
    long long start;
    long long end;
} Segment;

typedef struct {
    Segment *items;
    size_t count;
    size_t capacity;
} SegmentList;

typedef enum {
    POLICY_FCFS,
    POLICY_SJF,
    POLICY_PRIORITY
} Policy;

typedef struct {
    int values[MAX_PROCESSES + 1];
    int head;
    int tail;
    int count;
} ReadyQueue;

static bool read_integer(const char *prompt, int minimum, int maximum, int *value)
{
    char line[INPUT_SIZE];

    for (;;) {
        char *end = NULL;
        long parsed;

        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL) {
            return false;
        }

        errno = 0;
        parsed = strtol(line, &end, 10);
        if (end == line || errno == ERANGE || parsed < minimum || parsed > maximum) {
            printf("Qiymat %d dan %d gacha bo'lgan butun son bo'lishi kerak.\n",
                   minimum, maximum);
            continue;
        }

        while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') {
            ++end;
        }
        if (*end != '\0') {
            printf("Faqat bitta butun son kiriting.\n");
            continue;
        }

        *value = (int)parsed;
        return true;
    }
}

static bool append_segment(SegmentList *segments, int process_index,
                           long long start, long long end)
{
    if (segments->count == segments->capacity) {
        size_t new_capacity = segments->capacity == 0 ? 64 : segments->capacity * 2;
        Segment *new_items;

        if (new_capacity < segments->capacity ||
            new_capacity > ((size_t)-1) / sizeof *segments->items) {
            fprintf(stderr, "Xatolik: Gantt jadvali hajmi juda katta.\n");
            return false;
        }
        new_items = realloc(segments->items, new_capacity * sizeof *segments->items);
        if (new_items == NULL) {
            fprintf(stderr, "Xatolik: Gantt jadvali uchun xotira ajratilmadi.\n");
            return false;
        }
        segments->items = new_items;
        segments->capacity = new_capacity;
    }

    segments->items[segments->count].process_index = process_index;
    segments->items[segments->count].start = start;
    segments->items[segments->count].end = end;
    ++segments->count;
    return true;
}

static int compare_candidate(const Process *candidate, const Process *current,
                            Policy policy)
{
    /* SJF uses the shortest burst; Priority uses the smallest priority value.
       Equal keys are resolved by arrival time, then by input order. */
    if (policy == POLICY_SJF && candidate->burst != current->burst) {
        return candidate->burst < current->burst;
    }
    if (policy == POLICY_PRIORITY && candidate->priority != current->priority) {
        return candidate->priority < current->priority;
    }
    if (candidate->arrival != current->arrival) {
        return candidate->arrival < current->arrival;
    }
    return candidate->id < current->id;
}

static bool run_non_preemptive(const Process input[], int count, Policy policy,
                               SegmentList *segments,
                               Process result[])
{
    bool completed[MAX_PROCESSES] = { false };
    long long time = 0;
    int finished = 0;
    int i;

    for (i = 0; i < count; ++i) {
        result[i] = input[i];
        result[i].remaining = input[i].burst;
        result[i].first_start = -1;
        result[i].completion = -1;
    }

    while (finished < count) {
        int selected = -1;

        for (i = 0; i < count; ++i) {
            if (!completed[i] && (long long)result[i].arrival <= time &&
                (selected == -1 || compare_candidate(&result[i], &result[selected], policy))) {
                selected = i;
            }
        }

        /* If nobody has arrived yet, record the idle interval and jump ahead. */
        if (selected == -1) {
            int next_arrival = INT_MAX;
            for (i = 0; i < count; ++i) {
                if (!completed[i] && result[i].arrival < next_arrival) {
                    next_arrival = result[i].arrival;
                }
            }
            if (next_arrival == INT_MAX) {
                break;
            }
            if (!append_segment(segments, -1, time, next_arrival)) {
                return false;
            }
            time = next_arrival;
            continue;
        }

        result[selected].first_start = time;
        if (!append_segment(segments, selected, time, time + result[selected].burst)) {
            return false;
        }
        time += result[selected].burst;
        result[selected].completion = time;
        result[selected].remaining = 0;
        completed[selected] = true;
        ++finished;
    }

    return true;
}

static void queue_push(ReadyQueue *queue, int process_index)
{
    queue->values[queue->tail] = process_index;
    queue->tail = (queue->tail + 1) % (MAX_PROCESSES + 1);
    ++queue->count;
}

static int queue_pop(ReadyQueue *queue)
{
    int process_index = queue->values[queue->head];
    queue->head = (queue->head + 1) % (MAX_PROCESSES + 1);
    --queue->count;
    return process_index;
}

static void enqueue_arrivals(const Process processes[], int count, bool queued[],
                             ReadyQueue *queue, long long time, int running_index)
{
    int i;
    for (i = 0; i < count; ++i) {
        if (i != running_index && processes[i].remaining > 0 && !queued[i] &&
            (long long)processes[i].arrival <= time) {
            queue_push(queue, i);
            queued[i] = true;
        }
    }
}

static bool run_round_robin(const Process input[], int count, int quantum,
                            SegmentList *segments,
                            Process result[])
{
    ReadyQueue queue = { { 0 }, 0, 0, 0 };
    bool queued[MAX_PROCESSES] = { false };
    long long time = 0;
    int finished = 0;
    int i;

    for (i = 0; i < count; ++i) {
        result[i] = input[i];
        result[i].remaining = input[i].burst;
        result[i].first_start = -1;
        result[i].completion = -1;
    }

    enqueue_arrivals(result, count, queued, &queue, time, -1);
    while (finished < count) {
        int selected;
        int slice;

        if (queue.count == 0) {
            int next_arrival = INT_MAX;
            for (i = 0; i < count; ++i) {
                if (result[i].remaining > 0 && result[i].arrival < next_arrival) {
                    next_arrival = result[i].arrival;
                }
            }
            if (next_arrival == INT_MAX) {
                break;
            }
            if (time < next_arrival) {
                if (!append_segment(segments, -1, time, next_arrival)) {
                    return false;
                }
                time = next_arrival;
            }
            enqueue_arrivals(result, count, queued, &queue, time, -1);
        }

        selected = queue_pop(&queue);
        queued[selected] = false;
        if (result[selected].first_start == -1) {
            result[selected].first_start = time;
        }

        slice = result[selected].remaining < quantum ? result[selected].remaining : quantum;
        if (!append_segment(segments, selected, time, time + slice)) {
            return false;
        }
        time += slice;
        result[selected].remaining -= slice;

        /* New arrivals join the ready queue before the preempted process returns. */
        enqueue_arrivals(result, count, queued, &queue, time, selected);
        if (result[selected].remaining > 0) {
            queue_push(&queue, selected);
            queued[selected] = true;
        } else {
            result[selected].completion = time;
            ++finished;
        }
    }

    return true;
}

static void print_gantt(const char *title, const SegmentList *segments,
                        const Process processes[])
{
    size_t i;
    printf("\n=== %s ===\nGantt: ", title);
    for (i = 0; i < segments->count; ++i) {
        if (segments->items[i].process_index == -1) {
            printf("[IDLE %lld-%lld]", segments->items[i].start, segments->items[i].end);
        } else {
            printf("[P%d %lld-%lld]", processes[segments->items[i].process_index].id,
                   segments->items[i].start, segments->items[i].end);
        }
        if (i + 1 < segments->count) {
            printf(" -> ");
        }
    }
    printf("\n");
}

static void print_metrics(const Process processes[], int count)
{
    long long total_waiting = 0;
    long long total_turnaround = 0;
    long long total_response = 0;
    int i;

    printf("Jarayon | Kelish | Burst | Ustuvorlik | Kutish | Aylanish | Javob | Tugash\n");
    printf("--------|--------|-------|------------|--------|----------|-------|-------\n");
    for (i = 0; i < count; ++i) {
        /* Turnaround = completion - arrival; waiting excludes CPU burst time. */
        long long turnaround = processes[i].completion - processes[i].arrival;
        long long waiting = turnaround - processes[i].burst;
        long long response = processes[i].first_start - processes[i].arrival;

        total_waiting += waiting;
        total_turnaround += turnaround;
        total_response += response;
        printf("P%-6d | %-6d | %-5d | %-10d | %-6lld | %-8lld | %-5lld | %-6lld\n",
               processes[i].id, processes[i].arrival, processes[i].burst,
               processes[i].priority, waiting, turnaround, response,
               processes[i].completion);
    }
    printf("O'rtacha kutish: %.2f | aylanish: %.2f | javob: %.2f\n",
           (double)total_waiting / count,
           (double)total_turnaround / count,
           (double)total_response / count);
}

static void show_non_preemptive(const char *title, const Process input[], int count,
                                Policy policy)
{
    Process result[MAX_PROCESSES];
    SegmentList segments = { NULL, 0, 0 };

    if (!run_non_preemptive(input, count, policy, &segments, result)) {
        free(segments.items);
        return;
    }
    print_gantt(title, &segments, result);
    print_metrics(result, count);
    free(segments.items);
}

static void show_round_robin(const Process input[], int count, int quantum)
{
    Process result[MAX_PROCESSES];
    SegmentList segments = { NULL, 0, 0 };

    if (!run_round_robin(input, count, quantum, &segments, result)) {
        free(segments.items);
        return;
    }
    print_gantt("Round Robin", &segments, result);
    print_metrics(result, count);
    free(segments.items);
}

int main(void)
{
    Process processes[MAX_PROCESSES];
    int count;
    int quantum;
    int i;

    printf("Protsessor rejalashtirish simulyatori\n");
    printf("FCFS, SJF, Priority va Round Robin algoritmlari\n\n");

    if (!read_integer("Jarayonlar soni (1-50): ", 1, MAX_PROCESSES, &count)) {
        fprintf(stderr, "Kiritish yakunlandi.\n");
        return EXIT_FAILURE;
    }

    for (i = 0; i < count; ++i) {
        char prompt[64];
        processes[i].id = i + 1;

        (void)snprintf(prompt, sizeof prompt, "P%d kelish vaqti (0 yoki undan katta): ", i + 1);
        if (!read_integer(prompt, 0, MAX_TIME_VALUE, &processes[i].arrival)) {
            fprintf(stderr, "Kiritish yakunlandi.\n");
            return EXIT_FAILURE;
        }
        (void)snprintf(prompt, sizeof prompt, "P%d bajarilish vaqti (1 yoki undan katta): ", i + 1);
        if (!read_integer(prompt, 1, MAX_TIME_VALUE, &processes[i].burst)) {
            fprintf(stderr, "Kiritish yakunlandi.\n");
            return EXIT_FAILURE;
        }
        (void)snprintf(prompt, sizeof prompt, "P%d ustuvorligi (kichik raqam = yuqori): ", i + 1);
        if (!read_integer(prompt, 0, MAX_TIME_VALUE, &processes[i].priority)) {
            fprintf(stderr, "Kiritish yakunlandi.\n");
            return EXIT_FAILURE;
        }
    }

    if (!read_integer("Round Robin vaqt kvanti (1 yoki undan katta): ", 1,
                      MAX_TIME_VALUE, &quantum)) {
        fprintf(stderr, "Kiritish yakunlandi.\n");
        return EXIT_FAILURE;
    }

    show_non_preemptive("FCFS", processes, count, POLICY_FCFS);
    show_non_preemptive("SJF (uzilishsiz)", processes, count, POLICY_SJF);
    show_non_preemptive("Priority (uzilishsiz)", processes, count, POLICY_PRIORITY);
    show_round_robin(processes, count, quantum);
    return EXIT_SUCCESS;
}
