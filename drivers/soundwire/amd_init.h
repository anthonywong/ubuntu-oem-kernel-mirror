/* SPDX-License-Identifier: (GPL-2.0 OR BSD-3-Clause) */
/*
 * Copyright (C) 2024 Advanced Micro Devices, Inc. All rights reserved.
 */

#ifndef __AMD_INIT_H
#define __AMD_INIT_H

#include <linux/soundwire/sdw_amd.h>

#define ACP_PAD_PULLDOWN_CTRL				0x0001448
#define ACP_PAD_SCHMEN_CTRL				0x0001450
#define ACP_SW_PAD_KEEPER_EN				0x0001454
#define ACP_PAD_DISABLE_OE_CTRL				0x0001468
#define ACP7X_PAD_SCHMEN_CTRL				ACP_PAD_SCHMEN_CTRL
#define ACP7X_PAD_DISABLE_OE_CTRL			ACP_PAD_DISABLE_OE_CTRL

#define AMD_SDW0_PAD_PULLDOWN_MASK			(BIT(5) | BIT(6))
#define AMD_SDW1_PAD_PULLDOWN_MASK			(BIT(0) | BIT(2))
#define AMD_SDW_PAD_PULLDOWN_MASK	(AMD_SDW0_PAD_PULLDOWN_MASK | AMD_SDW1_PAD_PULLDOWN_MASK)
#define AMD_SDW0_PAD_KEEPER_EN_MASK			BIT(0)
#define AMD_SDW1_PAD_KEEPER_EN_MASK			BIT(4)
#define AMD_SDW_PAD_KEEPER_EN_MASK	(AMD_SDW0_PAD_KEEPER_EN_MASK | AMD_SDW1_PAD_KEEPER_EN_MASK)
#define AMD_SDW0_PAD_OE_CTRL_MASK			(BIT(5) | BIT(6))
#define AMD_SDW1_PAD_OE_CTRL_MASK			(BIT(0) | BIT(2))
#define AMD_SDW_PAD_OE_CTRL_MASK	(AMD_SDW0_PAD_OE_CTRL_MASK | AMD_SDW1_PAD_OE_CTRL_MASK)
#define AMD_SDW0_PAD_SCHMEN_MASK			(BIT(5) | BIT(6))
#define AMD_SDW1_PAD_SCHMEN_MASK			(BIT(0) | BIT(2))
#define AMD_SDW_PAD_SCHMEN_MASK		(AMD_SDW0_PAD_SCHMEN_MASK | AMD_SDW1_PAD_SCHMEN_MASK)

#define ACP7X_PIN_CONFIG			0x0001440
#define AMD_ACP7X_BUMP_PIN_COUNT		9
#define ACP7B_MAX_PIN_CONFIG			0x16
#define ACP7E_MAX_PIN_CONFIG			0x1d
#define ACP7F_MAX_PIN_CONFIG			0x2a

int amd_sdw_manager_start(struct amd_sdw_manager *amd_manager);
int amd_acp7x_sdw_pads_save_masks(struct amd_sdw_manager *amd_manager);
int amd_acp7x_sdw_pads_enable(struct amd_sdw_manager *amd_manager);
void amd_acp7x_sdw_pads_disable(struct amd_sdw_manager *amd_manager);
void amd_acp7x_sdw_pads_oe_ctrl(struct amd_sdw_manager *amd_manager, bool enable);
void amd_acp7x_sdw_pads_clear_all(struct amd_sdw_manager *amd_manager);

static inline void amd_updatel(void __iomem *mmio, int offset, u32 mask, u32 val)
{
	u32 tmp;

	tmp = readl(mmio + offset);
	tmp = (tmp & ~mask) | val;
	writel(tmp, mmio + offset);
}
#endif
