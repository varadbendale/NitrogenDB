#include "Parser/Parser.h"
#include "Storage_engine/storage_engine.h"


int row_matches( char * blobus  , int len , table_info * table , char **data_as_inserted ){
    int position = 0 ; 
    for ( int i = 0 ; i < table->num_columns ; i++ ){
        column_info * column = &table->columns[i] ; 
        char blob[1024] ; 
        int blob_size = 0 ; 
        if ( column->col_type == INT ||column->col_type == BIGINT ||column->col_type == SMALLINT ||column->col_type == TINYINT  ){
            blob_size = snprintf(blob , sizeof(blob) , "%s%s" , integer_num , data_as_inserted[c] );
        }
        else if (column->col_type == FLOAT || column->col_type == DOUBLE || column->col_type == DECIMAL) {
            blob_size = snprintf(blob , sizeof(blob), "%s%s" , real_num , data_as_inserted[i]);
        }

        else if (column->col_type == CHAR || column->col_type == VARCHAR) {
            if (strlen(data_as_inserted[i]) > 1024) {
                if (position + 11 > len || blobus[position] != toast_num[0]) {
                    return 0;
                }
                position += 11;
                continue;
            }
            blob_size = snprintf(blob, sizeof(blob), "%s%zu%s", string_num, strlen(data_as_inserted[i]), data_as_inserted[i]);
        }

        else if (ci->col_type == DATE) {
            blob_size = snprintf(blob , sizeof(blob), "%s%s" , date_num , data_as_inserted[i]);
        }
        else if (ci->col_type == TIMESTAMP) {
            blob_size = snprintf(blob , sizeof(blob), "%s%s" , timestamp_num , data_as_inserted[i]);
        }
        if ( blob_size < 0 || blob_size >= sizeof(blob)){
            return 0;
        }
        if (position + blob_size > len || memcmp(blobus + position  , blob, blob_size ) != 0) {
            return 0;
        }
        position = position  + blob_size ; 
    }
    return position == len ; 
}



void struct_for_delete(dtree *tree) {
    pagezero *header = get_pagezero(tree->table) ;
    if (header == NULL) {
        return ;
    }

    table_info *table = NULL;
    for (int i = 0 ; i < header->num_tables ; i++) {
        if (strcmp(header->tables[i].table_name, tree->table) == 0 ) {
            table = &header->tables[i] ;
            break ;
        }
    }
    if (table == NULL) {
        free(header) ;
        return ;
    }

    int last_page = number_of_pages + 1;
    char path[512];
    struct stat st;
    snprintf(path, sizeof path, "%s/%s", t->table_name, normal_file_name);
    if (stat(path, &st) == 0 && (int)(st.st_size / PAGE_SIZE) > last_page) {
        last_page = (int)(st.st_size / PAGE_SIZE);
    }

    int transaction = begin_transaction();
    for ( int i  = 0 ; i < tree->num ; i++){
        dtree * temp = tree->children[i];
        if (strcmp(temp->comp , "VALUE_ROW") != 0) {
            continue ;
        }
        if (temp->delete_val_num != table->num_columns) {
            continue ;
        }

        char * data_as_inserted[MAX_COLUMNS] = {0};
        for ( int j = 0 ; j < table->num_columns ; j++ ){
            column_info *column = &table->columns[j] ;
            if (column->col_type == VARCHAR || column->col_type == CHAR) {
                data_as_inserted[j] = strdup(truncate_left(temp->delete_values[j] , column->type_bits_count));
            }
            else if (column->col_type == DECIMAL) {
                data_as_inserted[j] = to_decimal(temp->delete_values[j] , column->first_decimal , column->second_decimal);
            }
            else {
                data_as_inserted[j] = strdup(temp->delete_values[j]);
            }
        }

        int primary_key_exsists = 1 ; 
        for ( int j = 0 ; j < table->num_columns ; j++ ){
            if (table->columns[j].primary_key && check_hash(temp->delete_values[j] , j , tree->table) == 0 ) {
                primary_key_exsists = 0 ;
                break ;
            }
        }

        int deleted = 0 ; 
        for ( int j  = 0 ; j < last_page  ; j++ ){
            if ( deleted == 0 && primary_key_exsists == 1 ){
                int frame = insert_page_in_frame(bp , j , table->table_name);
                if (frame == -1) {
                    continue;
                }
                page *pg = (page *)bp->frames[frame];
                if (pg->header.page_num != (uint32_t)j ) {
                    not_in_use_get_out(0 , frame , bp);
                    continue;
                }

                for ( int k = 0 ; k < pg->header.num ; k++ ){
                    int slot_thing  = 7 - ( k % 8 ) ; 
                    if (((pg->header.dead_slots[s / 8] >> slot_thing ) & 1) == 0) {
                        continue;
                    }
                    int len = pg->slot[s].size;
                    int offset = pg->slot[s].offset;


                    char data[1024] ; 
                    memcpy(data , pg->data + offset , len) ;
                    not_in_use_get_out(0 , frame , bp); 
                    frame = -1 ; 
                    if ( FSM_delete(  j  , k , table ) >= 0 ){
                        delete_wal(transaction , j , offset , data , table->table_name);
                        for (int m = 0 ; m < table->num_columns ; m++) {
                            if (table->columns[m].primary_key) {
                                remove_hash(tree->table , m , temp->delete_values[m]);
                            }
                        }
                        done = 1; 
                    }
                    free(data);
                }
            }
            if (frame != -1) {
                not_in_use_get_out(0 , frame , bp);
            }
        }
        for (int j = 0; j < table->num_columns; j++) {
            free(data_as_inserted[j]);
        }
    }

    end_transaction(transaction);
    free(header);
}