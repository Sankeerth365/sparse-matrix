#include "sparsemat.h"
#include <stdio.h>
#include <stdlib.h>

//This project implements a sparse matrix data structure in C using linked lists to efficiently store and manipulate matrices. 
//Each non-zero entry in the matrix is represented as a node in a linked list, allowing for reducede memory usage and faster operations on sparse data. 
//The key functionalities are imlpemented using loading a matrix from a file, accessing a matrix element, setting or updating values, saving a matrix to a file, adding two sparse matrices
//and properly deallocating memory. The linked list is maintained in sorted row-major order to ensure efficient traversal and operations. This implementation 
//ensures correctness and performance for matrix operations in a sparse context

sp_tuples * load_tuples(char* input_file) {
    FILE *fp = fopen(input_file, "r");
    if (!fp) return NULL;
    
    sp_tuples *mat = malloc(sizeof(sp_tuples));
    if (!mat) {
        fclose(fp);
        return NULL;
    }
    
    // Read dimensions
    fscanf(fp, "%d %d", &mat->m, &mat->n);
    mat->nz = 0;
    mat->tuples_head = NULL;
    
    int row, col;
    double value;
    
    // Read each tuple
    while (fscanf(fp, "%d %d %lf", &row, &col, &value) == 3) {
        if (value != 0) {  // Only add non-zero values
            set_tuples(mat, row, col, value);
        }
    }
    
    fclose(fp);
    return mat;
}

double gv_tuples(sp_tuples * mat_t, int row, int col) {
    if (!mat_t) return 0;
    
    sp_tuples_node *current = mat_t->tuples_head;
    while (current) {
        if (current->row == row && current->col == col) {
            return current->value;
        }
        current = current->next;
    }
    return 0;
}

void set_tuples(sp_tuples * mat_t, int row, int col, double value) {
    if (!mat_t || row < 0 || col < 0 || row >= mat_t->m || col >= mat_t->n) return;
    
    sp_tuples_node *prev = NULL;
    sp_tuples_node *current = mat_t->tuples_head;
    
    // Find position to insert/update
    while (current && (current->row < row || (current->row == row && current->col < col))) {
        prev = current;
        current = current->next;
    }
    
    // Found existing node
    if (current && current->row == row && current->col == col) {
        if (value == 0) {
            // Remove node
            if (prev) prev->next = current->next;
            else mat_t->tuples_head = current->next;
            free(current);
            mat_t->nz--;
        } else {
            current->value = value;
        }
        return;
    }
    
    // Need to insert new node
    if (value != 0) {
        sp_tuples_node *new_node = malloc(sizeof(sp_tuples_node));
        if (!new_node) return;
        
        new_node->row = row;
        new_node->col = col;
        new_node->value = value;
        new_node->next = current;
        
        if (prev) prev->next = new_node;
        else mat_t->tuples_head = new_node;
        
        mat_t->nz++;
    }
}

void save_tuples(char * file_name, sp_tuples * mat_t) {
    if (!mat_t || !file_name) return;
    
    FILE *fp = fopen(file_name, "w");
    if (!fp) return;
    
    // Write dimensions
    fprintf(fp, "%d %d\n", mat_t->m, mat_t->n);
    
    // Write non-zero elements
    sp_tuples_node *current = mat_t->tuples_head;
    while (current) {
        fprintf(fp, "%d %d %lf\n", current->row, current->col, current->value);
        current = current->next;
    }
    
    fclose(fp);
}

sp_tuples * add_tuples(sp_tuples * matA, sp_tuples * matB) {
    if (!matA || !matB || matA->m != matB->m || matA->n != matB->n) return NULL;
    
    sp_tuples *result = malloc(sizeof(sp_tuples));
    if (!result) return NULL;
    
    result->m = matA->m;
    result->n = matA->n;
    result->nz = 0;
    result->tuples_head = NULL;
    
    // Add all elements from matA
    sp_tuples_node *current = matA->tuples_head;
    while (current) {
        set_tuples(result, current->row, current->col, current->value);
        current = current->next;
    }
    
    // Add all elements from matB
    current = matB->tuples_head;
    while (current) {
        double existing = gv_tuples(result, current->row, current->col);
        set_tuples(result, current->row, current->col, existing + current->value);
        current = current->next;
    }
    
    return result;
}

sp_tuples * mult_tuples(sp_tuples * matA, sp_tuples * matB) {
    if (!matA || !matB || matA->n != matB->m) return NULL;
    
    sp_tuples *result = malloc(sizeof(sp_tuples));
    if (!result) return NULL;
    
    result->m = matA->m;
    result->n = matB->n;
    result->nz = 0;
    result->tuples_head = NULL;
    
    // For each non-zero element in A
    sp_tuples_node *a_current = matA->tuples_head;
    while (a_current) {
        // Find matching elements in B where B's row equals A's column
        sp_tuples_node *b_current = matB->tuples_head;
        while (b_current) {
            if (a_current->col == b_current->row) {
                // Multiply these elements and add to result
                double product = a_current->value * b_current->value;
                if (product != 0) {
                    double existing = gv_tuples(result, a_current->row, b_current->col);
                    set_tuples(result, a_current->row, b_current->col, existing + product);
                }
            }
            b_current = b_current->next;
        }
        a_current = a_current->next;
    }
    
    return result;
}

void destroy_tuples(sp_tuples * mat_t) {
    if (!mat_t) return;
    
    sp_tuples_node *current = mat_t->tuples_head;
    while (current) {
        sp_tuples_node *next = current->next;
        free(current);
        current = next;
    }
    
    free(mat_t);
}

