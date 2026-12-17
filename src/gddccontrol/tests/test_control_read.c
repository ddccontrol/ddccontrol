/*
    Copyright(c) 2004-2026 DDCcontrol authors and contributors (see AUTHORS and CONTRIBUTORS)
*/

#include "config.h"
#include "../control_read.h"
#include "internal.h"

#include <glib.h>

/* Drive ddcci_readctrl through its monitor interface without a display or bus. */
struct mock_monitor {
	struct monitor mon;
	int reads;
	int failures;
	int reply;
};

static int mock_read(struct monitor *mon, unsigned char address,
                     unsigned short *current, unsigned short *maximum)
{
	struct mock_monitor *mock = (struct mock_monitor *)mon;

	g_assert_cmphex(address, ==, 0x10);
	mock->reads++;
	/* Even a failed request can write output arguments. */
	*current = 0x1234;
	*maximum = 0xabcd;
	return mock->reads <= mock->failures ? -1 : mock->reply;
}

static void check_read(enum control_type type, gboolean via_daemon, int failures,
                       int reply, int expected_reads, int expected_result)
{
	static const struct monitor_vtable ops = { .readctrl = mock_read };
	struct mock_monitor mock = {
		.mon.__vtable = &ops, .failures = failures, .reply = reply
	};
	struct control_db control = { .address = 0x10, .type = type };
	unsigned short current = 25, maximum = 50;
	int result = read_control(&mock.mon, &control, via_daemon, &current, &maximum);

	g_assert_cmpint(mock.reads, ==, expected_reads);
	g_assert_cmpint(result, ==, expected_result);
	g_assert_cmpuint(current, ==, expected_result > 0 ? 0x1234 : 25);
	g_assert_cmpuint(maximum, ==, expected_result > 0 ? 0xabcd : 50);
}

static void test_direct_reads(void)
{
	for (int failures = 0; failures < 5; failures++)
		check_read(value, FALSE, failures, 1, failures + 1, 1);
	check_read(value, FALSE, 5, 1, 5, -1);
	check_read(list, FALSE, 1, 1, 2, 1);
}

static void test_daemon_reads(void)
{
	check_read(value, TRUE, 0, 1, 1, 1);
	check_read(value, TRUE, 1, 1, 1, -1);
	check_read(value, TRUE, 0, -10, 1, -10);
}

static void test_unsupported_and_commands(void)
{
	check_read(value, FALSE, 0, 0, 1, 0);
	check_read(list, FALSE, 1, 0, 2, 0);
	check_read(command, FALSE, 0, 1, 0, 0);
	check_read(command, TRUE, 0, 1, 0, 0);
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/gui/read-control/direct", test_direct_reads);
	g_test_add_func("/gui/read-control/daemon", test_daemon_reads);
	g_test_add_func("/gui/read-control/unsupported-and-commands", test_unsupported_and_commands);
	return g_test_run();
}
