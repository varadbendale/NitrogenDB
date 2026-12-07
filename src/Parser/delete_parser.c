#include "Parser.h"

dtree *createNodeDelete(char *comp) {
    dtree *node = malloc(sizeof(dtree));
    if (node == NULL) {
        return NULL;
    }
    if (comp != NULL ){
        node->comp = strdup(comp) ;
    }
    else if (comp == NULL ){
        node->comp = NULL;
    }
    node->table = NULL;
    node->as = NULL;
    node->sub = NULL;
    node->line = 0;
    node->col = 0;
    node->table_cols = calloc(128, sizeof(char *));
    if (node->table_cols == NULL) {
        free(node->comp) ;
        free(node) ;
        return NULL;
    }
    node->delete_values = calloc(128, sizeof(char *));
    if (node->delete_values == NULL) {
        free(node->table_cols);
        free(node->comp) ;
        free(node);
        return NULL;
    }
    node->children = calloc(300, sizeof(dtree *));
    if (node->children == NULL) {
        free(node->delete_values) ;
        free(node->table_cols) ;
        free(node->comp) ;
        free(node);
        return NULL;
    }
    node->num = 0 ;
    node->table_col_num = 0 ;
    node->delete_val_num = 0 ;
    return node;
}


dtree * delete_parser(){
    char ***buf = proper_data.query ;
    int row = 0  ;
    int col = 0 ;
    int i = 0 ;
    int j = 0  ;
    int max = 0 ;
    int end_row  ;
    int end_col ;
    while (buf[i][0] != NULL ){
        j = 0 ;
        while (buf[i][j] != NULL ){
            j++ ;
        }
        if (j > max ){
            max = j ;
        }
        i++ ;
    }
    end_row  = i - 1  ;
    end_col = max ;
    (void)end_col ;
    i = row ;
    j = col ;
    dtree * start = NULL ;
    dtree * node = NULL ;
    if (buf[i][j] == NULL) {
        return NULL;
    }

    if ( strcmp(buf[i][j], "DELETE")==0   ){
        if ( buf[i][j+1] == NULL ){
                if (i+1 <= end_row){
                    i = i+ 1 ;
                    j = 0  ;
                }
            }
            else {
                j++ ;
        }
        if (strcmp(buf[i][j], "FROM")==0  ){
            node = createNodeDelete("DELETE FROM") ;
            if (node == NULL) {
                return NULL ;
            }
            start = node ;
        }
        else {
            return NULL ;
        }
    }
    else {
        return NULL ;
    }



    if ( buf[i][j+1] == NULL ){
            if (i+1 <= end_row){
                i = i+ 1 ;
                j = 0  ;
            }
        }
    else {
        j++ ;
    }
    if (buf[i][j] != NULL && strcmp(buf[i][j], ";") != 0  ){
        node->table = strdup(buf[i][j] ) ;
    }
    else {
        return NULL ;
    }

    if ( buf[i][j+1] == NULL ){
        if (i+1 <= end_row){
            i = i+ 1 ;
            j = 0  ;
        }
    }
    else {
        j++ ;
    }

    if (strcmp(buf[i][j] , "VALUES" ) == 0  ){
        if ( buf[i][j+1] == NULL ){
            if (i+1 <= end_row){
                i = i+ 1 ;
                j = 0  ;
            }
        }
        else {
            j++ ;
        }

        while (buf[i][j] != NULL && strcmp(buf[i][j] , "(" ) == 0 && node->num < 300  ){
            if ( buf[i][j+1] == NULL ){
                if (i+1 <= end_row){
                    i = i+ 1 ;
                    j = 0  ;
                }
            }
            else {
                j++ ;
            }
            int kim = 0 ;
            int terms = 128  ;
            dtree * temp_value = createNodeDelete("VALUE_ROW");
            if (temp_value == NULL) {
                break;
            }

            while (buf[i][j] != NULL && strcmp(buf[i][j], ")") != 0 &&  kim < terms ){
                if (buf[i][j+1] == NULL && i + 1 > end_row){
                    return NULL ;
                }
                if (strcmp(buf[i][j], ",") != 0) {
                    temp_value->delete_values[kim] = strdup(buf[i][j]) ;
                    temp_value->delete_val_num++;
                    kim++ ;
                }
                if ( buf[i][j+1] == NULL ){
                    if (i+1 <= end_row){
                        i = i+ 1 ;
                        j = 0  ;
                    }
                }
                else {
                    j++ ;
                }

            }

            if (buf[i][j] == NULL || strcmp(buf[i][j] , ")") != 0 ){
                return NULL ;
            }


            if (strcmp(buf[i][j] , ")") == 0 ){
                if ( buf[i][j+1] == NULL ){
                    if (i+1 <= end_row){
                        i = i+ 1 ;
                        j = 0  ;
                    }
                }
                else {
                    j++ ;
                }
            }
            node->children[node->num++] = temp_value ;
            if (strcmp(buf[i][j] , ",") == 0 ){
                if ( buf[i][j+1] == NULL ){
                    if (i+1 <= end_row){
                        i = i+ 1 ;
                        j = 0  ;
                    }
                }
                else {
                    j++ ;
                }
            }
        }
        if (buf[i][j] != NULL && strcmp(buf[i][j], "(") == 0){
            return NULL ;
        }
    }
     else {
        return NULL ;
    }



    if (strcmp(buf[i][j] , "RETURNING") == 0 ){
        node->children[node->num++] = createNodeDelete("RETURNING") ;
        node = node->children[node->num -1 ] ;
        if ( buf[i][j+1] == NULL ){
            if (i+1 <= end_row){
                i = i+ 1 ;
                j = 0  ;
            }
        }
        else {
            j++ ;
        }
        while (strcmp(buf[i][j] , ";") != 0 && node->num < 300 ){
            if (buf[i][j+1] == NULL && i + 1 > end_row){
                return NULL ;
            }
            if (strcmp(buf[i][j], ",") == 0) {
                if ( buf[i][j+1] == NULL ){
                    if (i+1 <= end_row){
                        i = i+1 ;
                        j = 0 ;
                    }
                }
                else {
                    j++ ;
                }
                continue;
            }
            node->children[node->num++] = createNodeDelete(buf[i][j]) ;
            if ( buf[i][j+1] == NULL ){
                if (i+1 <= end_row){
                    i = i+ 1 ;
                    j = 0  ;
                }
            }
            else {
                j++ ;
            }
        }

    }
    return start ;

}


void free_dtree(dtree *node) {
    (void)node;
}