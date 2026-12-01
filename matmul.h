#ifndef MATMUL_H
#define MATMUL_H
void matmul_serial(int n,const double *a,const double *b,double *c);
void matmul_omp(int n,const double *a,const double *b,double *c);
void matmul_block(int n,int bs,const double *a,const double *b,double *c);
void matmul_block_omp(int n,int bs,const double *a,const double *b,double *c);
#endif
