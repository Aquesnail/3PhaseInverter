#ifndef CURRENT_H
#define CURRENT_H

#include "user_driver.h"

void CurrentLoop_Step(const FastAdcSample_t *sample, void *ctx);

#endif
