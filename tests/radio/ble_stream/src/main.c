/** @file
 * @brief Register run_test() with BabbleSim. A device without TEST_PASS() fails the test.
 */
#include <stddef.h>

#include <bstests.h>

#include "test.h"

static const struct bst_test_instance tests[] = {
	{
		.test_id = "ble_stream",
		.test_descr = "Stream packets between two devices",
		.test_main_f = run_test,
	},
	BSTEST_END_MARKER,
};

static struct bst_test_list *install(struct bst_test_list *list)
{
	return bst_add_tests(list, tests);
}

bst_test_install_t test_installers[] = {install, NULL};

int main(void)
{
	bst_main();
	return 0;
}
