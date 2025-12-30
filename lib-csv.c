#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "lib-csv.h"

int main()
{
    printf("Reading CSV files!\n");

    char* visits_source_path = "data/visits_info.csv";
    char* employees_source_path = "data/employees.csv";
    char* patients_medinfo_source_path = "data/patients_medinfo.csv";
    char* records_source_path = "data/records.csv";

    CsvTable table_visits;
    CsvTable table_employees;
    CsvTable table_patients_medinfo;
    CsvTable table_records;

    // Récupération des données du CSV pour charger dans la variable "table"
    libcsv_read_file(visits_source_path, &table_visits);
    libcsv_read_file(employees_source_path, &table_employees);
    libcsv_read_file(patients_medinfo_source_path, &table_patients_medinfo);
    libcsv_read_file(records_source_path, &table_records);

    // Afficher le contenu de la variable "table" après lecture du fichier CSV
    libcsv_print_table(&table_visits);
    libcsv_print_table(&table_employees);
    libcsv_print_table(&table_patients_medinfo);
    libcsv_print_table(&table_records);

    // Libérer les mémoires allouées à la variable "table"
    libcsv_free_data(&table_visits);
    libcsv_free_data(&table_employees);
    libcsv_free_data(&table_patients_medinfo);
    libcsv_free_data(&table_records);

    return 0;
}



/**
 * Main functions implementations
 */

int libcsv_read_file(char* filepath, CsvTable* dataframe)
{
    // Lire le fichier source
    FILE* csv_file = fopen(filepath, "r");

    if (csv_file == NULL)
    {
        fprintf(stderr, "Erreur lors du chargement du fichier CSV : %s\n", filepath);
        exit(1);
    }

    // Copier le contenu du fichier CSV dans le dataframe en mémoire
    if (libcsv_get_data(csv_file, dataframe) != LIBCSV_OK) {
        fprintf(stderr, "Erreur lors de la lecture du CSV\n");
        fclose(csv_file);
        return LIBCSV_NOK;
    }

    UTIL_STRCPY(dataframe->source, filepath);

    // Fermer le fichier
    fclose(csv_file);

    return LIBCSV_OK;
}

int libcsv_get_metadata(FILE* csv_file, char*** columns, char*** columns_type, size_t* columns_count, size_t* rows_count)
{
    char header_row[LIBCSV_ROW_MAX_CHAR];
    if (!fgets(header_row, LIBCSV_ROW_MAX_CHAR, csv_file)) {
        *columns = NULL;
        *columns_count = 0;
        return LIBCSV_NOK;
    }

    // Créer une copie du header pour un second passage
    char header_copy[LIBCSV_ROW_MAX_CHAR];
    strcpy(header_copy, header_row);

    // Calculer le nombre de colonnes dans le fichier et mettre à jour le pointeur fourni en paramètre
    int local_count = 0;
    char * token = strtok (header_row, LIBCSV_SEPARATOR);
    while ( token != NULL ) {     
        local_count++;
        token = strtok (NULL, LIBCSV_SEPARATOR);
    }
    *columns_count = local_count;

    // Allouer de la mémoire pour les colonnes
    *columns = malloc(local_count * sizeof(char*));
    *columns_type = malloc(local_count * sizeof(char*));

    // Ajouter le nom de colonne à la liste
    char* token_to_append = strtok (header_copy, LIBCSV_SEPARATOR);
    for (int i=0; i<local_count; i++)
    {
        (*columns)[i] = malloc(sizeof((strlen(token_to_append) + 1)));
        libcsv_trim(token_to_append);
        strcpy((*columns)[i], token_to_append);
        token_to_append = strtok (NULL, LIBCSV_SEPARATOR);
    }

    // Compter le nombre de lignes et déterminer en même temps le type de chaque colonne
    // En se basant sur les valeurs détectées sur la première ligne de données
    char data_row[LIBCSV_ROW_MAX_CHAR];
    size_t local_rows_count = 0;
    while (fgets(data_row, LIBCSV_ROW_MAX_CHAR, csv_file))
    {
        local_rows_count++;
        if (local_rows_count == 1) {
            char* cell_data = strtok (data_row, LIBCSV_SEPARATOR);
            for (int i=0; i<local_count; i++) {
                UTIL_STRCPY((*columns_type)[i], infer_column_type_by_value(cell_data));
                cell_data = strtok (NULL, LIBCSV_SEPARATOR);
            }
        }
    }

    *rows_count = local_rows_count;

    // Réinitialiser le curseur au début du fichier
    rewind(csv_file);

    return LIBCSV_OK;

}


int libcsv_get_data(FILE* csv_file, CsvTable* dataframe)
{
    UTIL_STRCPY(dataframe->source, "chemin/verslefichier.csv");
    size_t rows_count;
    size_t columns_count;
    char** columns;
    char** columns_type;

    // Récupérer les métadonnées du CSV
    libcsv_get_metadata(csv_file, &columns, &columns_type, &columns_count, &rows_count);

    // Allouer de la mémoire pour les colonnes
    dataframe->columns_count = columns_count;
    dataframe->columns = malloc(columns_count * sizeof(*(dataframe->columns)));
    for (size_t c = 0; c < columns_count; c++) {
        UTIL_STRCPY(dataframe->columns[c].name, columns[c]);
        // Assigner le type de colonne
        if (strcmp(columns_type[c], "integer") == 0)
            dataframe->columns[c].type = CSV_TYPE_INTEGER;
        else if (strcmp(columns_type[c], "float") == 0)
            dataframe->columns[c].type = CSV_TYPE_FLOAT;
        else
            dataframe->columns[c].type = CSV_TYPE_STRING;
    }

    // Allouer de la mémoire pour les lignes (un tableau de CsvRow)
    dataframe->rows_count = rows_count;
    dataframe->rows = malloc(rows_count * sizeof(*(dataframe->rows)));
    if (!dataframe->rows) {
        fprintf(stderr, "Erreur lors du malloc des rows.\n");
        return LIBCSV_NOK;
    }
    for (size_t r=0; r < rows_count; r++) {
        // Allouer de la mémoire pour les colonnes (cells) de chaque CsvRow
        dataframe->rows[r].cells = malloc(columns_count * sizeof(*(dataframe->rows[r].cells)));
        if (!dataframe->rows[r].cells) {
            fprintf(stderr, "Erreur lors du malloc des cells.\n");
            return LIBCSV_NOK;
        }
    }

    // Récupérer les données du CSV et les charger en mémoire
    char row_buffer[LIBCSV_ROW_MAX_CHAR];
    size_t current_row = 0;
    while (fgets(row_buffer, LIBCSV_ROW_MAX_CHAR, csv_file)) {
        current_row++;

        // Sauter l'entête de fichier (on a besoin des données uniquement)
        if (current_row == 1) continue;      

        // Récupérer la valeur de chaque colonne de la ligne courante
        size_t row_index = current_row - 2; // Réindexer depuis 0 pour accéder à la bonne adresse mémoire des rows
        size_t current_column = 0;
        char* cell_data = strtok(row_buffer, LIBCSV_SEPARATOR);
        while (cell_data != NULL) {
            // Nettoyer les espaces blancs de chaque cellule avant la copie
            libcsv_trim(cell_data);
                        
            // Copier les données dans le dataframe en fonction du type de colonne
            if (strcmp(columns_type[current_column], "integer") == 0) {
                // Ajouter le type au champ "type" du CsvCell
                dataframe->rows[row_index].cells[current_column].type = CSV_TYPE_INTEGER;

                // Ajouter la valeur au champ "value" (champ "i" du CsvValue) du CsvCell
                dataframe->rows[row_index].cells[current_column].value.i = (int)strtol(cell_data, NULL, 10);;
            }
            else if (strcmp(columns_type[current_column], "float") == 0) {
                // Ajouter le type au champ "type" du CsvCell
                dataframe->rows[row_index].cells[current_column].type = CSV_TYPE_FLOAT;

                // Ajouter la valeur au champ "value" (champ "f" du CsvValue) du CsvCell
                dataframe->rows[row_index].cells[current_column].value.f = strtof(cell_data, NULL);
            }
            else {
                // Ajouter le type au champ "type" du CsvCell
                dataframe->rows[row_index].cells[current_column].type = CSV_TYPE_STRING;

                // Ajouter la valeur au champ "value" (champ "f" du CsvValue) du CsvCell
                UTIL_STRCPY(dataframe->rows[row_index].cells[current_column].value.s, cell_data);
            }

            cell_data = strtok(NULL, LIBCSV_SEPARATOR);
            current_column++;
        }

        
    }

    return LIBCSV_OK;
}

void libcsv_free_data(CsvTable* dataframe)
{
    if (!dataframe) return;

    // Free rows
    if (dataframe->rows) {
        for (size_t r = 0; r < dataframe->rows_count; r++) {
            CsvRow row = dataframe->rows[r];
            if (row.cells) {
                for (size_t c = 0; c < dataframe->columns_count; c++) {
                    if (row.cells[c].type == CSV_TYPE_STRING) {
                        free(row.cells[c].value.s);
                    }
                }
                free(row.cells);
            }
        }
        free(dataframe->rows);
    }

    // Free columns
    if (dataframe->columns) {
        for (size_t c = 0; c < dataframe->columns_count; c++) {
            free(dataframe->columns[c].name);
        }
        free(dataframe->columns);
    }

    // Reset table
    dataframe->source = NULL;
    dataframe->rows = NULL;
    dataframe->columns = NULL;
    dataframe->rows_count = 0;
    dataframe->columns_count = 0;
}


void libcsv_print_table(CsvTable* dataframe)
{
    printf("\n\n\tSource : %s", dataframe->source);
    printf("\n");
    for (int col=0; col < dataframe->columns_count; col++) {
        printf("------------------");
    }
    printf("\n");
    for (int col=0; col < dataframe->columns_count; col++) {
        if (col == 0) printf("|");
        printf(" %-15s |", dataframe->columns[col].name);
    }
    printf("\n");
    for (int col=0; col < dataframe->columns_count; col++) {
        printf("------------------");
    }
    printf("\n");

    for (int r=0; r < dataframe->rows_count; r++) {
        for (int c=0; c < dataframe->columns_count; c++) {
            if (c == 0) printf("|");
            switch (dataframe->columns[c].type)
            {
                case CSV_TYPE_INTEGER:
                    printf(" %-15d |", dataframe->rows[r].cells[c].value.i);
                    break;
                case CSV_TYPE_FLOAT:
                    printf(" %-15f |", dataframe->rows[r].cells[c].value.f);
                    break;
                case CSV_TYPE_STRING:
                    printf(" %-15s |", dataframe->rows[r].cells[c].value.s);
                    break;
                default:
                    break;
            }
        }
        printf("\n");
    }
    for (int col=0; col < dataframe->columns_count; col++) {
        printf("------------------");
    }
    printf("\n\n");
}


/**
 * Helper functions implementations
 */

void libcsv_trim(char *s) {
    char *end;

    while (isspace((unsigned char)*s)) s++;

    if (*s == 0)
        return;

    end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) end--;

    end[1] = '\0';
}

int libcsv_is_integer(const char *s) {
    char *end;

    if (s == NULL || *s == '\0')
        return 0;

    errno = 0;
    strtol(s, &end, 10);

    if (errno == ERANGE)
        return 0;

    return *end == '\0';
}

int libcsv_is_float(const char *s) {
    char *end;

    if (s == NULL || *s == '\0')
        return 0;

    errno = 0;
    strtod(s, &end);

    if (errno == ERANGE)
        return 0;

    /* Refuse les entiers purs */
    if (*end != '\0')
        return 0;

    return strchr(s, '.') != NULL;
}

char* infer_column_type_by_value(char *s) {
    //remove end of line before infer type
    libcsv_trim(s);

    if (libcsv_is_integer(s)) {
        return "integer";
    } else if (libcsv_is_float(s)) {
        return "float";
    } else {
        return "string";
    }
}