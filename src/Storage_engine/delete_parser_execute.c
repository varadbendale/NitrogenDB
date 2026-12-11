#include "Parser/Parser.h"
#include "Storage_engine/storage_engine.h"
#include <sys/stat.h>


int row_matches( char * blobus  , int len , table_info * table , char **data_as_inserted ){
    int position = 0 ; 
    for ( int i = 0 ; i < table->num_columns ; i++ ){
        column_info * column = &table->columns[i] ; 
        char blob[1024] ; 
        int blob_size = 0 ; 
        if ( column->col_type == INT ||column->col_type == BIGINT ||column->col_type == SMALLINT ||column->col_type == TINYINT  ){
            blob_size = snprintf(blob , sizeof(blob) , "%s%s" , integer_num , data_as_inserted[i] );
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

        else if (column->col_type == DATE) {
            blob_size = snprintf(blob , sizeof(blob), "%s%s" , date_num , data_as_inserted[i]);
        }
        else if (column->col_type == TIMESTAMP) {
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



int struct_for_delete(dtree *tree) {
    if (tree == NULL || tree->table == NULL) {
        return 0;
    }
    pagezero *header = get_pagezero(tree->table);
    if (header == NULL) {
        return 0;
    }

    table_info *table = NULL;
    for (int i = 0; i < header->num_tables; i++) {
        if (strcmp(header->tables[i].table_name, tree->table) == 0) {
            table = &header->tables[i];
            break;
        }
    }
    if (table == NULL || table->num_columns > MAX_COLUMNS) {
        free(header);
        return 0;
    }

    int last_page = number_of_pages + 1;
    char path[512];
    struct stat st;
    snprintf(path, sizeof path, "%s/%s", table->table_name, normal_file_name);
    if (stat(path, &st) == 0 && (int)(st.st_size / PAGE_SIZE) > last_page) {
        last_page = (int)(st.st_size / PAGE_SIZE);
    }

    int total_deleted = 0;
    int transaction = begin_transaction();

    for (int i = 0; i < tree->num; i++) {
        dtree *temp = tree->children[i];
        if (temp == NULL || temp->comp == NULL || strcmp(temp->comp, "VALUE_ROW") != 0) {
            continue;
        }
        if (temp->delete_val_num != table->num_columns) {
            continue;
        }
        char *vals[MAX_COLUMNS] = {0};
        for (int j = 0; j < table->num_columns; j++) {
            column_info *column = &table->columns[j];
            if (column->col_type == VARCHAR || column->col_type == CHAR) {
                vals[j] = strdup(truncate_left(temp->delete_values[j], column->type_bits_count));
            }
            else if (column->col_type == DECIMAL) {
                vals[j] = to_decimal(temp->delete_values[j], column->first_decimal, column->second_decimal);
            }
            else {
                vals[j] = strdup(temp->delete_values[j]);
            }
        }

        int pk_ok = 1;
        for (int j = 0; j < table->num_columns; j++) {
            if (table->columns[j].primary_key && check_hash(temp->delete_values[j], j, tree->table) == 0) {
                pk_ok = 0;
                break;
            }
        }

        int deleted = 0;
        for (int j = 0; j < last_page && pk_ok && !deleted; j++) {
            int frame = insert_page_in_frame(bp, j, table->table_name);
            if (frame == -1) {
                continue;
            }
            page *pg = (page *)bp->frames[frame];
            if (pg->header.page_num != (uint32_t)j) {
                not_in_use_get_out(0, frame, bp);
                continue;
            }

            int hit = -1 ; 
            int hit_offset = 0 ; 
            int hit_len = 0 ;
            int hit_pk = 0 ; 
            for (int k = 0; k < pg->header.num; k++) {
                int bit = 7 - (k % 8);
                if (((pg->header.dead_slots[k / 8] >> bit) & 1) == 0) {
                    continue ;
                }
                int len = pg->slot[k].size ;
                int offset = pg->slot[k].offset ;
                if (len <= 0) {
                    continue ;
                }
                if (row_matches(pg->data + offset, len, table, vals)) {
                    hit = k ;
                    hit_offset = offset ;
                    hit_len = len ;
                    hit_pk = (int)pg->slot[k].pk ;  
                    break;
                }
            }
            if (hit == -1) {
                not_in_use_get_out(0, frame, bp);
                continue;
            }

            char *data = malloc(hit_len + 1);
            if (data == NULL) {
                not_in_use_get_out(0, frame, bp);
                continue;
            }
            memcpy(data, pg->data + hit_offset, hit_len);
            data[hit_len] = '\0';

            not_in_use_get_out(0, frame, bp);  

            if (FSM_delete(j, hit, table) >= 0) {
                delete_wal(transaction, j, hit_offset, data);
                for (int m = 0; m < table->num_columns; m++) {
                    if (table->columns[m].primary_key) {
                        remove_hash(tree->table, m, temp->delete_values[m]);
                        update_list(tree->table, delete_the_thing(get_root(tree->table), hit_pk));
                    }
                }
                deleted = 1;
                total_deleted++;
            }
            free(data);
        }

        for (int j = 0; j < table->num_columns; j++) {
            free(vals[j]);
        }
    }

    end_transaction(transaction);
    free(header);
    return total_deleted;
}