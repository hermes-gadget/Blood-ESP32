// Platform shim: ESP-IDF calls app_main(); the Blood export does the work.
#include <stdio.h>

extern int blood_main(void);

void app_main(void)
{
    int v = blood_main();
    printf("blood_main returned %d\n", v);
    fflush(stdout);
}
