#include "Parser/Parser.h"
#include "Storage_engine/storage_engine.h"
#include "Storage_engine/b+trees.h"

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
    for ( int i = 0  ; i < table->num_columns ; i++ ){
        if ( table->columns[i].primary_key == true ){
           primary_key_where = i ;  
           break ; 
        }
    }
    if ( primary_key_where == -1 ){
        free(header) ;      
        return 0 ; 
    }

    int transaction = begin_transaction() ;   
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
        if ( search_in_bptree(get_root(table->table_name), primary_key, &page_num, &slot_num) == 0 ){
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
                    update_list(table->table_name , delete_the_thing(get_root(table->table_name), primary_key ) );
                    char row_buf[PAGE_SIZE] = {0};
                    for (int k = 0 ; k < table->num_columns ; k++) {
                        if (k > 0) {
                            strcat(row_buf, "\t");
                        }
                        strcat(row_buf, updated_data[k]);
                    } 
                    skip_insert_wal = 1  ; 
                    int where = FSM_insert(row_buf , page_num , 0, table);
                    if (where < 0) {
                        where = FSM_insert(row_buf , 0 , 0 , table);
                    }
                    skip_insert_wal = 0 ; 
                    if (where >= 0) {
                        updated_rows++ ;
                        int update_page = -1 ; 
                        int update_slot = -1 ; 
                        if ( search_in_bptree(get_root(table->table_name) , primary_key , &update_page , &update_slot) == 0 ){
                            int update_frame = insert_page_in_frame(bp , update_page , table->table_name) ;
                            if (update_frame != -1 ){
                                page *np = (page *)bp->frames[update_frame] ;
                                int update_len = np->slot[update_slot].size ;
                                int update_offset = np->slot[update_slot].offset ;
                                char * update_data = malloc(update_len + 1) ;
                                if ( update_data != NULL ){
                                    memcpy(update_data , np->data + update_offset , update_len) ;
                                    update_data[update_len] = '\0' ;
                                }
                                not_in_use_get_out(0, update_frame, bp);
                                if ( update_data != NULL ){
                                    update_wal(transaction , update_page , update_offset , delete_data , delete_len , update_data , update_len  , table->table_name) ;
                                    free(update_data) ;
                                }
                            }
                        }

                    }
                }
                free(delete_data) ;
            }
        }
        for (int j = 0; j < table->num_columns; j++) {
            free(updated_data[j]) ;
        }
    }
    end_transaction(transaction) ;   
    free(header);
    return updated_rows ; 

}



