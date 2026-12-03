#include "Parser.h"


utree *createNodeUpdate(char *comp) {
    utree *node = malloc(sizeof(utree)) ;
    if (node == NULL) {
        return NULL ;
    }
    if ( comp != NULL ){
        node->comp = comp  = strdup(comp)  ; 
    }
    else { 
        node->comp = comp  = NULL ; 
    }
    node->table = NULL ;
    node->update_values = calloc(128, sizeof(char)) ;

    if (node->update_values == NULL) {
        free(node->comp);
        free(node);
        return NULL;
    }
    node->children = calloc(300, sizeof(utree )) ;
    if (node->children == NULL){
        free(node->update_values ) ;
        free(node->comp) ;
        free(node) ;
        return NULL ;
    }
    node->num = 0;
    node->update_val_num = 0;
    return node;
}


utree *update_parser() {
    char ***buf = proper_data.query ;
    int row = 0 ;
    int col = 0 ;
    int i = 0 ;
    int j = 0 ;
    int max = 0 ;
    int end_row ;
    int end_col ;
    while (buf[i][0] != NULL) {
        j = 0;
        while (buf[i][j] != NULL) {
            j++ ;
        }
        if (j > max) {
            max = j ;
        }
        i++ ;
    }
    end_row = i - 1;
    end_col = max;
    (void)end_col;

    i = row;
    j = col ;
    utree *start = NULL;
    utree *node = NULL ;
    if (buf[i][j] == NULL) {
        return NULL;
    }
    if (strcmp(buf[i][j], "UPDATE") == 0) {
        node = createNodeUpdate("UPDATE");
        if (node == NULL) {
            return NULL;
        }
        start = node;
    }
    else {
        return NULL;
    }

    if (buf[i][j + 1] == NULL) {
        if (i + 1 <= end_row) {
            i++;
            j = 0;
        }
    }
    else {
        j++ ;
    }

    if (buf[i][j] != NULL && strcmp(buf[i][j], ";") != 0) {
        node->table = strdup(buf[i][j]) ;
    }
    else {
        return NULL;
    }

    if (buf[i][j + 1] == NULL) {
        if (i + 1 <= end_row) {
            i++ ;
            j = 0;
        }
    }
    else {
        j++;
    }
    if (strcmp(buf[i][j], "VALUES") == 0) {
        if (buf[i][j + 1] == NULL) {
            if (i + 1 <= end_row) {
                i++;
                j = 0;
            }
        }
        else {
            j++;
        }
        while (buf[i][j] != NULL && strcmp(buf[i][j], "(") == 0 && node->num < 300) {
            if (buf[i][j + 1] == NULL) {
                if (i + 1 <= end_row) {
                    i++;
                    j = 0;
                }
            }
            else {
                j++;
            }
            int kim = 0;
            int terms = 128;
            utree *temp_value = createNodeUpdate("VALUE_ROW");
            if (temp_value == NULL) {
                break;
            }
            while (buf[i][j] != NULL && strcmp(buf[i][j], ")") != 0 && kim < terms) {

                if (buf[i][j + 1] == NULL && i + 1 > end_row) {
                    return NULL;
                }
                if (strcmp(buf[i][j], ",") != 0) {
                    temp_value->update_values[kim] = strdup(buf[i][j]);
                    temp_value->update_val_num++;
                    kim++;
                }
                if (buf[i][j + 1] == NULL) {
                    if (i + 1 <= end_row) {
                        i++;
                        j = 0;
                    }
                }
                else {
                    j++;
                }
            }
            if (buf[i][j] == NULL || strcmp(buf[i][j], ")") != 0) {
                return NULL;
            }
            if (strcmp(buf[i][j], ")") == 0) {
                if (buf[i][j + 1] == NULL) {
                    if (i + 1 <= end_row) {
                        i++;
                        j = 0;
                    }
                }
                else {
                    j++;
                }
            }
            node->children[node->num++] = temp_value;
            if (strcmp(buf[i][j], ",") == 0) {
                if (buf[i][j + 1] == NULL) {
                    if (i + 1 <= end_row) {
                        i++;
                        j = 0;
                    }
                }
                else {
                    j++;
                }
            }
        }
        if (buf[i][j] != NULL && strcmp(buf[i][j], "(") == 0) {
            return NULL;
        }
    }
    else {
        return NULL;
    }

    return start;
}