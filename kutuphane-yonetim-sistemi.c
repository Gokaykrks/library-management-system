#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef union {
    long long studentID;
    char onShelf[8]; 
} CopyStatus;

typedef enum {
    STATUS_SHELF,
    STATUS_BORROWED
} StatusType;

typedef struct {
    char tagNo[30];
    StatusType statusType;
    CopyStatus status;
} BookCopy;

typedef struct BookNode {
    char title[100];
    char isbn[14];
    int quantity;
    BookCopy *copies;
    struct BookNode *next;
} BookNode;

typedef struct AuthorNode {
    int authorID;
    char name[50];
    char surname[50];
    struct AuthorNode *next;
} AuthorNode;

typedef struct {
    char name[50];
    char surname[50];
    long long studentID;
    int score;
    int active;
} Student;

typedef struct {
    char isbn[14];
    int authorID;
} BookAuthor;

typedef struct {
    char tagNo[30];
    long long studentID;
    int transType; 
    char date[12];
} Transaction;

typedef struct {
    AuthorNode *authorHead;
    int nextAuthorID;
    Student *students;
    int studentCount;
    int studentCapacity;
    BookNode *bookHead;
    BookAuthor *bookAuthors;
    int bookAuthorCount;
    int bookAuthorCapacity;
    Transaction *transactions;
    int transCount;
    int transCapacity;
} AppState;


int dateToDays(const char *date) {
    int d, m, y;
    sscanf(date, "%d.%d.%d", &d, &m, &y);
    return y * 365 + m * 30 + d;
}

int daysBetween(const char *d1, const char *d2) {
    return dateToDays(d2) - dateToDays(d1);
}


void saveAuthors(AppState *app) {
    FILE *f = fopen("yazarlar.csv", "w");
    if (!f) { printf("Dosya acilamadi: yazarlar.csv\n"); return; }
    AuthorNode *cur = app->authorHead;
    while (cur) {
        fprintf(f, "%d,%s,%s\n", cur->authorID, cur->name, cur->surname);
        cur = cur->next;
    }
    fclose(f);
}

void loadAuthors(AppState *app) {
    FILE *f = fopen("yazarlar.csv", "r");
    if (!f) return;
    char line[200];
    int maxID = 0;
    while (fgets(line, sizeof(line), f)) {
        int id; char name[50], surname[50];
        if (sscanf(line, "%d,%49[^,],%49[^\n]", &id, name, surname) == 3) {
            AuthorNode *node = (AuthorNode *)malloc(sizeof(AuthorNode));
            node->authorID = id;
            strcpy(node->name, name);
            strcpy(node->surname, surname);
            node->next = NULL;
            if (!app->authorHead || app->authorHead->authorID > id) {
                node->next = app->authorHead;
                app->authorHead = node;
            } else {
                AuthorNode *cur = app->authorHead;
                while (cur->next && cur->next->authorID < id) cur = cur->next;
                node->next = cur->next;
                cur->next = node;
            }
            if (id > maxID) maxID = id;
        }
    }
    app->nextAuthorID = maxID + 1;
    fclose(f);
}

void saveStudents(AppState *app) {
    int i;
    FILE *f = fopen("Ogrenciler.csv", "w");
    if (!f) { 
		printf("Dosya acilamadi: Ogrenciler.csv\n"); 
		return;
	}
    for (i = 0; i < app->studentCount; i++) {
        if (app->students[i].active)
            fprintf(f, "%lld,%s,%s,%d\n",
                app->students[i].studentID,
                app->students[i].name,
                app->students[i].surname,
                app->students[i].score);
    }
    fclose(f);
}

void loadStudents(AppState *app) {
    FILE *f = fopen("Ogrenciler.csv", "r");
    if (!f) return;
    char line[200];
    while (fgets(line, sizeof(line), f)) {
        long long id; char name[50], surname[50]; int score;
        if (sscanf(line, "%lld,%49[^,],%49[^,],%d", &id, name, surname, &score) == 4) {
            if (app->studentCount >= app->studentCapacity) {
                app->studentCapacity = app->studentCapacity ? app->studentCapacity * 2 : 4;
                app->students = (Student *)realloc(app->students, app->studentCapacity * sizeof(Student));
            }
            app->students[app->studentCount].studentID = id;
            strcpy(app->students[app->studentCount].name, name);
            strcpy(app->students[app->studentCount].surname, surname);
            app->students[app->studentCount].score = score;
            app->students[app->studentCount].active = 1;
            app->studentCount++;
        }
    }
    fclose(f);
}

void saveBooks(AppState *app) {
    int i;
    FILE *f = fopen("Kitaplar.csv", "w");
    if (!f) { printf("Dosya acilamadi: Kitaplar.csv\n"); return; }
    BookNode *cur = app->bookHead;
    while (cur) {
        fprintf(f, "%s,%s,%d\n", cur->title, cur->isbn, cur->quantity);
        for (i = 0; i < cur->quantity; i++) {
            if (cur->copies[i].statusType == STATUS_SHELF)
                fprintf(f, "KOPYA,%s,RAFTA\n", cur->copies[i].tagNo);
            else
                fprintf(f, "KOPYA,%s,%lld\n", cur->copies[i].tagNo, cur->copies[i].status.studentID);
        }
        cur = cur->next;
    }
    fclose(f);
}

void loadBooks(AppState *app) {
    int i, idx;
    FILE *f = fopen("Kitaplar.csv", "r");
    if (!f) return;
    char line[300];
    BookNode *curBook = NULL;

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        
        if (strlen(line) > 0) {
            if (strncmp(line, "KOPYA,", 6) == 0) {
                if (curBook) {
                    char tagNo[30], statusStr[20];
                    int foundCopy = 0;
                    sscanf(line + 6, " %29[^,], %19s", tagNo, statusStr);
                    idx = curBook->quantity - 1;
                    
                    for (i = 0; i < curBook->quantity && !foundCopy; i++) {
                        if (strcmp(curBook->copies[i].tagNo, tagNo) == 0) { 
                            idx = i; 
                            foundCopy = 1; 
                        }
                    }
                    
                    strcpy(curBook->copies[idx].tagNo, tagNo);
                    if (strcmp(statusStr, "RAFTA") == 0) {
                        curBook->copies[idx].statusType = STATUS_SHELF;
                        strcpy(curBook->copies[idx].status.onShelf, "RAFTA");
                    } else {
                        curBook->copies[idx].statusType = STATUS_BORROWED;
                        curBook->copies[idx].status.studentID = atoll(statusStr);
                    }
                }
            } else {
                char title[100], isbn[14]; int qty;
                if (sscanf(line, " %99[^,], %13[^,], %d", title, isbn, &qty) == 3) {
                    BookNode *node = (BookNode *)malloc(sizeof(BookNode));
                    strcpy(node->title, title);
                    strcpy(node->isbn, isbn);
                    node->quantity = qty;
                    node->copies = (BookCopy *)malloc(qty * sizeof(BookCopy));
                    for (i = 0; i < qty; i++) {
                        sprintf(node->copies[i].tagNo, "%s_%d", isbn, i + 1);
                        node->copies[i].statusType = STATUS_SHELF;
                        strcpy(node->copies[i].status.onShelf, "RAFTA");
                    }
                    node->next = NULL;
                    curBook = node;

                    if (!app->bookHead) {
                        app->bookHead = node;
                    } else {
                        int cmp = strcmp(title, app->bookHead->title);
                        if (cmp < 0 || (cmp == 0 && strcmp(isbn, app->bookHead->isbn) < 0)) {
                            node->next = app->bookHead;
                            app->bookHead = node;
                        } else {
                            BookNode *cur = app->bookHead;
                            int stop = 0;
                            while (cur->next && !stop) {
                                int c = strcmp(title, cur->next->title);
                                if (c < 0 || (c == 0 && strcmp(isbn, cur->next->isbn) < 0)) {
                                    stop = 1;
                                } else {
                                    cur = cur->next;
                                }
                            }
                            node->next = cur->next;
                            cur->next = node;
                        }
                    }
                }
            }
        }
    }
    fclose(f);
}

void saveBookAuthors(AppState *app) {
    int i;
    FILE *f = fopen("KitapYazar.csv", "w");
    if (!f) {
		printf("Dosya acilamadi: KitapYazar.csv\n"); return; 
	}
    for (i = 0; i < app->bookAuthorCount; i++) {
        fprintf(f, "%s,%d\n", app->bookAuthors[i].isbn, app->bookAuthors[i].authorID);
    }
    fclose(f);
}

void loadBookAuthors(AppState *app) {
    FILE *f = fopen("KitapYazar.csv", "r");
    if (!f) return;
    char line[200];
    while (fgets(line, sizeof(line), f)) {
        char isbn[14]; 
        int authorID;
        if (sscanf(line, " %13[^,],%d", isbn, &authorID) == 2) {
            if (app->bookAuthorCount >= app->bookAuthorCapacity) {
                app->bookAuthorCapacity = app->bookAuthorCapacity ? app->bookAuthorCapacity * 2 : 4;
                app->bookAuthors = (BookAuthor *)realloc(app->bookAuthors, app->bookAuthorCapacity * sizeof(BookAuthor));
            }
            strcpy(app->bookAuthors[app->bookAuthorCount].isbn, isbn);
            app->bookAuthors[app->bookAuthorCount].authorID = authorID;
            app->bookAuthorCount++;
        }
    }
    fclose(f);
}

void saveTransactions(AppState *app) {
    int i;
    FILE *f = fopen("OduncIslemleri.csv", "w");
    if (!f) { printf("Dosya acilamadi: OduncIslemleri.csv\n"); return; }
    for (i = 0; i < app->transCount; i++) {
        fprintf(f, "%s,%lld,%d,%s\n",
            app->transactions[i].tagNo,
            app->transactions[i].studentID,
            app->transactions[i].transType,
            app->transactions[i].date);
    }
    fclose(f);
}

void loadTransactions(AppState *app) {
    FILE *f = fopen("OduncIslemleri.csv", "r");
    if (!f) return;
    char line[200];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        char tagNo[30], date[12]; long long sid; int tt;
        if (sscanf(line, "%29[^,],%lld,%d,%11s", tagNo, &sid, &tt, date) == 4) {
            if (app->transCount >= app->transCapacity) {
                app->transCapacity = app->transCapacity ? app->transCapacity * 2 : 8;
                app->transactions = (Transaction *)realloc(app->transactions, app->transCapacity * sizeof(Transaction));
            }
            strcpy(app->transactions[app->transCount].tagNo, tagNo);
            app->transactions[app->transCount].studentID = sid;
            app->transactions[app->transCount].transType = tt;
            strcpy(app->transactions[app->transCount].date, date);
            app->transCount++;
        }
    }
    fclose(f);
}

Student *findStudentByID(AppState *app, long long id) {
    int i;
    for (i = 0; i < app->studentCount; i++)
        if (app->students[i].active && app->students[i].studentID == id)
            return &app->students[i];
    return NULL;
}

Student *findStudentByName(AppState *app, const char *name, const char *surname) {
    Student *findStudentByName(AppState *app, const char *name, const char *surname) {
    int i;
    for (i = 0; i < app->studentCount; i++)
        if (app->students[i].active &&
            strcmp(app->students[i].name, name) == 0 &&
            strcmp(app->students[i].surname, surname) == 0)
            return &app->students[i];
    return NULL;
}
}

AuthorNode *findAuthorByID(AppState *app, int id) {
    AuthorNode *cur = app->authorHead;
    while (cur) {
        if (cur->authorID == id) return cur;
        cur = cur->next;
    }
    return NULL;
}

AuthorNode *findAuthorByName(AppState *app, const char *name, const char *surname) {
    AuthorNode *cur = app->authorHead;
    while (cur) {
        if (strcmp(cur->name, name) == 0 && strcmp(cur->surname, surname) == 0)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

BookNode *findBookByISBN(AppState *app, const char *isbn) {
    BookNode *cur = app->bookHead;
    while (cur) {
        if (strcmp(cur->isbn, isbn) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

BookNode *findBookByTitle(AppState *app, const char *title) {
    BookNode *cur = app->bookHead;
    while (cur) {
        if (strcmp(cur->title, title) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

BookNode *findBookByTagNo(AppState *app, const char *tagNo, int *copyIdx) {
    int i;
    BookNode *cur = app->bookHead;
    while (cur) {
        for (i = 0; i < cur->quantity; i++) {
            if (strcmp(cur->copies[i].tagNo, tagNo) == 0) {
                if (copyIdx) *copyIdx = i;
                return cur;
            }
        }
        cur = cur->next;
    }
    return NULL;
}

void addAuthor(AppState *app) {
    char name[50], surname[50];
    AuthorNode *node;
    AuthorNode *cur;

    printf("Yazar Adi: "); scanf(" %49s", name);
    printf("Yazar Soyadi: "); scanf(" %49s", surname);

    node = (AuthorNode *)malloc(sizeof(AuthorNode));
    node->authorID = app->nextAuthorID++;
    strcpy(node->name, name);
    strcpy(node->surname, surname);
    node->next = NULL;

    if (!app->authorHead) {
        app->authorHead = node;
    } else {
        cur = app->authorHead;
        while (cur->next) cur = cur->next;
        cur->next = node;
    }
    saveAuthors(app);
    printf("Yazar eklendi. ID: %d\n", node->authorID);
}

void deleteAuthor(AppState *app) {
    int id, i;
    AuthorNode *cur = app->authorHead, *prev = NULL;

    printf("Silinecek Yazar ID: "); scanf("%d", &id);
    while (cur && cur->authorID != id) { prev = cur; cur = cur->next; }
    if (!cur) { printf("Yazar bulunamadi.\n"); return; }
    if (prev) prev->next = cur->next;
    else app->authorHead = cur->next;
    free(cur);

    for (i = 0; i < app->bookAuthorCount; i++)
        if (app->bookAuthors[i].authorID == id)
            app->bookAuthors[i].authorID = -1;
    saveBookAuthors(app);
    saveAuthors(app);
    printf("Yazar silindi ve ilgili eslesimler guncellendi.\n");
}

void updateAuthor(AppState *app) {
    int id;
    AuthorNode *cur;
    printf("Guncellenecek Yazar ID: "); scanf("%d", &id);
    cur = findAuthorByID(app, id);
    if (!cur) { printf("Yazar bulunamadi.\n"); return; }
    printf("Yeni Ad [%s]: ", cur->name); scanf(" %49s", cur->name);
    printf("Yeni Soyad [%s]: ", cur->surname); scanf(" %49s", cur->surname);
    saveAuthors(app);
    printf("Yazar guncellendi.\n");
}

void listAuthors(AppState *app) {
    AuthorNode *cur = app->authorHead;
    if (!cur) {
		printf("Kayitli yazar yok.\n"); 
		return; 
	}
    printf("%-5s %-20s %-20s\n", "ID", "Ad", "Soyad");
    printf("%-5s %-20s %-20s\n", "---", "---", "---");
    while (cur) {
        printf("%-5d %-20s %-20s\n", cur->authorID, cur->name, cur->surname);
        cur = cur->next;
    }
}

void displayAuthorInfo(AppState *app) {
    char name[50], surname[50];
    AuthorNode *a;
    int i, found = 0;

    printf("Yazar Adi: "); scanf(" %49s", name);
    printf("Yazar Soyadi: "); scanf(" %49s", surname);
    a = findAuthorByName(app, name, surname);
    if (!a) { printf("Yazar bulunamadi.\n"); return; }
    printf("\n--- Yazar Bilgileri ---\n");
    printf("ID: %d  Ad: %s  Soyad: %s\n", a->authorID, a->name, a->surname);
    printf("\nBu yazarin kitaplari:\n");

    for (i = 0; i < app->bookAuthorCount; i++) {
        if (app->bookAuthors[i].authorID == a->authorID) {
            BookNode *b = findBookByISBN(app, app->bookAuthors[i].isbn);
            if (b) {
                printf("  - %s (ISBN: %s)\n", b->title, b->isbn);
                found = 1;
            }
        }
    }
    if (!found) printf("  (Bu yazara ait kitap kaydi yok)\n");
}

void addStudent(AppState *app) {
    char name[50], surname[50]; long long id;
    printf("Ad: "); scanf(" %49s", name);
    printf("Soyad: "); scanf(" %49s", surname);
    printf("8 Haneli Ogrenci No: "); scanf("%lld", &id);

    if (id < 10000000 || id > 99999999) { printf("Gecersiz ogrenci numarasi (8 haneli olmali).\n"); return; }
    if (findStudentByID(app, id)) { printf("Bu ogrenci numarasi zaten kayitli.\n"); return; }

    if (app->studentCount >= app->studentCapacity) {
        app->studentCapacity = app->studentCapacity ? app->studentCapacity * 2 : 4;
        app->students = (Student *)realloc(app->students, app->studentCapacity * sizeof(Student));
    }
    app->students[app->studentCount].studentID = id;
    strcpy(app->students[app->studentCount].name, name);
    strcpy(app->students[app->studentCount].surname, surname);
    app->students[app->studentCount].score = 100;
    app->students[app->studentCount].active = 1;
    app->studentCount++;
    saveStudents(app);
    printf("Ogrenci eklendi.\n");
}

void deleteStudent(AppState *app) {
    long long id;
    Student *s;
    printf("Silinecek Ogrenci No: "); scanf("%lld", &id);
    s = findStudentByID(app, id);
    if (!s) { printf("Ogrenci bulunamadi.\n"); return; }
    s->active = 0;
    saveStudents(app);
    printf("Ogrenci silindi.\n");
}

void updateStudent(AppState *app) {
    long long id;
    Student *s;
    printf("Guncellenecek Ogrenci No: "); scanf("%lld", &id);
    s = findStudentByID(app, id);
    if (!s) { printf("Ogrenci bulunamadi.\n"); return; }
    printf("Yeni Ad [%s]: ", s->name); scanf(" %49s", s->name);
    printf("Yeni Soyad [%s]: ", s->surname); scanf(" %49s", s->surname);
    saveStudents(app);
    printf("Ogrenci guncellendi.\n");
}

void displayStudentInfo(AppState *app) {
    int choice, i, found = 0;
    Student *s = NULL;

    printf("1) ID ile ara  2) Ad-Soyad ile ara\nSecim: "); scanf("%d", &choice);
    if (choice == 1) {
        long long id; printf("Ogrenci No: "); scanf("%lld", &id);
        s = findStudentByID(app, id);
    } else {
        char name[50], sur[50];
        printf("Ad: "); scanf(" %49s", name);
        printf("Soyad: "); scanf(" %49s", sur);
        s = findStudentByName(app, name, sur);
    }
    if (!s) { printf("Ogrenci bulunamadi.\n"); return; }
    printf("\n--- Ogrenci Bilgileri ---\n");
    printf("No: %lld  Ad: %s  Soyad: %s  Puan: %d\n", s->studentID, s->name, s->surname, s->score);
    printf("\nKitap Hareketleri:\n");

    for (i = 0; i < app->transCount; i++) {
        if (app->transactions[i].studentID == s->studentID) {
            printf("  TagNo: %-25s  Islem: %s  Tarih: %s\n",
                app->transactions[i].tagNo,
                app->transactions[i].transType == 0 ? "ODUNC ALMA" : "TESLIM",
                app->transactions[i].date);
            found = 1;
        }
    }
    if (!found) printf("  (Kitap hareketi yok)\n");
}

void listStudentsNotReturned(AppState *app) {
    int i, j, found = 0, returned;
    Student *s;

    printf("\n--- Kitap Teslim Etmemis Ogrenciler ---\n");
    for (i = 0; i < app->transCount; i++) {
        if (app->transactions[i].transType == 0) {
            returned = 0;
            for (j = i + 1; j < app->transCount && !returned; j++) {
                if (strcmp(app->transactions[j].tagNo, app->transactions[i].tagNo) == 0 &&
                    app->transactions[j].studentID == app->transactions[i].studentID &&
                    app->transactions[j].transType == 1) {
                    returned = 1;
                }
            }
            if (!returned) {
                s = findStudentByID(app, app->transactions[i].studentID);
                printf("  Ogrenci: %s %s (%lld)  Kitap: %s  Tarih: %s\n",
                    s ? s->name : "?", s ? s->surname : "?",
                    app->transactions[i].studentID,
                    app->transactions[i].tagNo,
                    app->transactions[i].date);
                found = 1;
            }
        }
    }
    if (!found) printf("  (Teslim etmemis ogrenci yok)\n");
}

void listPenalizedStudents(AppState *app) {
    int i, found = 0;
    printf("\n--- Cezali Ogrenciler (Puan < 100) ---\n");
    for (i = 0; i < app->studentCount; i++) {
        if (app->students[i].active && app->students[i].score < 100) {
            printf("  %lld  %s %s  Puan: %d\n",
                app->students[i].studentID, app->students[i].name,
                app->students[i].surname, app->students[i].score);
            found = 1;
        }
    }
    if (!found) printf("  (Cezali ogrenci yok)\n");
}

void listAllStudents(AppState *app) {
    int i;
    printf("\n--- Tum Ogrenciler ---\n");
    printf("%-12s %-20s %-20s %-6s\n", "No", "Ad", "Soyad", "Puan");
    printf("%-12s %-20s %-20s %-6s\n", "---", "---", "---", "---");
    for (i = 0; i < app->studentCount; i++) {
        if (app->students[i].active)
            printf("%-12lld %-20s %-20s %-6d\n",
                app->students[i].studentID, app->students[i].name,
                app->students[i].surname, app->students[i].score);
    }
}

void insertBookSorted(AppState *app, BookNode *node) {
    int cmp, cmp2, stop = 0;
    BookNode *cur;

    if (!app->bookHead) {
        app->bookHead = node;
        return;
    }
    cmp = strcmp(node->title, app->bookHead->title);
    cmp2 = strcmp(node->isbn, app->bookHead->isbn);
    if (cmp < 0 || (cmp == 0 && cmp2 < 0)) {
        node->next = app->bookHead;
        app->bookHead = node;
        return;
    }
    cur = app->bookHead;
    while (cur->next && !stop) {
        int c = strcmp(node->title, cur->next->title);
        int c2 = strcmp(node->isbn, cur->next->isbn);
        if (c < 0 || (c == 0 && c2 < 0)) {
            stop = 1;
        } else {
            cur = cur->next;
        }
    }
    node->next = cur->next;
    cur->next = node;
}

void addBook(AppState *app) {
    char title[100], isbn[14]; int qty, i;
    BookNode *node;

    printf("Kitap Adi: "); scanf(" %99[^\n]", title);
    printf("ISBN (13 hane): "); scanf(" %13s", isbn);
    if (strlen(isbn) != 13) { printf("ISBN 13 haneli olmalidir.\n"); return; }
    printf("Adet: "); scanf("%d", &qty);
    if (qty <= 0) { printf("Gecersiz adet.\n"); return; }

    if (findBookByISBN(app, isbn)) { printf("Bu ISBN zaten kayitli.\n"); return; }

    node = (BookNode *)malloc(sizeof(BookNode));
    strcpy(node->title, title);
    strcpy(node->isbn, isbn);
    node->quantity = qty;
    node->copies = (BookCopy *)malloc(qty * sizeof(BookCopy));
    for (i = 0; i < qty; i++) {
        sprintf(node->copies[i].tagNo, "%s_%d", isbn, i + 1);
        node->copies[i].statusType = STATUS_SHELF;
        strcpy(node->copies[i].status.onShelf, "RAFTA");
    }
    node->next = NULL;
    insertBookSorted(app, node);
    saveBooks(app);
    printf("Kitap eklendi. Etiket numaralari olusturuldu.\n");
}

void deleteBook(AppState *app) {
    char isbn[14];
    int i;
    BookNode *cur = app->bookHead, *prev = NULL;

    printf("Silinecek Kitap ISBN: "); scanf(" %13s", isbn);
    while (cur && strcmp(cur->isbn, isbn) != 0) { prev = cur; cur = cur->next; }
    if (!cur) { printf("Kitap bulunamadi.\n"); return; }
    
    for (i = 0; i < cur->quantity; i++) {
        if (cur->copies[i].statusType == STATUS_BORROWED) {
            printf("Odunc kitap oldugu icin silinemez.\n"); return;
        }
    }
    if (prev) prev->next = cur->next;
    else app->bookHead = cur->next;
    free(cur->copies);
    free(cur);
    saveBooks(app);
    printf("Kitap silindi.\n");
}

void updateBook(AppState *app) {
    char isbn[14], tmp[100];
    BookNode *b;

    printf("Guncellenecek Kitap ISBN: "); scanf(" %13s", isbn);
    b = findBookByISBN(app, isbn);
    if (!b) { printf("Kitap bulunamadi.\n"); return; }
    printf("Yeni Ad [%s]: ", b->title);
    scanf(" %99[^\n]", tmp);
    if (strlen(tmp) > 0) strcpy(b->title, tmp);
    saveBooks(app);
    printf("Kitap guncellendi.\n");
}

void displayBookInfo(AppState *app) {
    char title[100];
    BookNode *b;
    int i, found = 0;
    AuthorNode *a;

    printf("Kitap Adi: "); scanf(" %99[^\n]", title);
    b = findBookByTitle(app, title);
    if (!b) { printf("Kitap bulunamadi.\n"); return; }
    printf("\n--- Kitap Bilgileri ---\n");
    printf("Ad: %s  ISBN: %s  Adet: %d\n", b->title, b->isbn, b->quantity);
    printf("\nKopyalar:\n");
    for (i = 0; i < b->quantity; i++) {
        printf("  Etiket: %-25s  Durum: ", b->copies[i].tagNo);
        if (b->copies[i].statusType == STATUS_SHELF)
            printf("RAFTA\n");
        else
            printf("Odunc (%lld)\n", b->copies[i].status.studentID);
    }
    printf("\nYazarlar:\n");
    for (i = 0; i < app->bookAuthorCount; i++) {
        if (strcmp(app->bookAuthors[i].isbn, b->isbn) == 0 && app->bookAuthors[i].authorID != -1) {
            a = findAuthorByID(app, app->bookAuthors[i].authorID);
            if (a) { printf("  - %s %s (ID: %d)\n", a->name, a->surname, a->authorID); found = 1; }
        }
    }
    if (!found) printf("  (Yazar eslesimi yok)\n");
}

void listBooksOnShelf(AppState *app) {
    BookNode *cur = app->bookHead;
    int i, found = 0;

    printf("\n--- Raftaki Kitaplar ---\n");
    while (cur) {
        for (i = 0; i < cur->quantity; i++) {
            if (cur->copies[i].statusType == STATUS_SHELF) {
                printf("  %s  ISBN: %s  Etiket: %s\n", cur->title, cur->isbn, cur->copies[i].tagNo);
                found = 1;
            }
        }
        cur = cur->next;
    }
    if (!found) printf("  (Rafta kitap yok)\n");
}

void listBooksNotReturnedOnTime(AppState *app) {
    char today[12]; 
    int i, j, found = 0, returned, days;
    
    printf("Bugunun tarihini girin (GG.AA.YYYY): ");
    scanf(" %11s", today);

    printf("\n--- Zamaninda Teslim Edilmeyen Kitaplar (>15 gun) ---\n");
    for (i = 0; i < app->transCount; i++) {
        if (app->transactions[i].transType == 0) {
            returned = 0;
            for (j = i + 1; j < app->transCount && !returned; j++) {
                if (strcmp(app->transactions[j].tagNo, app->transactions[i].tagNo) == 0 &&
                    app->transactions[j].studentID == app->transactions[i].studentID &&
                    app->transactions[j].transType == 1) {
                    days = daysBetween(app->transactions[i].date, app->transactions[j].date);
                    if (days > 15) {
                        printf("  TagNo: %s  Ogrenci: %lld  Odunc: %s  Teslim: %s  (%d gun)\n",
                            app->transactions[i].tagNo, app->transactions[i].studentID,
                            app->transactions[i].date, app->transactions[j].date, days);
                        found = 1;
                    }
                    returned = 1;
                }
            }
            if (!returned) {
                days = daysBetween(app->transactions[i].date, today);
                if (days > 15) {
                    printf("  TagNo: %s  Ogrenci: %lld  Odunc: %s  (Hala teslim edilmedi, %d gun)\n",
                        app->transactions[i].tagNo, app->transactions[i].studentID,
                        app->transactions[i].date, days);
                    found = 1;
                }
            }
        }
    }
    if (!found) printf("  (Zamaninda teslim edilmeyen kitap yok)\n");
}

void matchBookAuthor(AppState *app) {
    char isbn[14]; int authorID, i;
    printf("ISBN: "); scanf(" %13s", isbn);
    printf("Yazar ID: "); scanf("%d", &authorID);

    if (!findBookByISBN(app, isbn)) { printf("Kitap bulunamadi.\n"); return; }
    if (!findAuthorByID(app, authorID)) { printf("Yazar bulunamadi.\n"); return; }

    for (i = 0; i < app->bookAuthorCount; i++) {
        if (strcmp(app->bookAuthors[i].isbn, isbn) == 0 && app->bookAuthors[i].authorID == authorID) {
            printf("Bu eslestirme zaten mevcut.\n"); return;
        }
    }

    if (app->bookAuthorCount >= app->bookAuthorCapacity) {
        app->bookAuthorCapacity = app->bookAuthorCapacity ? app->bookAuthorCapacity * 2 : 4;
        app->bookAuthors = (BookAuthor *)realloc(app->bookAuthors, app->bookAuthorCapacity * sizeof(BookAuthor));
    }
    strcpy(app->bookAuthors[app->bookAuthorCount].isbn, isbn);
    app->bookAuthors[app->bookAuthorCount].authorID = authorID;
    app->bookAuthorCount++;
    saveBookAuthors(app);
    printf("Kitap-Yazar eslesimi yapildi.\n");
}

void updateBookAuthor(AppState *app) {
    char isbn[14]; int oldAuthorID, newAuthorID, i, found = 0;

    printf("ISBN: "); scanf(" %13s", isbn);
    printf("Eski Yazar ID: "); scanf("%d", &oldAuthorID);
    printf("Yeni Yazar ID: "); scanf("%d", &newAuthorID);

    if (!findBookByISBN(app, isbn)) { printf("Kitap bulunamadi.\n"); return; }
    if (!findAuthorByID(app, newAuthorID)) { printf("Yeni yazar bulunamadi.\n"); return; }

    for (i = 0; i < app->bookAuthorCount && !found; i++) {
        if (strcmp(app->bookAuthors[i].isbn, isbn) == 0 && app->bookAuthors[i].authorID == oldAuthorID) {
            app->bookAuthors[i].authorID = newAuthorID;
            found = 1;
        }
    }
    if (!found) { printf("Eslestirme bulunamadi.\n"); return; }
    saveBookAuthors(app);
    printf("Yazar guncellendi.\n");
}

void addTransaction(AppState *app, const char *tagNo, long long sid, int type, const char *date) {
    if (app->transCount >= app->transCapacity) {
        app->transCapacity = app->transCapacity ? app->transCapacity * 2 : 8;
        app->transactions = (Transaction *)realloc(app->transactions, app->transCapacity * sizeof(Transaction));
    }
    strcpy(app->transactions[app->transCount].tagNo, tagNo);
    app->transactions[app->transCount].studentID = sid;
    app->transactions[app->transCount].transType = type;
    strcpy(app->transactions[app->transCount].date, date);
    app->transCount++;
}

void borrowBook(AppState *app) {
    char isbn[14], date[12]; 
    long long sid;
    Student *s;
    BookNode *b;
    int i, idx = -1;

    printf("Ogrenci No: "); scanf("%lld", &sid);
    printf("ISBN: "); scanf(" %13s", isbn);

    s = findStudentByID(app, sid);
    if (!s) { printf("Ogrenci bulunamadi.\n"); return; }
    if (s->score < 0) { printf("Kitap verilemez: Ogrenci puani negatif.\n"); return; }

    b = findBookByISBN(app, isbn);
    if (!b) { printf("Kitap bulunamadi.\n"); return; }

    for (i = 0; i < b->quantity && idx == -1; i++) {
        if (b->copies[i].statusType == STATUS_SHELF) { idx = i; }
    }
    if (idx == -1) { printf("ISLEM BASARISIZ: Tum kopyalar oduncte.\n"); return; }

    printf("Odunc alma tarihini girin (GG.AA.YYYY): ");
    scanf(" %11s", date);

    b->copies[idx].statusType = STATUS_BORROWED;
    b->copies[idx].status.studentID = sid;
    addTransaction(app, b->copies[idx].tagNo, sid, 0, date);
    saveBooks(app);
    saveTransactions(app);
    printf("Kitap odunc verildi. Etiket: %s  Tarih: %s\n", b->copies[idx].tagNo, date);
}

void returnBook(AppState *app) {
    char tagNo[30], borrowDate[12] = "", today[12]; 
    long long sid;
    Student *s;
    BookNode *b;
    int copyIdx, i, days, foundTrans = 0;

    printf("Ogrenci No: "); scanf("%lld", &sid);
    printf("Kitap Etiket No: "); scanf(" %29s", tagNo);

    s = findStudentByID(app, sid);
    if (!s) { printf("Ogrenci bulunamadi.\n"); return; }

    b = findBookByTagNo(app, tagNo, &copyIdx);
    if (!b) { printf("Kitap bulunamadi.\n"); return; }
    if (b->copies[copyIdx].statusType != STATUS_BORROWED ||
        b->copies[copyIdx].status.studentID != sid) {
        printf("Bu kitap bu ogrencide kayitli degil.\n"); return;
    }

    for (i = app->transCount - 1; i >= 0 && !foundTrans; i--) {
        if (strcmp(app->transactions[i].tagNo, tagNo) == 0 &&
            app->transactions[i].studentID == sid &&
            app->transactions[i].transType == 0) {
            strcpy(borrowDate, app->transactions[i].date); 
            foundTrans = 1;
        }
    }

    printf("Teslim tarihini girin (GG.AA.YYYY): ");
    scanf(" %11s", today);

    days = daysBetween(borrowDate, today);

    b->copies[copyIdx].statusType = STATUS_SHELF;
    strcpy(b->copies[copyIdx].status.onShelf, "RAFTA");
    addTransaction(app, tagNo, sid, 1, today);

    if (days > 15) {
        s->score -= 10;
        printf("GECIKME CEZASI: %d gun gecikme, -10 puan. Yeni puan: %d\n", days, s->score);
        saveStudents(app);
    }

    saveBooks(app);
    saveTransactions(app);
    printf("Kitap teslim alindi. Tarih: %s\n", today);
}

void borrowReturnMenu(AppState *app) {
    int ch;
    printf("1) Odunc Al  2) Teslim Et\nSecim: "); scanf("%d", &ch);
    if (ch == 1) borrowBook(app);
    else if (ch == 2) returnBook(app);
    else printf("Gecersiz secim.\n");
}

typedef void (*StudentOp)(AppState *);

void studentMenu(AppState *app) {
    StudentOp ops[] = {
        NULL,
        NULL,
        displayStudentInfo,
        listStudentsNotReturned,
        listPenalizedStudents,
        listAllStudents,
        borrowReturnMenu
    };
    int ch, s;
    do {
        printf("\n=== OGRENCI ISLEMLERI ===\n");
        printf("1) Ogrenci Ekle/Sil/Guncelle\n");
        printf("2) Ogrenci Bilgisi Goruntule\n");
        printf("3) Kitap Teslim Etmemis Ogrencileri Listele\n");
        printf("4) Cezali Ogrencileri Listele\n");
        printf("5) Tum Ogrencileri Listele\n");
        printf("6) Kitap Odunc Al/Teslim Et\n");
        printf("0) Ana Menu\nSecim: ");
        scanf("%d", &ch);
        if (ch == 1) {
            printf("1-Ekle 2-Sil 3-Guncelle: "); scanf("%d", &s);
            if (s == 1) addStudent(app);
            else if (s == 2) deleteStudent(app);
            else if (s == 3) updateStudent(app);
        } else if (ch >= 2 && ch <= 6) {
            ops[ch](app);
        }
    } while (ch != 0);
}

void bookMenu(AppState *app) {
    int ch, s;
    do {
        printf("\n=== KITAP ISLEMLERI ===\n");
        printf("7)  Kitap Ekle/Sil/Guncelle\n");
        printf("8)  Kitap Bilgisi Goruntule\n");
        printf("9)  Raftaki Kitaplari Listele\n");
        printf("10) Zamaninda Teslim Edilmeyen Kitaplari Listele\n");
        printf("11) Kitap-Yazar Eslestir\n");
        printf("12) Kitabin Yazarini Guncelle\n");
        printf("0)  Ana Menu\nSecim: ");
        scanf("%d", &ch);
        if (ch == 7) {
            printf("1-Ekle 2-Sil 3-Guncelle: "); scanf("%d", &s);
            if (s == 1) addBook(app);
            else if (s == 2) deleteBook(app);
            else if (s == 3) updateBook(app);
        } else if (ch == 8)  displayBookInfo(app);
        else if (ch == 9)  listBooksOnShelf(app);
        else if (ch == 10) listBooksNotReturnedOnTime(app);
        else if (ch == 11) matchBookAuthor(app);
        else if (ch == 12) updateBookAuthor(app);
    } while (ch != 0);
}

void authorMenu(AppState *app) {
    int ch, s;
    do {
        printf("\n=== YAZAR ISLEMLERI ===\n");
        printf("13) Yazar Ekle/Sil/Guncelle\n");
        printf("14) Yazar Bilgisi Goruntule\n");
        printf("15) Tum Yazarlari Listele\n");
        printf("0)  Ana Menu\nSecim: ");
        scanf("%d", &ch);
        if (ch == 13) {
            printf("1-Ekle 2-Sil 3-Guncelle: "); scanf("%d", &s);
            if (s == 1) addAuthor(app);
            else if (s == 2) deleteAuthor(app);
            else if (s == 3) updateAuthor(app);
        } else if (ch == 14) displayAuthorInfo(app);
        else if (ch == 15) listAuthors(app);
    } while (ch != 0);
}

void initApp(AppState *app) {
    app->authorHead = NULL;
    app->nextAuthorID = 1;
    app->students = NULL;
    app->studentCount = 0;
    app->studentCapacity = 0;
    app->bookHead = NULL;
    app->bookAuthors = NULL;
    app->bookAuthorCount = 0;
    app->bookAuthorCapacity = 0;
    app->transactions = NULL;
    app->transCount = 0;
    app->transCapacity = 0;
}

void loadAll(AppState *app) {
    loadAuthors(app);
    loadStudents(app);
    loadBooks(app);
    loadBookAuthors(app);
    loadTransactions(app);
}

void freeAll(AppState *app) {
    AuthorNode *cur = app->authorHead;
    BookNode *bcur = app->bookHead;
    
    while (cur) { AuthorNode *n = cur->next; free(cur); cur = n; }
    while (bcur) { BookNode *n = bcur->next; free(bcur->copies); free(bcur); bcur = n; }
    
    free(app->students);
    free(app->bookAuthors);
    free(app->transactions);
}



int main(){
    AppState app;
    int ch;
    
    initApp(&app);
    loadAll(&app);

    printf("=============================\n");
    printf(" Kutuphane Otomasyon Sistemi\n");
    printf("=============================\n");

    do {
        printf("\n=== ANA MENU ===\n");
        printf("1) Ogrenci Islemleri\n");
        printf("2) Kitap Islemleri\n");
        printf("3) Yazar Islemleri\n");
        printf("0) Cikis\nSecim: ");
        scanf("%d", &ch);
        if (ch == 1) studentMenu(&app);
        else if (ch == 2) bookMenu(&app);
        else if (ch == 3) authorMenu(&app);
    } while (ch != 0);

    freeAll(&app);
    printf("Program sonlandirildi.\n");
    return 0;
}
