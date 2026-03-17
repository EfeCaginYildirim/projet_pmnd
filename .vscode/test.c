#include "math.h"

int courbe_sinus() {
    int N=1000;
    double x[N] ;
    double y[N] ;
    int i ;
    for (i = 0 ; i<N ; i++) {
        x[i]= i*2*3.14/N ;
        y[i]= sin(x[i]) ;
        printf(" %f " , y[i]) ;
    }

}