/*
    Copyright(c) 2004-2026 DDCcontrol authors and contributors (see AUTHORS and CONTRIBUTORS)
*/

#include "control_read.h"

#define DIRECT_READ_ATTEMPTS 5

int read_control(struct monitor *mon, const struct control_db *control, int via_daemon,
                 unsigned short *current, unsigned short *maximum)
{
	/* The daemon already retries failed reads. */
	int attempts = via_daemon ? 1 : DIRECT_READ_ATTEMPTS;
	int result;

	if (control->type == command)
		return 0;

	do {
		unsigned short reading, limit;
		result = ddcci_readctrl(mon, control->address, &reading, &limit);
		if (result > 0) {
			*current = reading;
			*maximum = limit;
		}
	} while (result < 0 && --attempts);

	return result;
}
