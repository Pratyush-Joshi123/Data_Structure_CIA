/*
 * CampusAssist - Campus Management System (Single-File Version)
 * Course: BTCS323 - Foundations of Data Structures
 *
 * Data Structures Used (Strictly from Syllabus):
 *  1. Hash Table with Separate Chaining (Singly Linked List) -> Student & Book lookup O(1) avg
 *  2. Singly Linked List -> Active Borrow Records & Master Complaint List
 *  3. Queue (Linked List) -> Book Reservation Waiting List (FIFO)
 *  4. Priority Queue (Max-Heap) -> Pending Complaints (Priority + FIFO tie-breaker)
 *  5. Binary Search Tree (BST) & Heap Sort -> Comparative Performance Study & Sorted Reports
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define HASH_SIZE 53
#define MAX_HEAP  500

/* ===================== 1. DATA STRUCTURES ===================== */

typedef struct {
    int id;
    char name[50];
    char dept[20];
    int sem;
    float cgpa;
} Student;

typedef struct StudentNode {
    Student data;
    struct StudentNode *next;
} StudentNode;

/* Queue Node for Book Reservation Waiting List (FIFO) */
typedef struct ResNode {
    int student_id;
    struct ResNode *next;
} ResNode;

typedef struct {
    ResNode *front;
    ResNode *rear;
    int count;
} ResQueue;

typedef struct {
    int id;
    char title[70];
    char author[50];
    int total_copies;
    int available_copies;
    ResQueue waitlist;
} Book;

typedef struct BookNode {
    Book data;
    struct BookNode *next;
} BookNode;

/* Singly Linked List for Active Borrowing Records */
typedef struct BorrowNode {
    int borrow_id;
    int student_id;
    int book_id;
    struct BorrowNode *next;
} BorrowNode;

/* Complaint Priority: 4=Critical, 3=High, 2=Medium, 1=Low */
/* Complaint Status:   0=Pending, 1=In Progress, 2=Resolved */
typedef struct {
    int id;
    int student_id;
    char category[25];
    char desc[120];
    int priority;
    int status;
    long seq; /* Submission order for FIFO tie-breaking */
} Complaint;

typedef struct CompNode {
    Complaint data;
    struct CompNode *next;
} CompNode;

/* Global Containers */
StudentNode *student_table[HASH_SIZE] = {NULL};
int student_count = 0;

BookNode *book_table[HASH_SIZE] = {NULL};
int book_count = 0;

BorrowNode *borrow_head = NULL;
int borrow_count = 0;
int next_borrow_id = 1;

CompNode *comp_head = NULL;
int comp_count = 0;
int next_comp_id = 1;
long next_comp_seq = 1;

/* Max-Heap Priority Queue for PENDING complaints */
Complaint *comp_heap[MAX_HEAP];
int heap_size = 0;

/* ===================== 2. INPUT & STRING HELPERS ===================== */

void read_line(const char *prompt, char *buf, int size) {
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, size, stdin)) {
            buf[0] = '\0';
            return;
        }
        buf[strcspn(buf, "\r\n")] = '\0';
        if (buf[0] == '\0') {
            printf("  [!] Cannot be empty. Try again.\n");
            continue;
        }
        for (int i = 0; buf[i]; i++) {
            if (buf[i] == '|') buf[i] = '/'; /* Keep file delimiter safe */
        }
        return;
    }
}

int read_int(const char *prompt, int min_v, int max_v) {
    char buf[64];
    int val;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) return min_v;
        if (sscanf(buf, "%d", &val) == 1 && val >= min_v && val <= max_v) {
            return val;
        }
        printf("  [!] Enter a valid number between %d and %d.\n", min_v, max_v);
    }
}

float read_float(const char *prompt, float min_v, float max_v) {
    char buf[64];
    float val;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buf, sizeof(buf), stdin)) return min_v;
        if (sscanf(buf, "%f", &val) == 1 && val >= min_v && val <= max_v) {
            return val;
        }
        printf("  [!] Enter a valid decimal between %.2f and %.2f.\n", min_v, max_v);
    }
}

int cmp_ci(const char *a, const char *b) {
    while (*a && *b) {
        int d = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (d != 0) return d;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

int contains_ci(const char *text, const char *key) {
    int n = (int)strlen(text), m = (int)strlen(key);
    if (m == 0) return 1;
    for (int i = 0; i <= n - m; i++) {
        int j = 0;
        while (j < m && tolower((unsigned char)text[i + j]) == tolower((unsigned char)key[j])) j++;
        if (j == m) return 1;
    }
    return 0;
}

void pause_enter(void) {
    char tmp[16];
    printf("\nPress Enter to continue...");
    fgets(tmp, sizeof(tmp), stdin);
}

int hash_fn(int id) {
    int h = id % HASH_SIZE;
    return (h < 0) ? (h + HASH_SIZE) : h;
}

/* ===================== 3. STUDENT MANAGEMENT (HASH TABLE) ===================== */

Student *find_student(int id) {
    int idx = hash_fn(id);
    StudentNode *curr = student_table[idx];
    while (curr != NULL) {
        if (curr->data.id == id) return &curr->data;
        curr = curr->next;
    }
    return NULL;
}

int add_student_record(Student s) {
    if (find_student(s.id) != NULL) return 0;
    StudentNode *node = (StudentNode *)malloc(sizeof(StudentNode));
    if (!node) return -1;
    node->data = s;
    int idx = hash_fn(s.id);
    node->next = student_table[idx];
    student_table[idx] = node;
    student_count++;
    return 1;
}

void register_student(void) {
    Student s;
    printf("\n--- Register Student ---\n");
    s.id = read_int("  Student ID (1000-99999): ", 1000, 99999);
    if (find_student(s.id)) {
        printf("  [!] Student ID %d already exists.\n", s.id);
        return;
    }
    read_line("  Name: ", s.name, sizeof(s.name));
    read_line("  Department (CSE/ECE/AI): ", s.dept, sizeof(s.dept));
    s.sem = read_int("  Semester (1-8): ", 1, 8);
    s.cgpa = read_float("  CGPA (0-10): ", 0.0f, 10.0f);
    add_student_record(s);
    printf("  [OK] Student registered.\n");
}

void update_student(void) {
    int id = read_int("\n  Enter Student ID to update: ", 1, 99999);
    Student *s = find_student(id);
    if (!s) {
        printf("  [!] Student not found.\n");
        return;
    }
    read_line("  New Name: ", s->name, sizeof(s->name));
    read_line("  New Dept: ", s->dept, sizeof(s->dept));
    s->sem = read_int("  New Semester (1-8): ", 1, 8);
    s->cgpa = read_float("  New CGPA (0-10): ", 0.0f, 10.0f);
    printf("  [OK] Student updated.\n");
}

void remove_student(void) {
    int id = read_int("\n  Enter Student ID to remove: ", 1, 99999);
    int idx = hash_fn(id);
    StudentNode *curr = student_table[idx], *prev = NULL;
    while (curr != NULL) {
        if (curr->data.id == id) {
            if (prev == NULL) student_table[idx] = curr->next;
            else prev->next = curr->next;
            free(curr);
            student_count--;
            printf("  [OK] Student removed.\n");
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    printf("  [!] Student not found.\n");
}

/* mode: 1=Name, 2=Dept, 3=CGPA (High to Low) */
void display_students_sorted(int mode) {
    if (student_count == 0) {
        printf("\n  [i] No students registered.\n");
        return;
    }
    Student **arr = (Student **)malloc((size_t)student_count * sizeof(Student *));
    int k = 0;
    for (int i = 0; i < HASH_SIZE; i++) {
        for (StudentNode *c = student_table[i]; c != NULL; c = c->next) {
            arr[k++] = &c->data;
        }
    }
    /* Selection Sort (easy to explain) */
    for (int i = 0; i < k - 1; i++) {
        int best = i;
        for (int j = i + 1; j < k; j++) {
            int swap = 0;
            if (mode == 1 && cmp_ci(arr[j]->name, arr[best]->name) < 0) swap = 1;
            else if (mode == 2 && cmp_ci(arr[j]->dept, arr[best]->dept) < 0) swap = 1;
            else if (mode == 3 && arr[j]->cgpa > arr[best]->cgpa) swap = 1;
            if (swap) best = j;
        }
        if (best != i) {
            Student *t = arr[i]; arr[i] = arr[best]; arr[best] = t;
        }
    }
    printf("\n  %-6s | %-20s | %-8s | %-3s | %-5s\n", "ID", "Name", "Dept", "Sem", "CGPA");
    printf("  -------------------------------------------------------\n");
    for (int i = 0; i < k; i++) {
        printf("  %-6d | %-20s | %-8s | %-3d | %.2f\n",
               arr[i]->id, arr[i]->name, arr[i]->dept, arr[i]->sem, arr[i]->cgpa);
    }
    free(arr);
}

/* ===================== 4. LIBRARY & RESERVATION QUEUE ===================== */

Book *find_book(int id) {
    int idx = hash_fn(id);
    BookNode *curr = book_table[idx];
    while (curr != NULL) {
        if (curr->data.id == id) return &curr->data;
        curr = curr->next;
    }
    return NULL;
}

int enqueue_reservation(ResQueue *q, int student_id) {
    for (ResNode *c = q->front; c != NULL; c = c->next) {
        if (c->student_id == student_id) return 0; /* Already waiting */
    }
    ResNode *n = (ResNode *)malloc(sizeof(ResNode));
    n->student_id = student_id;
    n->next = NULL;
    if (q->rear == NULL) q->front = q->rear = n;
    else { q->rear->next = n; q->rear = n; }
    q->count++;
    return 1;
}

int dequeue_reservation(ResQueue *q, int *out_sid) {
    if (q->front == NULL) return 0;
    ResNode *tmp = q->front;
    *out_sid = tmp->student_id;
    q->front = tmp->next;
    if (q->front == NULL) q->rear = NULL;
    free(tmp);
    q->count--;
    return 1;
}

int add_book_record(Book b) {
    if (find_book(b.id) != NULL) return 0;
    BookNode *node = (BookNode *)malloc(sizeof(BookNode));
    node->data = b;
    int idx = hash_fn(b.id);
    node->next = book_table[idx];
    book_table[idx] = node;
    book_count++;
    return 1;
}

void add_book_ui(void) {
    Book b;
    printf("\n--- Add New Book ---\n");
    b.id = read_int("  Book ID (1-99999): ", 1, 99999);
    if (find_book(b.id)) {
        printf("  [!] Book ID %d already exists.\n", b.id);
        return;
    }
    read_line("  Title: ", b.title, sizeof(b.title));
    read_line("  Author: ", b.author, sizeof(b.author));
    b.total_copies = read_int("  Total Copies (1-200): ", 1, 200);
    b.available_copies = b.total_copies;
    b.waitlist.front = b.waitlist.rear = NULL;
    b.waitlist.count = 0;
    add_book_record(b);
    printf("  [OK] Book added.\n");
}

void update_book_ui(void) {
    int id = read_int("\n  Enter Book ID to update: ", 1, 99999);
    Book *b = find_book(id);
    if (!b) { printf("  [!] Book not found.\n"); return; }
    int issued = b->total_copies - b->available_copies;
    read_line("  New Title: ", b->title, sizeof(b->title));
    read_line("  New Author: ", b->author, sizeof(b->author));
    int tot = read_int("  New Total Copies: ", issued, 200);
    b->total_copies = tot;
    b->available_copies = tot - issued;
    printf("  [OK] Book updated.\n");
}

void remove_book_ui(void) {
    int id = read_int("\n  Enter Book ID to remove: ", 1, 99999);
    Book *b = find_book(id);
    if (!b) { printf("  [!] Book not found.\n"); return; }
    if (b->available_copies < b->total_copies) {
        printf("  [!] Cannot remove: copies are currently issued.\n");
        return;
    }
    int idx = hash_fn(id);
    BookNode *curr = book_table[idx], *prev = NULL;
    while (curr != NULL) {
        if (curr->data.id == id) {
            if (prev == NULL) book_table[idx] = curr->next;
            else prev->next = curr->next;
            int dummy;
            while (dequeue_reservation(&curr->data.waitlist, &dummy)) {}
            free(curr);
            book_count--;
            printf("  [OK] Book removed.\n");
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

void search_book_ui(void) {
    printf("\n  1. Search by Book ID\n  2. Search by Title\n");
    int ch = read_int("  Choice: ", 1, 2);
    if (ch == 1) {
        int id = read_int("  Book ID: ", 1, 99999);
        Book *b = find_book(id);
        if (b) printf("  [%d] %s by %s | Available: %d/%d | Waitlist: %d\n",
                      b->id, b->title, b->author, b->available_copies, b->total_copies, b->waitlist.count);
        else printf("  [!] Book not found.\n");
    } else {
        char key[70];
        read_line("  Title keyword: ", key, sizeof(key));
        int found = 0;
        for (int i = 0; i < HASH_SIZE; i++) {
            for (BookNode *c = book_table[i]; c != NULL; c = c->next) {
                if (contains_ci(c->data.title, key)) {
                    Book *b = &c->data;
                    printf("  [%d] %s by %s | Available: %d/%d | Waitlist: %d\n",
                           b->id, b->title, b->author, b->available_copies, b->total_copies, b->waitlist.count);
                    found++;
                }
            }
        }
        if (!found) printf("  [!] No matching books.\n");
    }
}

int has_borrowed(int sid, int bid) {
    for (BorrowNode *c = borrow_head; c != NULL; c = c->next) {
        if (c->student_id == sid && c->book_id == bid) return 1;
    }
    return 0;
}

void issue_book(int sid, int bid) {
    if (!find_student(sid)) { printf("  [!] Student ID %d not registered.\n", sid); return; }
    Book *b = find_book(bid);
    if (!b) { printf("  [!] Book ID %d not found.\n", bid); return; }
    if (has_borrowed(sid, bid)) { printf("  [!] Student already borrowed this book.\n"); return; }
    if (b->available_copies <= 0) {
        printf("  [!] No copies available (0 remaining). Place a reservation instead.\n");
        return;
    }
    BorrowNode *rec = (BorrowNode *)malloc(sizeof(BorrowNode));
    rec->borrow_id = next_borrow_id++;
    rec->student_id = sid;
    rec->book_id = bid;
    rec->next = borrow_head;
    borrow_head = rec;
    borrow_count++;
    b->available_copies--;
    printf("  [OK] Book %d issued to Student %d.\n", bid, sid);
}

void return_book(int sid, int bid) {
    Book *b = find_book(bid);
    if (!b) { printf("  [!] Book ID %d not found.\n", bid); return; }

    BorrowNode *curr = borrow_head, *prev = NULL;
    while (curr != NULL) {
        if (curr->student_id == sid && curr->book_id == bid) break;
        prev = curr;
        curr = curr->next;
    }
    if (!curr) { printf("  [!] No borrow record found for Student %d and Book %d.\n", sid, bid); return; }

    if (prev == NULL) borrow_head = curr->next;
    else prev->next = curr->next;
    free(curr);
    borrow_count--;
    b->available_copies++;
    printf("  [OK] Book %d returned.\n", bid);

    /* Fulfill waiting list in FIFO order */
    int next_sid;
    while (b->available_copies > 0 && dequeue_reservation(&b->waitlist, &next_sid)) {
        Student *next_s = find_student(next_sid);
        if (next_s != NULL && !has_borrowed(next_sid, bid)) {
            BorrowNode *rec = (BorrowNode *)malloc(sizeof(BorrowNode));
            rec->borrow_id = next_borrow_id++;
            rec->student_id = next_sid;
            rec->book_id = bid;
            rec->next = borrow_head;
            borrow_head = rec;
            borrow_count++;
            b->available_copies--;
            printf("  [Waitlist] Copy automatically issued to next student: %d (%s)\n",
                   next_sid, next_s->name);
            break;
        }
    }
}

void reserve_book(int sid, int bid) {
    if (!find_student(sid)) { printf("  [!] Student not registered.\n"); return; }
    Book *b = find_book(bid);
    if (!b) { printf("  [!] Book not found.\n"); return; }
    if (b->available_copies > 0) { printf("  [!] Copies are available; borrow directly.\n"); return; }
    if (has_borrowed(sid, bid)) { printf("  [!] You already have this book.\n"); return; }
    if (enqueue_reservation(&b->waitlist, sid)) {
        printf("  [OK] Added to waiting list (Position: %d).\n", b->waitlist.count);
    } else {
        printf("  [!] Already in waiting list.\n");
    }
}

void manage_waitlist_ui(void) {
    int bid = read_int("\n  Enter Book ID: ", 1, 99999);
    Book *b = find_book(bid);
    if (!b) { printf("  [!] Book not found.\n"); return; }
    printf("  Waiting List for \"%s\" (%d waiting):\n", b->title, b->waitlist.count);
    if (b->waitlist.count == 0) { printf("    (Empty)\n"); return; }

    int pos = 1;
    for (ResNode *c = b->waitlist.front; c != NULL; c = c->next) {
        Student *s = find_student(c->student_id);
        printf("    %d. ID %d (%s)\n", pos++, c->student_id, s ? s->name : "INVALID/REMOVED");
    }
    int ch = read_int("  1. Cancel a reservation  0. Back: ", 0, 1);
    if (ch == 1) {
        int sid = read_int("  Student ID to cancel: ", 1, 99999);
        ResNode *c = b->waitlist.front, *prev = NULL;
        while (c != NULL) {
            if (c->student_id == sid) {
                if (prev == NULL) b->waitlist.front = c->next;
                else prev->next = c->next;
                if (c == b->waitlist.rear) b->waitlist.rear = prev;
                free(c);
                b->waitlist.count--;
                printf("  [OK] Reservation cancelled.\n");
                return;
            }
            prev = c;
            c = c->next;
        }
        printf("  [!] Student not in waiting list.\n");
    }
}

void display_books_sorted(void) {
    if (book_count == 0) { printf("\n  [i] Catalog empty.\n"); return; }
    Book **arr = (Book **)malloc((size_t)book_count * sizeof(Book *));
    int k = 0;
    for (int i = 0; i < HASH_SIZE; i++) {
        for (BookNode *c = book_table[i]; c != NULL; c = c->next) arr[k++] = &c->data;
    }
    for (int i = 0; i < k - 1; i++) {
        int min_i = i;
        for (int j = i + 1; j < k; j++) {
            if (cmp_ci(arr[j]->title, arr[min_i]->title) < 0) min_i = j;
        }
        if (min_i != i) { Book *t = arr[i]; arr[i] = arr[min_i]; arr[min_i] = t; }
    }
    printf("\n  %-5s | %-28s | %-16s | %-9s | %-8s\n", "ID", "Title", "Author", "Avail/Tot", "Waitlist");
    printf("  -----------------------------------------------------------------------------\n");
    for (int i = 0; i < k; i++) {
        printf("  %-5d | %-28s | %-16s | %4d/%-4d | %-8d\n",
               arr[i]->id, arr[i]->title, arr[i]->author,
               arr[i]->available_copies, arr[i]->total_copies, arr[i]->waitlist.count);
    }
    free(arr);
}

/* ===================== 5. COMPLAINTS (MAX-HEAP PRIORITY QUEUE) ===================== */

const char *prio_str(int p) {
    if (p == 4) return "CRITICAL";
    if (p == 3) return "HIGH";
    if (p == 2) return "MEDIUM";
    return "LOW";
}

const char *status_str(int s) {
    if (s == 0) return "Pending";
    if (s == 1) return "In Progress";
    return "Resolved";
}

/* Returns >0 if 'a' has higher priority than 'b' (FIFO on equal priority) */
int higher_prio(const Complaint *a, const Complaint *b) {
    if (a->priority != b->priority) return a->priority - b->priority;
    return (a->seq < b->seq) ? 1 : -1;
}

void heap_push(Complaint *c) {
    if (heap_size >= MAX_HEAP) return;
    int i = heap_size++;
    comp_heap[i] = c;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (higher_prio(comp_heap[i], comp_heap[p]) > 0) {
            Complaint *t = comp_heap[i]; comp_heap[i] = comp_heap[p]; comp_heap[p] = t;
            i = p;
        } else break;
    }
}

Complaint *heap_pop(void) {
    if (heap_size == 0) return NULL;
    Complaint *top = comp_heap[0];
    comp_heap[0] = comp_heap[--heap_size];
    int i = 0;
    while (1) {
        int best = i, l = 2 * i + 1, r = 2 * i + 2;
        if (l < heap_size && higher_prio(comp_heap[l], comp_heap[best]) > 0) best = l;
        if (r < heap_size && higher_prio(comp_heap[r], comp_heap[best]) > 0) best = r;
        if (best != i) {
            Complaint *t = comp_heap[i]; comp_heap[i] = comp_heap[best]; comp_heap[best] = t;
            i = best;
        } else break;
    }
    return top;
}

void rebuild_pending_heap(void) {
    heap_size = 0;
    for (CompNode *c = comp_head; c != NULL; c = c->next) {
        if (c->data.status == 0) heap_push(&c->data);
    }
}

void add_complaint_raw(Complaint c) {
    CompNode *node = (CompNode *)malloc(sizeof(CompNode));
    node->data = c;
    node->next = comp_head;
    comp_head = node;
    comp_count++;
    if (c.id >= next_comp_id) next_comp_id = c.id + 1;
    if (c.seq >= next_comp_seq) next_comp_seq = c.seq + 1;
    if (c.status == 0) heap_push(&node->data);
}

void submit_complaint_ui(int sid) {
    if (!find_student(sid)) { printf("  [!] Student not registered.\n"); return; }
    printf("\n--- Submit Complaint ---\n");
    printf("  Categories: 1.Classrooms  2.Electrical  3.Water  4.Labs  5.Library\n");
    int cat = read_int("  Category (1-5): ", 1, 5);
    const char *cats[] = {"Classrooms", "Electrical", "Water Supply", "Laboratories", "Library"};

    Complaint c;
    c.id = next_comp_id++;
    c.student_id = sid;
    strcpy(c.category, cats[cat - 1]);
    read_line("  Description: ", c.desc, sizeof(c.desc));
    c.priority = read_int("  Priority (1=Low, 2=Med, 3=High, 4=Critical): ", 1, 4);
    c.status = 0;
    c.seq = next_comp_seq++;
    add_complaint_raw(c);
    printf("  [OK] Complaint #%d submitted (%s).\n", c.id, prio_str(c.priority));
}

void process_next_complaint_ui(void) {
    Complaint *c = heap_pop();
    if (!c) { printf("\n  [i] No pending complaints.\n"); return; }
    printf("\n  Next Priority Complaint:\n");
    printf("  #%d | Stud:%d | %s | %s | %s\n", c->id, c->student_id, prio_str(c->priority), c->category, c->desc);
    int st = read_int("  Mark as (0=Keep Pending, 1=In Progress, 2=Resolved): ", 0, 2);
    c->status = st;
    if (st == 0) heap_push(c);
    else printf("  [OK] Updated to %s.\n", status_str(st));
}

void update_complaint_status_ui(void) {
    int id = read_int("\n  Enter Complaint ID: ", 1, 99999);
    for (CompNode *c = comp_head; c != NULL; c = c->next) {
        if (c->data.id == id) {
            printf("  Current: #%d | %s | %s\n", c->data.id, status_str(c->data.status), c->data.desc);
            c->data.status = read_int("  New Status (0=Pending, 1=In Progress, 2=Resolved): ", 0, 2);
            rebuild_pending_heap();
            printf("  [OK] Status updated.\n");
            return;
        }
    }
    printf("  [!] Complaint #%d not found.\n", id);
}

/* ===================== 6. PERSISTENCE (TEXT FILES) ===================== */

void save_all(void) {
    FILE *fp = fopen("students.txt", "w");
    if (fp) {
        for (int i = 0; i < HASH_SIZE; i++)
            for (StudentNode *c = student_table[i]; c; c = c->next)
                fprintf(fp, "%d|%s|%s|%d|%.2f\n", c->data.id, c->data.name, c->data.dept, c->data.sem, c->data.cgpa);
        fclose(fp);
    }
    fp = fopen("books.txt", "w");
    if (fp) {
        for (int i = 0; i < HASH_SIZE; i++)
            for (BookNode *c = book_table[i]; c; c = c->next)
                fprintf(fp, "%d|%s|%s|%d|%d\n", c->data.id, c->data.title, c->data.author, c->data.total_copies, c->data.available_copies);
        fclose(fp);
    }
    fp = fopen("borrows.txt", "w");
    if (fp) {
        for (BorrowNode *c = borrow_head; c; c = c->next)
            fprintf(fp, "%d|%d|%d\n", c->borrow_id, c->student_id, c->book_id);
        fclose(fp);
    }
    fp = fopen("reservations.txt", "w");
    if (fp) {
        for (int i = 0; i < HASH_SIZE; i++)
            for (BookNode *c = book_table[i]; c; c = c->next)
                for (ResNode *r = c->data.waitlist.front; r; r = r->next)
                    fprintf(fp, "%d|%d\n", c->data.id, r->student_id);
        fclose(fp);
    }
    fp = fopen("complaints.txt", "w");
    if (fp) {
        for (CompNode *c = comp_head; c; c = c->next)
            fprintf(fp, "%d|%d|%s|%s|%d|%d|%ld\n",
                    c->data.id, c->data.student_id, c->data.category, c->data.desc,
                    c->data.priority, c->data.status, c->data.seq);
        fclose(fp);
    }
}

void load_all(void) {
    char line[300];
    FILE *fp = fopen("students.txt", "r");
    if (fp) {
        Student s;
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, "%d|%49[^|]|%19[^|]|%d|%f", &s.id, s.name, s.dept, &s.sem, &s.cgpa) == 5)
                add_student_record(s);
        }
        fclose(fp);
    }
    fp = fopen("books.txt", "r");
    if (fp) {
        Book b;
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, "%d|%69[^|]|%49[^|]|%d|%d", &b.id, b.title, b.author, &b.total_copies, &b.available_copies) == 5) {
                b.waitlist.front = b.waitlist.rear = NULL;
                b.waitlist.count = 0;
                add_book_record(b);
            }
        }
        fclose(fp);
    }
    fp = fopen("borrows.txt", "r");
    if (fp) {
        int bid, sid, book_id;
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, "%d|%d|%d", &bid, &sid, &book_id) == 3) {
                BorrowNode *rec = (BorrowNode *)malloc(sizeof(BorrowNode));
                rec->borrow_id = bid; rec->student_id = sid; rec->book_id = book_id;
                rec->next = borrow_head; borrow_head = rec;
                borrow_count++;
                if (bid >= next_borrow_id) next_borrow_id = bid + 1;
            }
        }
        fclose(fp);
    }
    fp = fopen("reservations.txt", "r");
    if (fp) {
        int book_id, sid;
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, "%d|%d", &book_id, &sid) == 2) {
                Book *b = find_book(book_id);
                if (b) enqueue_reservation(&b->waitlist, sid);
            }
        }
        fclose(fp);
    }
    fp = fopen("complaints.txt", "r");
    if (fp) {
        Complaint c;
        while (fgets(line, sizeof(line), fp)) {
            if (sscanf(line, "%d|%d|%24[^|]|%119[^|]|%d|%d|%ld",
                       &c.id, &c.student_id, c.category, c.desc, &c.priority, &c.status, &c.seq) == 7)
                add_complaint_raw(c);
        }
        fclose(fp);
    }
}

/* ===================== 7. PERFORMANCE BENCHMARK (BST vs HASH vs LINEAR) ===================== */

typedef struct BST { int key; struct BST *left, *right; } BST;

BST *bst_ins(BST *r, int k) {
    if (!r) { BST *n = (BST *)malloc(sizeof(BST)); n->key = k; n->left = n->right = NULL; return n; }
    if (k < r->key) r->left = bst_ins(r->left, k);
    else if (k > r->key) r->right = bst_ins(r->right, k);
    return r;
}

int bst_find(BST *r, int k) {
    while (r) { if (k == r->key) return 1; r = (k < r->key) ? r->left : r->right; }
    return 0;
}

void bst_free(BST *r) { if (r) { bst_free(r->left); bst_free(r->right); free(r); } }

void heapify_int(int *a, int n, int i) {
    int lg = i, l = 2 * i + 1, r = 2 * i + 2;
    if (l < n && a[l] > a[lg]) lg = l;
    if (r < n && a[r] > a[lg]) lg = r;
    if (lg != i) { int t = a[i]; a[i] = a[lg]; a[lg] = t; heapify_int(a, n, lg); }
}

void run_benchmark(void) {
    int sizes[] = {500, 2000, 5000, 10000};
    srand(42);
    printf("\n=== PERFORMANCE STUDY (2000 lookups per size) ===\n");
    printf("  %-8s | %-11s | %-10s | %-11s | %-13s | %-11s\n",
           "N", "Linear(ms)", "BST(ms)", "Hash(ms)", "InsSort(ms)", "HeapSort(ms)");
    printf("  ---------------------------------------------------------------------------\n");

    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        int *arr = (int *)malloc((size_t)n * sizeof(int));
        int *a1  = (int *)malloc((size_t)n * sizeof(int));
        int *a2  = (int *)malloc((size_t)n * sizeof(int));
        BST *bst = NULL;
        StudentNode *ht[HASH_SIZE] = {NULL};

        for (int i = 0; i < n; i++) arr[i] = 1000 + i;
        for (int i = n - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            int t = arr[i]; arr[i] = arr[j]; arr[j] = t;
        }
        for (int i = 0; i < n; i++) {
            a1[i] = a2[i] = rand();
            bst = bst_ins(bst, arr[i]);
            StudentNode *sn = (StudentNode *)malloc(sizeof(StudentNode));
            sn->data.id = arr[i];
            int idx = hash_fn(arr[i]);
            sn->next = ht[idx]; ht[idx] = sn;
        }

        volatile int sink = 0;
        clock_t t0 = clock();
        for (int q = 0; q < 2000; q++) {
            int key = arr[rand() % n];
            for (int i = 0; i < n; i++) if (arr[i] == key) { sink += i; break; }
        }
        clock_t t1 = clock();
        for (int q = 0; q < 2000; q++) sink += bst_find(bst, arr[rand() % n]);
        clock_t t2 = clock();
        for (int q = 0; q < 2000; q++) {
            int key = arr[rand() % n];
            for (StudentNode *c = ht[hash_fn(key)]; c; c = c->next)
                if (c->data.id == key) { sink += c->data.id; break; }
        }
        clock_t t3 = clock();

        /* Insertion Sort vs Heap Sort */
        for (int i = 1; i < n; i++) {
            int k = a1[i], j = i - 1;
            while (j >= 0 && a1[j] > k) { a1[j + 1] = a1[j]; j--; }
            a1[j + 1] = k;
        }
        clock_t t4 = clock();
        for (int i = n / 2 - 1; i >= 0; i--) heapify_int(a2, n, i);
        for (int i = n - 1; i > 0; i--) {
            int t = a2[0]; a2[0] = a2[i]; a2[i] = t;
            heapify_int(a2, i, 0);
        }
        clock_t t5 = clock();
        (void)sink;

        printf("  %-8d | %-11.2f | %-10.2f | %-11.2f | %-13.2f | %-11.2f\n",
               n,
               (double)(t1 - t0) * 1000.0 / CLOCKS_PER_SEC,
               (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC,
               (double)(t3 - t2) * 1000.0 / CLOCKS_PER_SEC,
               (double)(t4 - t3) * 1000.0 / CLOCKS_PER_SEC,
               (double)(t5 - t4) * 1000.0 / CLOCKS_PER_SEC);

        bst_free(bst);
        for (int i = 0; i < HASH_SIZE; i++) {
            StudentNode *c = ht[i];
            while (c) { StudentNode *nx = c->next; free(c); c = nx; }
        }
        free(arr); free(a1); free(a2);
    }
}

/* ===================== 8. MENUS & REPORTS ===================== */

void show_reports(void) {
    int ch;
    do {
        printf("\n=== REPORTS ===\n");
        printf("  1. Summary  2. Students(Name)  3. Students(CGPA)\n");
        printf("  4. Books(Title)  5. Active Borrows  6. Complaints(All)  0. Back\n");
        ch = read_int("  Choice: ", 0, 6);
        if (ch == 1) {
            int pend = 0, prog = 0, res = 0;
            for (CompNode *c = comp_head; c; c = c->next) {
                if (c->data.status == 0) pend++;
                else if (c->data.status == 1) prog++;
                else res++;
            }
            printf("\n  Students: %d | Books: %d | Issued: %d | Complaints: %d (P:%d IP:%d R:%d)\n",
                   student_count, book_count, borrow_count, comp_count, pend, prog, res);
        } else if (ch == 2) display_students_sorted(1);
        else if (ch == 3) display_students_sorted(3);
        else if (ch == 4) display_books_sorted();
        else if (ch == 5) {
            printf("\n  Active Borrows (%d):\n", borrow_count);
            for (BorrowNode *c = borrow_head; c; c = c->next) {
                Student *s = find_student(c->student_id);
                Book *b = find_book(c->book_id);
                printf("  #%d | Stud %d (%s) -> Book %d (%s)\n",
                       c->borrow_id, c->student_id, s ? s->name : "?", c->book_id, b ? b->title : "?");
            }
        } else if (ch == 6) {
            printf("\n  All Complaints (%d):\n", comp_count);
            for (CompNode *c = comp_head; c; c = c->next) {
                printf("  #%d | Stud:%d | %-8s | %-11s | %s: %s\n",
                       c->data.id, c->data.student_id, prio_str(c->data.priority),
                       status_str(c->data.status), c->data.category, c->data.desc);
            }
        }
        if (ch != 0) pause_enter();
    } while (ch != 0);
}

void student_menu(void) {
    int sid = read_int("\n  Enter Student ID (0 to cancel): ", 0, 99999);
    if (sid == 0) return;
    Student *me = find_student(sid);
    if (!me) { printf("  [!] Not registered.\n"); pause_enter(); return; }

    int ch;
    do {
        printf("\n=== STUDENT PORTAL (%s) ===\n", me->name);
        printf("  1. Search Book  2. Borrow Book  3. Reserve Book\n");
        printf("  4. Submit Complaint  5. My Complaints  0. Back\n");
        ch = read_int("  Choice: ", 0, 5);
        if (ch == 1) search_book_ui();
        else if (ch == 2) issue_book(sid, read_int("  Book ID: ", 1, 99999));
        else if (ch == 3) reserve_book(sid, read_int("  Book ID: ", 1, 99999));
        else if (ch == 4) submit_complaint_ui(sid);
        else if (ch == 5) {
            for (CompNode *c = comp_head; c; c = c->next)
                if (c->data.student_id == sid)
                    printf("  #%d | %s | %s | %s\n", c->data.id, prio_str(c->data.priority), status_str(c->data.status), c->data.desc);
        }
        if (ch != 0) pause_enter();
    } while (ch != 0);
}

#define ADMIN_PASS "admin123"

void admin_menu(void) {
    char pass[64];
    int authenticated = 0;
    for (int tries = 3; tries > 0; tries--) {
        read_line("\n  Enter Admin Password: ", pass, sizeof(pass));
        if (strcmp(pass, ADMIN_PASS) == 0) {
            authenticated = 1;
            break;
        }
        printf("  [!] Incorrect password (%d attempt(s) left).\n", tries - 1);
    }
    if (!authenticated) {
        printf("  [!] Access denied.\n");
        pause_enter();
        return;
    }

    int ch;
    do {
        printf("\n=== ADMIN PORTAL ===\n");
        printf("  1. Register Student  2. Update Student  3. Remove Student  4. Find Student\n");
        printf("  5. Add Book          6. Update Book     7. Remove Book     8. Issue Book\n");
        printf("  9. Return Book      10. Manage Waitlist 11. Process Next Complaint  12. Update Complaint\n");
        printf("  0. Back\n");
        ch = read_int("  Choice: ", 0, 12);
        switch (ch) {
            case 1: register_student(); break;
            case 2: update_student(); break;
            case 3: remove_student(); break;
            case 4: {
                Student *s = find_student(read_int("  Student ID: ", 1, 99999));
                if (s) printf("  %d | %s | %s | Sem %d | CGPA %.2f\n", s->id, s->name, s->dept, s->sem, s->cgpa);
                else printf("  [!] Not found.\n");
                break;
            }
            case 5: add_book_ui(); break;
            case 6: update_book_ui(); break;
            case 7: remove_book_ui(); break;
            case 8: {
                int sid = read_int("  Student ID: ", 1, 99999);
                int bid = read_int("  Book ID: ", 1, 99999);
                issue_book(sid, bid);
                break;
            }
            case 9: {
                int sid = read_int("  Student ID: ", 1, 99999);
                int bid = read_int("  Book ID: ", 1, 99999);
                return_book(sid, bid);
                break;
            }
            case 10: manage_waitlist_ui(); break;
            case 11: process_next_complaint_ui(); break;
            case 12: update_complaint_status_ui(); break;
        }
        if (ch != 0) pause_enter();
    } while (ch != 0);
}

int main(void) {
    load_all();
    printf("==================================================\n");
    printf("   CAMPUSASSIST (Single-File BTCS323 Project)\n");
    printf("==================================================\n");
    printf("Loaded: %d students, %d books, %d borrows, %d complaints.\n",
           student_count, book_count, borrow_count, comp_count);

    int ch;
    do {
        printf("\n=== MAIN MENU ===\n");
        printf("  1. Student Portal\n  2. Admin Portal\n  3. Reports\n");
        printf("  4. Performance Benchmark\n  0. Save & Exit\n");
        ch = read_int("  Choice: ", 0, 4);
        if (ch == 1) student_menu();
        else if (ch == 2) admin_menu();
        else if (ch == 3) show_reports();
        else if (ch == 4) { run_benchmark(); pause_enter(); }
        else if (ch == 0) { save_all(); printf("  [OK] Saved. Goodbye!\n"); }
    } while (ch != 0);

    return 0;
}
