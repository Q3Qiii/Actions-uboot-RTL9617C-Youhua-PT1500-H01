// SPDX-License-Identifier: GPL-2.0-only
/*
 * Youhua PT1500-H01 (RTL9617C).
 *
 * The wired variant of the PT1500-H10-CT: same SoC, same flash layout, same
 * lamp and key wiring, minus the FXS telephone port. The boot policy, the
 * environment and the key handling come from board/realtek/common, and the
 * flash layout is in layout.c. Its four LAN ports are driven by external
 * RTL8211 PHYs that sit at the same MDIO addresses as on the H10-CT.
 */
#include <config.h>
#include <init.h>
#include <asm/global_data.h>
#include <asm/arch/soc.h>
#include <rtk_board.h>
#ifdef CONFIG_RTK_WEB_FAILSAFE
#include <failsafe/failsafe.h>
#endif
#include <linux/errno.h>
#include <rtl9617c_gphy.h>

DECLARE_GLOBAL_DATA_PTR;

int board_init(void)
{
	rtl9617c_early_init();
#ifdef CONFIG_RTK_WEB_FAILSAFE
	rtk_board_reset_latch();
#endif

	rtl9617c_gphy_init();

	return 0;
}

void board_preboot_os(void)
{
	rtk_board_preboot();
}

int board_late_init(void)
{
	rtk_board_late_env();
#ifdef CONFIG_RTK_WEB_FAILSAFE
	rtk_board_failsafe_spy();
#endif

	return 0;
}
