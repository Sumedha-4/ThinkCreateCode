#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALPHA_SIZE 26
#define MAX_LEN 256

typedef struct {
    int r;
    int c;
} Cell;

typedef struct TrieNode {
    struct TrieNode *children[ALPHA_SIZE];
    char *word;
} TrieNode;

static const int DIRS[4][2] = {
    {1, 0}, {-1, 0}, {0, 1}, {0, -1}
};

static TrieNode *create_trie_node(void) {
    TrieNode *node = (TrieNode *)calloc(1, sizeof(TrieNode));
    if (!node) {
        fprintf(stderr, "Memory allocation failed.\n");
        exit(EXIT_FAILURE);
    }
    return node;
}

static void free_trie(TrieNode *node) {
    if (!node) return;
    for (int i = 0; i < ALPHA_SIZE; i++) {
        free_trie(node->children[i]);
    }
    free(node->word);
    free(node);
}

static void insert_word(TrieNode *root, const char *word) {
    TrieNode *curr = root;
    for (size_t i = 0; word[i] != '\0'; i++) {
        int idx = word[i] - 'a';
        if (idx < 0 || idx >= ALPHA_SIZE) continue;
        if (!curr->children[idx]) {
            curr->children[idx] = create_trie_node();
        }
        curr = curr->children[idx];
    }
    if (!curr->word) {
        curr->word = (char *)malloc(strlen(word) + 1);
        if (!curr->word) {
            fprintf(stderr, "Memory allocation failed.\n");
            exit(EXIT_FAILURE);
        }
        strcpy(curr->word, word);
    }
}

static int read_int_with_min(const char *prompt, int min_val) {
    int val;
    while (true) {
        printf("%s", prompt);
        if (scanf("%d", &val) == 1 && val >= min_val) {
            return val;
        }
        printf("Please enter an integer greater than or equal to %d.\n", min_val);
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
}

static bool is_valid_lowercase(const char *s, size_t expected_len) {
    size_t len = strlen(s);
    if (len == 0) return false;
    if (expected_len > 0 && len != expected_len) return false;
    for (size_t i = 0; i < len; i++) {
        if (s[i] < 'a' || s[i] > 'z') {
            return false;
        }
    }
    return true;
}

static void read_lowercase_token(char *buf, size_t buf_size, size_t expected_len, const char *err_msg) {
    while (true) {
        if (scanf("%255s", buf) == 1 && is_valid_lowercase(buf, expected_len)) {
            buf[buf_size - 1] = '\0';
            return;
        }
        printf("%s", err_msg);
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
}

static void print_row_col_grid(int rows, int cols, char **grid) {
    printf("\nGrid layout (%dx%d):\n", rows, cols);
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (c > 0) printf(" ");
            printf("%c", grid[r][c]);
        }
        printf("\n");
    }
    printf("\n");
}

static void dfs(
    int rows,
    int cols,
    char **grid,
    int r,
    int c,
    TrieNode *node,
    bool **visited,
    Cell *path,
    int depth,
    char **matched_words,
    Cell **matched_paths,
    int *matched_lens,
    int *matched_count
) {
    if (r < 0 || c < 0 || r >= rows || c >= cols || visited[r][c]) {
        return;
    }

    int idx = grid[r][c] - 'a';
    if (idx < 0 || idx >= ALPHA_SIZE || !node->children[idx]) {
        return;
    }

    TrieNode *next = node->children[idx];
    visited[r][c] = true;
    path[depth].r = r;
    path[depth].c = c;
    int new_depth = depth + 1;

    if (next->word != NULL) {
        bool already_found = false;
        for (int i = 0; i < *matched_count; i++) {
            if (strcmp(matched_words[i], next->word) == 0) {
                already_found = true;
                break;
            }
        }
        if (!already_found) {
            int k = *matched_count;
            matched_words[k] = (char *)malloc(strlen(next->word) + 1);
            strcpy(matched_words[k], next->word);

            matched_paths[k] = (Cell *)malloc((size_t)new_depth * sizeof(Cell));
            memcpy(matched_paths[k], path, (size_t)new_depth * sizeof(Cell));
            matched_lens[k] = new_depth;
            (*matched_count)++;
        }
    }

    for (int d = 0; d < 4; d++) {
        dfs(
            rows, cols, grid,
            r + DIRS[d][0], c + DIRS[d][1],
            next, visited, path, new_depth,
            matched_words, matched_paths, matched_lens, matched_count
        );
    }

    visited[r][c] = false;
}

static void print_path(const Cell *path, int len) {
    for (int i = 0; i < len; i++) {
        if (i > 0) printf("->");
        printf("(%d,%d)", path[i].r + 1, path[i].c + 1);
    }
}

static void print_combined_grid(
    int rows,
    int cols,
    char **grid,
    Cell *const *matched_paths,
    const int *matched_lens,
    int matched_count
) {
    bool *combined = (bool *)calloc((size_t)rows * (size_t)cols, sizeof(bool));
    for (int i = 0; i < matched_count; i++) {
        for (int j = 0; j < matched_lens[i]; j++) {
            int r = matched_paths[i][j].r;
            int c = matched_paths[i][j].c;
            combined[r * cols + c] = true;
        }
    }

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (c > 0) printf(" ");
            if (combined[r * cols + c]) {
                printf("%c", (char)toupper((unsigned char)grid[r][c]));
            } else {
                printf(".");
            }
        }
        printf("\n");
    }

    free(combined);
}

int main(void) {
    int rows = read_int_with_min("Enter the number of Row: ", 1);
    int cols = read_int_with_min("Enter the number of column: ", 1);

    char **grid = (char **)malloc((size_t)rows * sizeof(char *));
    bool **visited = (bool **)malloc((size_t)rows * sizeof(bool *));
    char **row_strs = (char **)malloc((size_t)rows * sizeof(char *));

    for (int r = 0; r < rows; r++) {
        grid[r] = (char *)malloc((size_t)cols * sizeof(char));
        visited[r] = (bool *)calloc((size_t)cols, sizeof(bool));
        row_strs[r] = (char *)malloc((size_t)cols + 1);
    }

    printf("Enter the words which you want the grid to contain:\n");
    for (int r = 0; r < rows; r++) {
        char buf[MAX_LEN];
        char err[128];
        snprintf(err, sizeof(err), "Row %d must have %d lowercase letters (a-z). Re-enter: ", r + 1, cols);
        read_lowercase_token(buf, sizeof(buf), (size_t)cols, err);
        strcpy(row_strs[r], buf);
        for (int c = 0; c < cols; c++) {
            grid[r][c] = buf[c];
        }
    }

    printf("The grid contains:[");
    for (int r = 0; r < rows; r++) {
        if (r > 0) printf("/");
        printf("%s", row_strs[r]);
    }
    printf("]\n");

    print_row_col_grid(rows, cols, grid);

    int dict_count = read_int_with_min("How many words do you want in the dictionary? ", 0);

    char **dict_words = NULL;
    int unique_count = 0;
    TrieNode *root = create_trie_node();

    if (dict_count > 0) {
        dict_words = (char **)malloc((size_t)dict_count * sizeof(char *));
        printf(
            "Enter the dictionary (make sure the words can go horizontally and vertically "
            "without going diagonally through the grid, overlapping is not allowed) :\n"
        );
        for (int i = 0; i < dict_count; i++) {
            char buf[MAX_LEN];
            char err[128];
            snprintf(err, sizeof(err), "Word #%d must contain only lowercase letters (a-z). Re-enter: ", i + 1);
            read_lowercase_token(buf, sizeof(buf), 0, err);

            bool dup = false;
            for (int j = 0; j < unique_count; j++) {
                if (strcmp(dict_words[j], buf) == 0) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                dict_words[unique_count] = (char *)malloc(strlen(buf) + 1);
                strcpy(dict_words[unique_count], buf);
                insert_word(root, buf);
                unique_count++;
            }
        }
    }

    printf("Your Dictionery:[");
    for (int i = 0; i < unique_count; i++) {
        if (i > 0) printf("/");
        printf("%s", dict_words[i]);
    }
    printf("]\n");

    int max_cells = rows * cols;
    Cell *path = (Cell *)malloc((size_t)max_cells * sizeof(Cell));
    char **matched_words = (char **)malloc((size_t)(unique_count > 0 ? unique_count : 1) * sizeof(char *));
    Cell **matched_paths = (Cell **)malloc((size_t)(unique_count > 0 ? unique_count : 1) * sizeof(Cell *));
    int *matched_lens = (int *)calloc((size_t)(unique_count > 0 ? unique_count : 1), sizeof(int));
    int matched_count = 0;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            dfs(
                rows, cols, grid, r, c, root, visited,
                path, 0, matched_words, matched_paths, matched_lens, &matched_count
            );
        }
    }

    if (matched_count == 0) {
        printf("The word which could get highlited in your grid: none\n");
    } else {
        printf("The word which could get highlited in your grid: ");
        for (int i = 0; i < matched_count; i++) {
            if (i > 0) printf(", ");
            printf("%s", matched_words[i]);
        }
        printf(".\n\nCombined highlighted grid:\n");
        print_combined_grid(rows, cols, grid, matched_paths, matched_lens, matched_count);

        printf("\nWord paths (1-based row,col):\n");
        for (int i = 0; i < matched_count; i++) {
            printf("  %s: ", matched_words[i]);
            print_path(matched_paths[i], matched_lens[i]);
            printf("\n");
        }
    }

    for (int i = 0; i < matched_count; i++) {
        free(matched_words[i]);
        free(matched_paths[i]);
    }
    free(matched_words);
    free(matched_paths);
    free(matched_lens);
    free(path);

    for (int i = 0; i < unique_count; i++) {
        free(dict_words[i]);
    }
    free(dict_words);
    free_trie(root);

    for (int r = 0; r < rows; r++) {
        free(grid[r]);
        free(visited[r]);
        free(row_strs[r]);
    }
    free(grid);
    free(visited);
    free(row_strs);

    return 0;
}