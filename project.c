#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_WORD 50
#define MAX_FILE 10
#define MAX_LINE 300
#define TABLE_SIZE 1000

// Structure to store where a word occurs
struct Occurrence {
    char filename[50];
    int line_number;
    struct Occurrence *next;
};

// Structure to store each word and its list of occurrences
struct WordNode {
    char word[MAX_WORD];
    struct Occurrence *occurrences;
    struct WordNode *next;
};

// Ranking structure
struct RankResult {
    char filename[50];
    int count;
    int lines[100]; // stores up to 100 line numbers per file
};

// Global hash table
struct WordNode* hashTable[TABLE_SIZE];

// ---------- Function Prototypes ----------
unsigned int hash(char *word);
void addWord(char *word, char *filename, int line);
struct WordNode* findWord(char *word);
void addOccurrence(struct WordNode *node, char *filename, int line);
void searchWord(char *query);
void displayAll();
void readFile(char *filename);
void toLowerCase(char *word);
int isValidWord(char *word);
void searchPhrase(char *phrase, char filenames[][50], int n);
void freeMemory();

// ---------- Helper Functions ----------
void toLowerCase(char *word) {
    for (int i = 0; word[i]; i++)
        word[i] = tolower(word[i]);
}

int isValidWord(char *word) {
    for (int i = 0; word[i]; i++) {
        if (!isalpha(word[i]))
            return 0;
    }
    return 1;
}

// Simple polynomial rolling hash
unsigned int hash(char *word) {
    unsigned int hashValue = 0;
    for (int i = 0; word[i]; i++)
        hashValue = (hashValue * 31 + tolower(word[i])) % TABLE_SIZE;
    return hashValue;
}

void addOccurrence(struct WordNode *node, char *filename, int line) {
    struct Occurrence *newOcc = malloc(sizeof(struct Occurrence));
    strcpy(newOcc->filename, filename);
    newOcc->line_number = line;
    newOcc->next = node->occurrences;
    node->occurrences = newOcc;
}

struct WordNode* findWord(char *word) {
    unsigned int index = hash(word);
    struct WordNode *temp = hashTable[index];
    while (temp != NULL) {
        if (strcmp(temp->word, word) == 0)
            return temp;
        temp = temp->next;
    }
    return NULL;
}

void addWord(char *word, char *filename, int line) {
    if (!isValidWord(word))
        return;

    toLowerCase(word);
    unsigned int index = hash(word);
    struct WordNode *found = findWord(word);

    if (found != NULL) {
        addOccurrence(found, filename, line);
        return;
    }

    struct WordNode *newNode = malloc(sizeof(struct WordNode));
    strcpy(newNode->word, word);
    newNode->occurrences = NULL;
    newNode->next = hashTable[index];
    hashTable[index] = newNode;
    addOccurrence(newNode, filename, line);
}

void readFile(char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Could not open file %s\n", filename);
        return;
    }

    char line[MAX_LINE];
    int line_num = 1;

    while (fgets(line, sizeof(line), fp)) {
        char *token = strtok(line, " ,.-!?\n\t");
        while (token != NULL) {
            addWord(token, filename, line_num);
            token = strtok(NULL, " ,.-!?\n\t");
        }
        line_num++;
    }

    fclose(fp);
}

// ---------- SEARCH FOR A WORD (WITH FREQUENCY + LINES) ----------
void searchWord(char *query) {
    toLowerCase(query);
    struct WordNode *node = findWord(query);

    if (node == NULL) {
        printf("\nNo matches found for \"%s\".\n", query);
        return;
    }

    struct RankResult results[MAX_FILE];
    int resultCount = 0;
    struct Occurrence *occ = node->occurrences;

    // Count occurrences per file and record line numbers
    while (occ != NULL) {
        int found = 0;
        for (int i = 0; i < resultCount; i++) {
            if (strcmp(results[i].filename, occ->filename) == 0) {
                results[i].lines[results[i].count] = occ->line_number;
                results[i].count++;
                found = 1;
                break;
            }
        }
        if (!found) {
            strcpy(results[resultCount].filename, occ->filename);
            results[resultCount].count = 1;
            results[resultCount].lines[0] = occ->line_number;
            resultCount++;
        }
        occ = occ->next;
    }

    // Sort results by frequency
    for (int i = 0; i < resultCount - 1; i++) {
        for (int j = i + 1; j < resultCount; j++) {
            if (results[j].count > results[i].count) {
                struct RankResult temp = results[i];
                results[i] = results[j];
                results[j] = temp;
            }
        }
    }

    // Display results
    printf("\nResults for \"%s\" (Ranked by frequency):\n", query);
    int total = 0;
    for (int i = 0; i < resultCount; i++) {
        printf("%d. %s – %d occurrences\n   → Lines: ", i + 1, results[i].filename, results[i].count);
        for (int j = 0; j < results[i].count; j++) {
            printf("%d", results[i].lines[j]);
            if (j < results[i].count - 1) printf(", ");
        }
        printf("\n");
        total += results[i].count;
    }
    printf("Total Occurrences: %d\n", total);
}

// ---------- PHRASE SEARCH (WITH FREQUENCY + LINES) ----------
void searchPhrase(char *phrase, char filenames[][50], int n) {
    char line[MAX_LINE];
    toLowerCase(phrase);
    printf("\nResults for phrase \"%s\":\n", phrase);

    struct RankResult results[MAX_FILE];
    int resultCount = 0;

    for (int i = 0; i < n; i++) {
        FILE *fp = fopen(filenames[i], "r");
        if (fp == NULL) continue;

        int line_num = 1;
        while (fgets(line, sizeof(line), fp)) {
            char temp[MAX_LINE];
            strcpy(temp, line);
            toLowerCase(temp);

            if (strstr(temp, phrase)) {
                int found = 0;
                for (int j = 0; j < resultCount; j++) {
                    if (strcmp(results[j].filename, filenames[i]) == 0) {
                        results[j].lines[results[j].count] = line_num;
                        results[j].count++;
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    strcpy(results[resultCount].filename, filenames[i]);
                    results[resultCount].count = 1;
                    results[resultCount].lines[0] = line_num;
                    resultCount++;
                }
            }
            line_num++;
        }
        fclose(fp);
    }

    if (resultCount == 0) {
        printf("No matches found for \"%s\".\n", phrase);
        return;
    }

    // Sort files by descending frequency
    for (int i = 0; i < resultCount - 1; i++) {
        for (int j = i + 1; j < resultCount; j++) {
            if (results[j].count > results[i].count) {
                struct RankResult temp = results[i];
                results[i] = results[j];
                results[j] = temp;
            }
        }
    }

    // Display
    int total = 0;
    for (int i = 0; i < resultCount; i++) {
        printf("%d. %s – %d occurrences\n   → Lines: ", i + 1, results[i].filename, results[i].count);
        for (int j = 0; j < results[i].count; j++) {
            printf("%d", results[i].lines[j]);
            if (j < results[i].count - 1) printf(", ");
        }
        printf("\n");
        total += results[i].count;
    }
    printf("Total Occurrences: %d\n", total);
}

// ---------- DISPLAY ALL ----------
void displayAll() {
    printf("\nAll Indexed Words (Hash Table):\n");
    for (int i = 0; i < TABLE_SIZE; i++) {
        struct WordNode *temp = hashTable[i];
        while (temp != NULL) {
            printf("\nWord: %s\n", temp->word);
            struct Occurrence *occ = temp->occurrences;
            while (occ != NULL) {
                printf("  [%s : line %d]\n", occ->filename, occ->line_number);
                occ = occ->next;
            }
            temp = temp->next;
        }
    }
}

// ---------- FREE MEMORY ----------
void freeMemory() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        struct WordNode *temp = hashTable[i];
        while (temp) {
            struct Occurrence *occ = temp->occurrences;
            while (occ) {
                struct Occurrence *tempOcc = occ;
                occ = occ->next;
                free(tempOcc);
            }
            struct WordNode *tempNode = temp;
            temp = temp->next;
            free(tempNode);
        }
    }
}

// ---------- MAIN ----------
int main() {
    int n;
    char filenames[MAX_FILE][50];
    char query[100];
    memset(hashTable, 0, sizeof(hashTable));

    printf("Enter number of files: ");
    scanf("%d", &n);
    getchar();

    for (int i = 0; i < n; i++) {
        printf("Enter file name %d: ", i + 1);
        scanf("%s", filenames[i]);
        readFile(filenames[i]);
    }

    int choice;
    do {
        printf("\n=============================\n");
        printf("   MULTI-FILE WORD FINDER\n");
        printf("=============================\n");
        printf("1. Search a word (ranked + lines)\n");
        printf("2. Search a phrase (ranked + lines)\n");
        printf("3. Display all indexed words\n");
        printf("4. Exit\n");
        printf("=============================\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        getchar();

        switch (choice) {
            case 1:
                printf("Enter word to search: ");
                scanf("%s", query);
                searchWord(query);
                break;

            case 2:
                printf("Enter phrase to search: ");
                fgets(query, sizeof(query), stdin);
                query[strcspn(query, "\n")] = '\0';
                searchPhrase(query, filenames, n);
                break;

            case 3:
                displayAll();
                break;

            case 4:
                printf("Exiting program...\n");
                freeMemory();
                break;

            default:
                printf("Invalid choice. Try again.\n");
        }
    } while (choice != 4);

    return 0;
}
