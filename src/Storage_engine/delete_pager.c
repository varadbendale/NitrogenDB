#include "Storage_engine/storage_engine.h"
char marker_for_column(column_info *col) {
    if (col->col_type == INT || col->col_type == BIGINT || col->col_type == SMALLINT || col->col_type == TINYINT) {
        return integer_num[0];
    }
    if (col->col_type == FLOAT || col->col_type == DOUBLE || col->col_type == DECIMAL) {
        return real_num[0];
    }
    if (col->col_type == CHAR || col->col_type == VARCHAR) {
        return string_num[0];   
    }
    if (col->col_type == DATE) {
        return date_num[0];
    }
    return timestamp_num[0];
}

int toast_tables_delete(int chunk_id, table_info *table) {
    toast_table_file_header *toast_header = get_toast_table_file_header(table->table_name);
    if (toast_header == NULL) {
        return -1;
    }
    char path[512];
    snprintf(path , sizeof(path) , "%s/%s" , table->table_name , toast_map_filename) ;
    FILE *file = fopen(path, "r+b") ;
    if (file == NULL) {
        free(toast_header);
        return -1;
    }
    toast tost ;
    int  count = 0 ; 
    while (fread(&tost , sizeof(toast) , 1 , file) == 1) {
        if (tost.chunk_id == chunk_id){
            page *pg = get_toast_page_from_file(tost.page * 4096 , table->table_name) ;
            if (pg != NULL ){
                int first = tost.page / 8 ; 
                int second = 7 - (tost.page % 8);
                int slot = tost.slot_number;
                int bit_pos = 7 - (slot % 8);

                if (slot < pg->header.num && ((pg->header.dead_slots[slot / 8] >> bit_pos) & 1) == 1) {
                    int size_restore = pg->slot[slot].size;
                    int checkum = (toast_header->dead_space_available[first] >> second) & 1;
                    pg->header.dead_slots[slot / 8] &= ~(1 << bit_pos);
                    pg->header.free_size = pg->header.free_size + size_restore ;
                    if (checkum == 0) {
                        toast_header->dead_space = toast_header->dead_space + size_restore ;
                    }
                    else if (pg->header.free_size >= 612) {
                        toast_header->dead_space_available[first] = toast_header->dead_space_available[first]  &  ~(1 << second);
                        toast_header->dead_space = toast_header->dead_space + pg->header.free_size;
                    }
                    write_toast_page(tost.page * 4096 , pg , table->table_name);
                }

                free(pg) ; 
            }
            tost.chunk_id = -1;
            fseek(file , count * sizeof(toast) , SEEK_SET) ;
            fwrite(&tost , sizeof(toast) , 1 , file) ;
            fseek(file , (count + 1) * sizeof(toast) , SEEK_SET) ; 
        }
        count++ ; 
    }
    
    fclose(file);
    write_toast_table_file_header(toast_header, table->table_name);
    free(toast_header);
    return 0;
}


int FSM_delete(int page_num, int slot_num, table_info *table ) {
    int delete_frame = insert_page_in_frame(bp, page_num, table->table_name);
    if (delete_frame == -1) {
        return -1 ;
    }
    page *pg = (page *)bp->frames[delete_frame] ;
    if (pg->header.page_num != (uint32_t)page_num ) {
        not_in_use_get_out(0 , delete_frame , bp ) ;
        return -1;
    }
    if (slot_num < 0 || slot_num >= pg->header.num) {
        not_in_use_get_out(0 , delete_frame , bp) ; 
        return -1 ;
    }
    int bit_pos = 7 - (slot_num % 8) ;
    if (((pg->header.dead_slots[slot_num / 8] >> bit_pos) & 1) == 0) {
        not_in_use_get_out(0 , delete_frame , bp) ;
        return -1 ;   
    }

    char *blob = pg->data + pg->slot[slot_num].offset;
    int len = pg->slot[slot_num].size ;
    int pos = 0 ;
    int i = 0 ;
    while (i < table->num_columns && pos < len) {
        char check_the_next = 0;
        if (i + 1 < table->num_columns) {
            check_the_next = marker_for_column(&table->columns[i + 1]);
        } 
        char current_one = blob[pos] ; 
        pos++ ; 
        if ( current_one == toast_num[0] ){
            char chunk_id[16] = {0};
            memcpy(chunk_id , blob + pos , 10 );
            toast_tables_delete(atoi(chunk_id) , table) ;
            pos = pos +  10 ;
        }
        else if ( current_one == string_num[0]  ){
            int current_pos = 1 ; 
            int end = len ;  
            while ( current_pos < 5 && pos + current_pos <= len ){
                char string_present[8] = {0};
                memcpy( string_present, blob + pos, current_pos );
                end = pos + current_pos + atoi(string_present);
                if (end == len || ( end < len && blob[end] == check_the_next) ) {
                    break;
                }
                current_pos++ ; 
            }
            pos = end ; 
        }
        else { 
            while (pos < len && (check_the_next == 0 || blob[pos] != check_the_next)) {
                pos++;
            }
        }
        i++ ; 
    }

    memset(pg->data + pg->slot[slot_num].offset, 0, pg->slot[slot_num].size);
    pg->header.dead_slots[slot_num / 8] = pg->header.dead_slots[slot_num / 8] &  ~(1 << bit_pos) ;
    pg->header.free_size = pg->header.free_size + pg->slot[slot_num].size ;

    not_in_use_get_out(1 , delete_frame , bp) ;
    return page_num;
}


int FSM_delete_redo(int page_num, int pk, char *table_name) {
    int delete_frame = insert_page_in_frame(bp, page_num, table_name);
    if (delete_frame == -1) {
        return -1 ;
    }
    page *pg = (page *)bp->frames[delete_frame] ;
    if (pg->header.page_num != (uint32_t)page_num ) {
        not_in_use_get_out(0 , delete_frame , bp ) ;
        return -1;
    }
    int slot_num = 0 ;
    int bit_pos = 7 ;
    while (slot_num < pg->header.num) {
        bit_pos = 7 - (slot_num % 8) ;
        if (((pg->header.dead_slots[slot_num / 8] >> bit_pos) & 1) == 1 &&
            (int)pg->slot[slot_num].pk == pk) {
            break ;
        }
        slot_num++ ;
    }
    int found  = 0 ; 
    if ( slot_num < pg->header.num ){
        found = 1 ; 
    }

    if (found == 1 ) {
        memset(pg->data + pg->slot[slot_num].offset, 0, pg->slot[slot_num].size);
        pg->header.dead_slots[slot_num / 8] = pg->header.dead_slots[slot_num / 8] &  ~(1 << bit_pos) ;
        pg->header.free_size = pg->header.free_size + pg->slot[slot_num].size ;
    }
    not_in_use_get_out(found , delete_frame , bp) ;

    if (in_tree(get_root(table_name), pk)) {
        update_list(table_name, delete_the_thing(get_root(table_name), pk));
    }
    return page_num;
}