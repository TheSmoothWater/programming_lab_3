#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include "lab3.h"

extern int** sudoku_board; // THIS IS THE BOARD TO CHECK
int* worker_validation;

// Put foward declarations here because we are not to change lab3.h
void* validate_row(void* param);
void* validate_col(void* param);
void* validate_subgrid(void* param);


int** read_board_from_file(char* filename){
    FILE *fp = fopen(filename, "r");
    if(fp == NULL){
        perror("Error while opening file");
        return NULL;
    }

    // Pointer to an array of pointers to array of integers
    int** board = (int**)malloc(sizeof(int*) * ROW_SIZE);
    for(int i = 0; i < ROW_SIZE; i++){
        // Pointer to an array of integers
        board[i] = (int*)malloc(sizeof(int) * COL_SIZE);
    }

    for(int i = 0; i < ROW_SIZE; i++){
        for(int j = 0; j < COL_SIZE; j++){
            if(j < COL_SIZE - 1){
                fscanf(fp, " %d,", &board[i][j]);
            }else {
                // Last element in row
                fscanf(fp, " %d", &board[i][j]);
            }
        }
    }

    fclose(fp);
    return board;
}

// Avoid using num and nums at the same time. Too confusing
int is_section_valid(int* values){
    int saw[10] = {0};

    for(int i = 0; i < 9; i++){
        int num = values[i];
        if(num < 1 || num > 9 || saw[num]){
            return 0;
        }
        saw[num] = 1;
    }
    return 1;
}

// We use void* and not param_struct* becuase specifications and whatnot. Look it up later if you forget
void* validate_row(void* param){
    param_struct* p = (param_struct*)param;
    int row = p->starting_row;
    int values[9];

    for(int col = 0; col < 9; col++){
        values[col] = sudoku_board[row][col];
    }

    worker_validation[p->id] = is_section_valid(values);
    pthread_exit(0);
}

void* validate_col(void* param) {
    param_struct* p = (param_struct*)param;
    int col = p->starting_col;
    int values[9];

    for (int row = 0; row < 9; row++){
        values[row] = sudoku_board[row][col];
    }

    worker_validation[p->id] = is_section_valid(values);
    pthread_exit(0);
}


void* validate_subgrid(void* param) {
    param_struct* p = (param_struct*)param;
    int start_row = p->starting_row;
    int start_col = p->starting_col;
    int values[9];
    int index = 0;

    for (int r = start_row; r < start_row + 3; r++) {
        for (int c = start_col; c < start_col + 3; c++) {
            values[index++] = sudoku_board[r][c];
        }
    }

    worker_validation[p->id] = is_section_valid(values);
    pthread_exit(0);
}




int is_board_valid(){
    pthread_t* tid = (pthread_t*)malloc(sizeof(pthread_t)*NUM_OF_THREADS);  /* the thread identifiers */
    if(tid == NULL){
        perror("Thread ids memory Allocation failed!\n");
        return -1;
    }

    pthread_attr_t attr; // Default attributes for threads
    pthread_attr_init(&attr); // Initialization

    param_struct* params = (param_struct*)malloc(sizeof(param_struct)*NUM_OF_THREADS); 
    if(params == NULL){
        perror("params memory allocation failed!\n");
        return -1;
    }

    worker_validation = (int*)malloc(sizeof(int)*NUM_OF_THREADS);
    if(worker_validation == NULL){
        perror("Worker Validation memory allocation failed!!!\n");
        return -1;
    }

    // This counts the threads starting from 0
    int thread_id = 0;

    // This is for rows
    for(int i = 0; i < 9; i++){
        params[thread_id].id = thread_id;
        params[thread_id].starting_row = i;
        params[thread_id].starting_col = 0;
        // implement validate_row
        pthread_create(&tid[thread_id], &attr, validate_row, &params[thread_id]);
        thread_id++;
    }

    // This is for columns (9)
    for (int i = 0; i < 9; i++) {
        params[thread_id].id = thread_id;
        params[thread_id].starting_row = 0;
        params[thread_id].starting_col = i;
        // Implement validate_col
        pthread_create(&tid[thread_id], &attr, validate_col, &params[thread_id]);
        thread_id++;
    }

    // This is for subgrids
    for(int row = 0; row < 9; row += 3){
        for(int col = 0; col < 9; col += 3){
            params[thread_id].id = thread_id;
            params[thread_id].starting_row = row;
            params[thread_id].starting_col = col;
            // Implement validate_subgrid
            pthread_create(&tid[thread_id], &attr, validate_subgrid, &params[thread_id]);
            thread_id++;
        }
    }

    for(int i = 0; i < NUM_OF_THREADS; i++){
        pthread_join(tid[i], NULL);
    }

    // Validity of each thread
    int valid = 1;
    for(int i = 0; i < NUM_OF_THREADS; i++){
        if(worker_validation[i] == 0){
            valid = 0;
            break;
        }
    }

    // Free my people
    free(tid);
    free(params);
    free(worker_validation);

    return valid;
}
