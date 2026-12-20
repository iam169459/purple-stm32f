#include <stdio.h>
#include "sim_hw.h"

int firmware_main(void);

int main(void) {
    sim_reset();
    int rc = firmware_main();
    printf("full firmware simulation finished: %d\n", rc);
    return rc;
}
