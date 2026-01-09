#ifndef __LOG_H__
#define __LOG_H__

#include <stdio.h>

#define pr_info(fmt, args...) \
    do { printf("[INFO] " fmt "\n", ##args); } while (0)

#define pr_err(fmt, args...) \
    do { printf("[ERROR] " fmt "\n", ##args); } while (0)

#endif