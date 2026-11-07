#include <linux/types.h>

#include "supercall/internal.h"
#include "manager/manager_identity.h"
#include "policy/allowlist.h"
#include "manager/throne_tracker.h"

extern bool allow_shell;

// Permission check functions
bool only_manager(void)
{
	if (!ksu_is_manager_appid_valid()) {
		track_throne(false);
	}
	return is_manager();
}

bool only_root(void)
{
	return current_uid().val == 0;
}

bool manager_or_root(void)
{
	if (current_uid().val == 0)
		return true;
	if (allow_shell && current_uid().val == 2000)
		return true;
	if (!ksu_is_manager_appid_valid()) {
		track_throne(false);
	}
	return is_manager();
}

bool always_allow(void)
{
	return true; // No permission check
}

bool allowed_for_su(void)
{
	if (current_uid().val == 0)
		return true;
	if (allow_shell && current_uid().val == 2000)
		return true;
	if (!ksu_is_manager_appid_valid()) {
		track_throne(false);
	}
	bool is_allowed = is_manager() || ksu_is_allow_uid_for_current(current_uid().val);
	return is_allowed;
}
