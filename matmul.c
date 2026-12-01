#include "matmul.h"
#include <stddef.h>

static int min(int a,int b) { return a<b?a:b; }

void matmul_serial(int n,const double *a,const double *b,double *c)
{
    for(int i=0;i<n;i++)
        for(int j=0;j<n;j++)
            for(int k=0;k<n;k++)
                c[(size_t)i*n+j] += a[(size_t)i*n+k]*b[(size_t)k*n+j];
}

void matmul_omp(int n,const double *a,const double *b,double *c)
{
    #pragma omp parallel for schedule(static)
    for(int i=0;i<n;i++)
        for(int j=0;j<n;j++)
            for(int k=0;k<n;k++)
                c[(size_t)i*n+j] += a[(size_t)i*n+k]*b[(size_t)k*n+j];
}

/* Compute one row panel. Each panel owns distinct output rows. */
static void block_panel(int n,int bs,int ii,const double *a,const double *b,double *c)
{
    int ie=min(ii+bs,n);
    for(int jj=0;jj<n;jj+=bs) {
        int je=min(jj+bs,n);
        for(int kk=0;kk<n;kk+=bs) {
            int ke=min(kk+bs,n);
            for(int i=ii;i<ie;i++)
                for(int j=jj;j<je;j++)
                    for(int k=kk;k<ke;k++)
                        c[(size_t)i*n+j] += a[(size_t)i*n+k]*b[(size_t)k*n+j];
        }
    }
}

void matmul_block(int n,int bs,const double *a,const double *b,double *c)
{
    for(int ii=0;ii<n;ii+=bs) block_panel(n,bs,ii,a,b,c);
}

void matmul_block_omp(int n,int bs,const double *a,const double *b,double *c)
{
    #pragma omp parallel for schedule(static)
    for(int ii=0;ii<n;ii+=bs) block_panel(n,bs,ii,a,b,c);
}
