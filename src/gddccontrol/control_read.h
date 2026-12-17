/*
    Copyright(c) 2004-2026 DDCcontrol authors and contributors (see AUTHORS and CONTRIBUTORS)
*/

#ifndef GDDCCONTROL_CONTROL_READ_H
#define GDDCCONTROL_CONTROL_READ_H

#include "ddcci.h"

/* Only update the outputs on success (> 0). Commands and unsupported controls
 * return 0. A negative result is the last read error. */
int read_control(struct monitor *mon, const struct control_db *control, int via_daemon,
                 unsigned short *current, unsigned short *maximum);

#endif
