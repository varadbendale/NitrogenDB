#include "Parser/Parser.h"
#include "Storage_engine/storage_engine.h"

int struct_for_update(utree * tree ){
    if ( tree == NULL ){
        return 0 ; 
    }
    pagezero * header = get_pagezero(tree->table) ; 
    if ( header == NULL ){
        return 0 ; 
    }
    int updated_rows = 0 ; 
    table_info * table = NULL ; 
    for (int i = 0 ; i < header->num_tables ; i++) {
        if (strcmp(header->tables[i].table_name, tree->table) == 0) {
            table = &header->tables[i] ;
            break ;
        }
    }
    if ( table == NULL || table->num_columns > MAX_COLUMNS ){
        free(header) ; 
        return 0 ;
    }
    int primary_key_where = -1 ; 
    for ( int i = 0  ; i < table.num_columns ; i++ ){
        if ( table.columns[i].primary_key == true ){
           primary_key_where = i ;  
           break ; 
        }
    }
    if ( primary_key_where == -1 ){
        return 0 ; 
    }

    for ( int i = 0 ; i < tree->num ; i++){
        utree *temp = tree->children[i] ;
        if ( temp == NULL ){
            continue ; 
        }
        if ( temp->comp == NULL ){
            continue ; 
        }
        if ( strcmp(temp->comp, "VALUE_ROW") != 0 ){
            continue ; 
        }
        if (temp->update_val_num != table->num_columns) {
            continue;
        }

        char * updated_data[MAX_COLUMNS] = {0} ; 
        for (int j = 0 ; j < table->num_columns ; j++) {
            column_info *column = &table->columns[j];
            if (column->col_type == VARCHAR || column->col_type == CHAR) {
                updated_data[j] = strdup(truncate_left(temp->update_values[j] , column->type_bits_count)) ;
            }
            else if (column->col_type == DECIMAL) {
                updated_data[j] = to_decimal(temp->update_values[j] , column->first_decimal , column->second_decimal) ;
            }
            else {
                updated_data[j] = strdup(temp->update_values[j]) ;
            }
        }

        int primary_key  = atoi(updated_data[primary_key_where]) ; 
        int page_num = -1 ; 
        int slot_num = -1 ; 
        if ( ){
            char * delete_data = NULL ; 
            int delete_len = 0 ; 
            int frame = insert_page_in_frame(bp , page_num , table->table_name) ;
            if ( frame != -1 ){
                page *pg = (page *)bp->frames[frame] ;
                if (pg->header.page_num == (uint32_t)page_num && slot_num < pg->header.num) {
                    delete_len = pg->slot[slot_num].size;
                    delete_data = malloc(delete_len + 1);
                    if (delete_data != NULL) {
                        memcpy(delete_data , pg->data + pg->slot[slot_num].offset, delete_len );
                        delete_data[delete_len] = '\0';
                    }
                }
                not_in_use_get_out(0, frame, bp);
            }
            if ( delete_data != NULL ){
                if (FSM_delete(page_num , slot_num , table) >= 0 ){
                    char row_buf[PAGE_SIZE] = {0};
                    for (int k = 0 ; k < table->num_columns ; k++) {
                        if (k > 0) {
                            strcat(row_buf, "\t");
                        }
                        strcat(row_buf, delete_data[k]);
                    } 
                    int where = FSM_insert(row_buf , page_num , 0, table);
                    if (where < 0) {
                        where = FSM_insert(row_buf , 0 , 0 , table);
                    }
                    if (where >= 0) {
                        updated_rows++ ;
                    }
                }
                free(delete_data) ;
            }
        }
        for (int j = 0; j < table->num_columns; j++) {
            free(updated_data[j]) ;
        }
    }
    free(header);
    return updated_rows ; 

}