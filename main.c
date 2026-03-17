#include <C:/plplot-install/include/plplot/plplot.h>

int main(void) {

    printf("Hello, World!\n");

    plsdev("svg"); 
    plinit();
    

    PLFLT x[2] = {0.0, 1.0};
    PLFLT y[2] = {0.0, 1.0};

    plenv(0.0, 1.0, 0.0, 1.0, 0, 0);
    plline(2, x, y);



    return 0;

}