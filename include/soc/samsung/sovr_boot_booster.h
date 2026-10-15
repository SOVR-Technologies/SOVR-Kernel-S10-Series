/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _SOVR_BOOT_BOOSTER_H
#define _SOVR_BOOT_BOOSTER_H

#include <linux/types.h>

#ifdef CONFIG_SOVR_BOOT_BOOSTER
extern bool sovr_is_boot_booster_active(void);
extern void sovr_boot_boost_finish(void);
#else
static inline bool sovr_is_boot_booster_active(void) { return false; }
static inline void sovr_boot_boost_finish(void) {}
#endif

#endif /* _SOVR_BOOT_BOOSTER_H */
