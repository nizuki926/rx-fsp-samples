#include "hal_data.h"
#include "lag_demo.h"

void hal_entry(void)
{
    lag_demo_run();
}
