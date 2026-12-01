#include "matmul.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <omp.h>
#include <errno.h>

static int number(const char *s,int lo,int hi)
{
    char *end; errno=0; long x=strtol(s,&end,10);
    if(errno || *s=='\0' || *end || x<lo || x>hi) {
        fprintf(stderr,"Invalid argument: %s\n",s); exit(EXIT_FAILURE);
    }
    return (int)x;
}
static void compute(int method,int n,int bs,const double *a,const double *b,double *c)
{
    switch(method) {
        case 0: matmul_serial(n,a,b,c); break;
        case 1: matmul_omp(n,a,b,c); break;
        case 2: matmul_block(n,bs,a,b,c); break;
        case 3: matmul_block_omp(n,bs,a,b,c); break;
    }
}
static int cmp(const void *a,const void *b)
{
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
static uint32_t rng=12345;
static double sample(void)
{
    rng=1664525u*rng+1013904223u;
    return (double)rng/4294967296.0;
}
int main(int argc,char **argv)
{
    if(argc<5 || argc>7) {
        fprintf(stderr,"Usage: %s N BS THREADS METHOD [REPEATS=5] [CHECK=1]\n",argv[0]);
        return EXIT_FAILURE;
    }
    int n=number(argv[1],1,32768),bs=number(argv[2],1,32768);
    int threads=number(argv[3],1,1024),method=number(argv[4],0,3);
    int repeats=argc>5?number(argv[5],1,1000):5;
    int check=argc>6?number(argv[6],0,1):1;
    if(method==0 || method==2) threads=1;
    omp_set_dynamic(0); omp_set_num_threads(threads);
    int actual=1;
    if(method==1 || method==3) {
        #pragma omp parallel
        {
            #pragma omp single
            actual=omp_get_num_threads();
        }
    }
    size_t count=(size_t)n*n;
    if(count>SIZE_MAX/sizeof(double)) return EXIT_FAILURE;
    size_t bytes=count*sizeof(double);
    double *a=malloc(bytes),*b=malloc(bytes),*c=malloc(bytes);
    double *ref=check?calloc(count,sizeof(double)):NULL;
    double *times=malloc((size_t)repeats*sizeof(double));
    if(!a || !b || !c || !times || (check && !ref)) {
        fprintf(stderr,"Allocation failed\n");
        free(a);free(b);free(c);free(ref);free(times);return EXIT_FAILURE;
    }
    for(size_t i=0;i<count;i++) {a[i]=sample();b[i]=sample();}
    if(check) matmul_serial(n,a,b,ref);
    double error=0.0,checksum=0.0;
    /* Warm-up, followed by repeated measurements. */
    for(int r=-1;r<repeats;r++) {
        memset(c,0,bytes);
        double start=omp_get_wtime();
        compute(method,n,bs,a,b,c);
        double elapsed=omp_get_wtime()-start;
        if(r>=0) times[r]=elapsed;
        checksum=0.0;
        for(size_t i=0;i<count;i++) {
            checksum+=c[i];
            if(check) {
                double e=fabs(c[i]-ref[i])/fmax(1.0,fabs(ref[i]));
                if(!isfinite(e) || e>1e-10) {
                    fprintf(stderr,"Validation failed at %zu: %.17g vs %.17g\n",i,c[i],ref[i]);
                    free(a);free(b);free(c);free(ref);free(times);return EXIT_FAILURE;
                }
                if(e>error) error=e;
            }
        }
    }
    qsort(times,(size_t)repeats,sizeof(double),cmp);
    double t=(times[(repeats-1)/2]+times[repeats/2])/2;
    double gflops=2.0*n*n*n/(t*1e9);
    printf("%d,%d,%d,%d,%d,%.9g,%.9g,%.9g,",method,n,method<2?0:bs,actual,repeats,t,times[0],gflops);
    if(check) printf("%.9g",error); else printf("nan");
    printf(",%.17g\n",checksum);
    free(a);free(b);free(c);free(ref);free(times);
    return EXIT_SUCCESS;
}
