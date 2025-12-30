#ifndef LIBCSV_H
#define LIBCSV_H

#define LIBCSV_ROW_MAX_CHAR 4096
#define LIBCSV_OK 0
#define LIBCSV_NOK 1
#define LIBCSV_SEPARATOR ","

#define UTIL_STRCPY(dest, src)                                                  \
{                                                                               \
    if ((src) == NULL)                                                          \
    {                                                                           \
        (dest) = NULL;                                                          \
    } else                                                                      \
    {                                                                           \
        (dest) = malloc(strlen(src) + 1);                                       \
        if ((dest) == NULL) {                                                   \
            printf("Error allocating memory when copying string.\n");           \
        } else {                                                                \
            strcpy((dest), (src));                                              \
        }                                                                       \
    }                                                                           \
}

#include <stddef.h>
#include <stdio.h>

/**
 * Définition des structures de données
 */

typedef enum {
    CSV_TYPE_INTEGER,
    CSV_TYPE_FLOAT,
    CSV_TYPE_STRING
} CsvType;

typedef union {
    int i;
    float f;
    char *s;
} CsvValue;

typedef struct {
    size_t index;
    char* name;
    CsvType type;
} CsvColumn;

typedef struct {
    CsvType type;
    CsvValue value;
} CsvCell;

typedef struct {
    CsvCell *cells;
} CsvRow;

typedef struct {
    char* source;
    CsvColumn* columns;
    size_t columns_count;
    CsvRow* rows;
    size_t rows_count;
} CsvTable;

typedef struct {
    int status;
    CsvCell data;
} CsvStatResult;

/**
 * Définition des fonctions principales des fichiers CSV
 */
int libcsv_read_file(char* filepath, CsvTable* dataframe);

int libcsv_get_metadata(FILE* csv_file, char*** columns, char*** columns_type, size_t* columns_count, size_t* rows_count);

int libcsv_get_data(FILE* csv_file, CsvTable* dataframe_buffer);

void libcsv_free_data(CsvTable* table);

void libcsv_print_table(CsvTable* dataframe);

/**
 * Définition des fonctions utilitaires
 */
void libcsv_trim(char *s);

int libcsv_is_integer(const char *s);

int libcsv_is_float(const char *s);

char* libcsv_infer_column_type_by_value(char *s);

CsvColumn* libcsv_get_column_by_name(CsvTable* dataframe, const char* column_name);

void libcsv_print_result(char* label, CsvStatResult* result);

int libcsv_compare_ints(const void *a, const void *b);

int libcsv_compare_floats(const void *a, const void *b);

/**
 * Définition des fonctions statistiques
 */
CsvStatResult libcsv_min(CsvTable* dataframe, char* column_name);

CsvStatResult libcsv_max(CsvTable* dataframe, char* column_name);

CsvStatResult libcsv_mean(CsvTable* dataframe, char* column_name);

CsvStatResult libcsv_median(CsvTable* dataframe, char* column_name);

CsvStatResult libcsv_std_dev(CsvTable* dataframe, char* column_name);

void libcsv_summary(CsvTable* dataframe, char* column_name);

#endif
