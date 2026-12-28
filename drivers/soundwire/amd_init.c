// SPDX-License-Identifier: (GPL-2.0 OR BSD-3-Clause)
/*
 * SoundWire AMD Manager Initialize routines
 *
 * Initializes and creates SDW devices based on ACPI and Hardware values
 *
 * Copyright 2024 Advanced Micro Devices, Inc.
 */

#include <linux/acpi.h>
#include <linux/cleanup.h>
#include <linux/export.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "amd_init.h"

/*
 * Pin-config group: maps {clock, data[0..3]} to bump-pin indices per manager.
 * -1 indicates the pin is not present for that lane.
 */
struct sdw_pin_config_group {
	s8 clock;
	s8 data[4];
};

/*
 * Clock and data bump-pin assignments per manager instance.
 * Data[0] is the primary (single-lane) data pad used for non-GSYNC operation.
 */
static const struct sdw_pin_config_group acp7b_pin_config[AMD_ACP7X_SDW_MAX_MANAGER_COUNT] = {
	[ACP_SDW0] = { .clock = 0, .data = { 1,  2,  3,  5 } },
	[ACP_SDW1] = { .clock = 2, .data = { 3,  5,  7,  1 } },
	[ACP_SDW2] = { .clock = 4, .data = { 5,  7,  1,  2 } },
	[ACP_SDW3] = { .clock = 6, .data = { 7,  1,  2,  5 } },
};

/*
 * ACP7E bump-pin assignments per manager instance.
 * SW0: CLK=BumpPin_5, DATA={BumpPin_6,1,3,4}
 * SW1: CLK=BumpPin_0, DATA={BumpPin_2}
 * SW2: CLK=BumpPin_5, DATA={BumpPin_6,1,3,4}
 * SW3: CLK=BumpPin_0, DATA={BumpPin_2}
 */
static const struct sdw_pin_config_group acp7e_pin_config[AMD_ACP7X_SDW_MAX_MANAGER_COUNT] = {
	[ACP_SDW0] = { .clock = 5, .data = { 6,  1,  3,  4 } },
	[ACP_SDW1] = { .clock = 0, .data = { 2, -1, -1, -1 } },
	[ACP_SDW2] = { .clock = 5, .data = { 6,  1,  3,  4 } },
	[ACP_SDW3] = { .clock = 0, .data = { 2, -1, -1, -1 } },
};

/*
 * ACP7F bump-pin assignments per manager instance.
 * SW2 uses BumpPin_8 (clock) and BumpPin_1 (data) in multi-link configs.
 */
static const struct sdw_pin_config_group acp7f_pin_config[AMD_ACP7X_SDW_MAX_MANAGER_COUNT] = {
	[ACP_SDW0] = { .clock = 5, .data = { 6,  1,  3,  4 } },
	[ACP_SDW1] = { .clock = 0, .data = { 2, -1, -1, -1 } },
	[ACP_SDW2] = { .clock = 8, .data = { 1, -1, -1, -1 } },
	[ACP_SDW3] = { .clock = 0, .data = { 2, -1, -1, -1 } },
};

/*
 * Bump-pin to bit-position mappings for pad control registers.
 * Index = bump pin, value = bit position (-1 = not present for this revision).
 * BumpPin_0 has no keeper-control bit on ACP7B/7E/7F, but it has
 * Schmitt-trigger and output-enable control bits.
 * ACP7B also has no keeper-control bits for BumpPins 4, 6, and 8.
 *
 * Keeper register:
 *   ACP7B: { -1, 0, 1, 2, -1, 3, -1, 4, -1 }
 *   ACP7E: { -1, 1, 4, 2,  3, -1,  0, -1, -1 }
 *   ACP7F: { -1, 1, 4, 2,  3, -1,  0,  1,  1 }
 *
 * ACP7X_PAD_SCHMEN_CTRL and ACP7X_PAD_DISABLE_OE_CTRL use the same identity
 * mapping per revision. The separate disable_oe_map pointer allows future
 * revisions to use a different output-disable layout.
 *
 *   ACP7B: { 0, 1, 2, 3, 4, 5, 6, 7, -1 }
 *   ACP7E: { 0, 1, 2, 3, 4, 5, 6, -1, -1 }
 *   ACP7F: { 0, 1, 2, 3, 4, 5, 6,  7,  8 }
 */
static const s8 acp7b_pad_to_bit_keeper[AMD_ACP7X_BUMP_PIN_COUNT] = {
	-1, 0, 1, 2, -1, 3, -1, 4, -1,
};

static const s8 acp7e_pad_to_bit_keeper[AMD_ACP7X_BUMP_PIN_COUNT] = {
	-1, 1, 4, 2, 3, -1, 0, -1, -1,
};

/* ACP7F: BumpPin_1 (SW2 data) and BumpPin_8 (SW2 clock) both map to
 * keeper bit 1 - this is intentional HW layout for the ACP7F SoundWire
 * SW2 instance where both pads share the same keeper control bit.
 */
static const s8 acp7f_pad_to_bit_keeper[AMD_ACP7X_BUMP_PIN_COUNT] = {
	-1, 1, 4, 2, 3, -1, 0, 1, 1,
};

static const s8 acp7b_pad_to_bit_schmen[AMD_ACP7X_BUMP_PIN_COUNT] = {
	0, 1, 2, 3, 4, 5, 6, 7, -1,
};

static const s8 acp7e_pad_to_bit_schmen[AMD_ACP7X_BUMP_PIN_COUNT] = {
	0, 1, 2, 3, 4, 5, 6, -1, -1,
};

static const s8 acp7f_pad_to_bit_schmen[AMD_ACP7X_BUMP_PIN_COUNT] = {
	0, 1, 2, 3, 4, 5, 6, 7, 8,
};

static int amd_acp63_enable_sdw_pads(void __iomem *mmio, u32 link_mask,
				     u32 acp_rev, struct device *dev)
{
	u32 pad_keeper_mask, pad_pulldown_mask, pad_schmen_mask, pad_oe_mask;
	bool needs_schmen_oe;

	switch (acp_rev) {
	case ACP70_PCI_REV_ID:
	case ACP71_PCI_REV_ID:
	case ACP72_PCI_REV_ID:
		needs_schmen_oe = true;
		break;
	case ACP63_PCI_REV_ID:
		needs_schmen_oe = false;
		break;
	default:
		dev_err(dev, "unsupported ACP revision 0x%x\n", acp_rev);
		return -EINVAL;
	}

	switch (link_mask) {
	case 1:
		pad_keeper_mask = AMD_SDW0_PAD_KEEPER_EN_MASK;
		pad_pulldown_mask = AMD_SDW0_PAD_PULLDOWN_MASK;
		pad_schmen_mask = AMD_SDW0_PAD_SCHMEN_MASK;
		pad_oe_mask = AMD_SDW0_PAD_OE_CTRL_MASK;
		break;
	case 2:
		pad_keeper_mask = AMD_SDW1_PAD_KEEPER_EN_MASK;
		pad_pulldown_mask = AMD_SDW1_PAD_PULLDOWN_MASK;
		pad_schmen_mask = AMD_SDW1_PAD_SCHMEN_MASK;
		pad_oe_mask = AMD_SDW1_PAD_OE_CTRL_MASK;
		break;
	case 3:
		pad_keeper_mask = AMD_SDW_PAD_KEEPER_EN_MASK;
		pad_pulldown_mask = AMD_SDW_PAD_PULLDOWN_MASK;
		pad_schmen_mask = AMD_SDW_PAD_SCHMEN_MASK;
		pad_oe_mask = AMD_SDW_PAD_OE_CTRL_MASK;
		break;
	default:
		dev_err(dev, "No SDW Links are enabled\n");
		return -ENODEV;
	}

	amd_updatel(mmio, ACP_SW_PAD_KEEPER_EN, pad_keeper_mask, pad_keeper_mask);
	amd_updatel(mmio, ACP_PAD_PULLDOWN_CTRL, pad_pulldown_mask, 0);
	if (needs_schmen_oe) {
		amd_updatel(mmio, ACP_PAD_SCHMEN_CTRL, pad_schmen_mask, pad_schmen_mask);
		amd_updatel(mmio, ACP_PAD_DISABLE_OE_CTRL, pad_oe_mask, 0);
	}

	return 0;
}

/*
 * Compute bitmask for a pad control register given a manager's bump-pin layout.
 * Only the clock and primary data pad (lane 0) are programmed for single-lane use.
 */
static u32 acp7x_sdw_compute_pad_bit_mask(const struct sdw_pin_config_group *cfg,
					  const s8 *bit_map)
{
	u32 mask = 0;
	s8 bit;

	if (cfg->clock >= 0 && cfg->clock < AMD_ACP7X_BUMP_PIN_COUNT) {
		bit = bit_map[cfg->clock];
		if (bit >= 0)
			mask |= BIT(bit);
	}

	if (cfg->data[0] >= 0 && cfg->data[0] < AMD_ACP7X_BUMP_PIN_COUNT) {
		bit = bit_map[cfg->data[0]];
		if (bit >= 0)
			mask |= BIT(bit);
	}

	return mask;
}

static int amd_acp7x_select_pad_tables(u32 acp_rev, struct device *dev,
				       const struct sdw_pin_config_group **table,
				       const s8 **keeper_map, const s8 **schmen_map,
				       const s8 **disable_oe_map, u32 *max_pin_config)
{
	switch (acp_rev) {
	case ACP7B_PCI_REV_ID:
		*max_pin_config = ACP7B_MAX_PIN_CONFIG;
		*table = acp7b_pin_config;
		*keeper_map = acp7b_pad_to_bit_keeper;
		*schmen_map = acp7b_pad_to_bit_schmen;
		*disable_oe_map = acp7b_pad_to_bit_schmen;
		break;
	case ACP7E_PCI_REV_ID:
		*max_pin_config = ACP7E_MAX_PIN_CONFIG;
		*table = acp7e_pin_config;
		*keeper_map = acp7e_pad_to_bit_keeper;
		*schmen_map = acp7e_pad_to_bit_schmen;
		*disable_oe_map = acp7e_pad_to_bit_schmen;
		break;
	case ACP7F_PCI_REV_ID:
		*max_pin_config = ACP7F_MAX_PIN_CONFIG;
		*table = acp7f_pin_config;
		*keeper_map = acp7f_pad_to_bit_keeper;
		*schmen_map = acp7f_pad_to_bit_schmen;
		*disable_oe_map = acp7f_pad_to_bit_schmen;
		break;
	default:
		dev_err(dev, "%s: unsupported ACP rev 0x%x\n", __func__, acp_rev);
		return -ENODEV;
	}
	return 0;
}

static int amd_acp7x_enable_sdw_pads(void __iomem *mmio, u32 link_mask, struct device *dev,
				     u32 acp_rev)
{
	const struct sdw_pin_config_group *pin_cfg_table;
	const s8 *keeper_map, *schmen_map, *disable_oe_map;
	u32 max_pin_config;
	u32 pad_keeper_en = 0;
	u32 pad_schmen = 0;
	u32 pad_disable_oe_mask = 0;
	u32 pin_config;
	int i, ret;

	pin_config = readl(mmio + ACP7X_PIN_CONFIG);

	ret = amd_acp7x_select_pad_tables(acp_rev, dev, &pin_cfg_table,
					  &keeper_map, &schmen_map,
					  &disable_oe_map, &max_pin_config);
	if (ret)
		return ret;

	if (pin_config == 0 || pin_config > max_pin_config) {
		dev_err(dev, "Unsupported ACP7X_PIN_CONFIG:0x%x for ACP Rev:0x%x\n",
			pin_config, acp_rev);
		return -ENODEV;
	}

	for (i = 0; i < AMD_ACP7X_SDW_MAX_MANAGER_COUNT; i++) {
		if (!(link_mask & BIT(i)))
			continue;
		pad_keeper_en |= acp7x_sdw_compute_pad_bit_mask(&pin_cfg_table[i], keeper_map);
		pad_schmen |= acp7x_sdw_compute_pad_bit_mask(&pin_cfg_table[i], schmen_map);
		pad_disable_oe_mask |= acp7x_sdw_compute_pad_bit_mask(&pin_cfg_table[i],
								 disable_oe_map);
	}

	/*
	 * Program pad control registers in HW-required sequence:
	 *   1. KEEPER_EN - latch/keep pad state
	 *   2. SCHMEN_CTRL - enable Schmitt trigger on input pads
	 *   3. DISABLE_OE_CTRL - clear output-disable bits to enable output drivers
	 */
	if (pad_keeper_en)
		amd_updatel(mmio, ACP_SW_PAD_KEEPER_EN, pad_keeper_en, pad_keeper_en);

	if (pad_schmen)
		amd_updatel(mmio, ACP7X_PAD_SCHMEN_CTRL, pad_schmen, pad_schmen);

	if (pad_disable_oe_mask)
		amd_updatel(mmio, ACP7X_PAD_DISABLE_OE_CTRL, pad_disable_oe_mask, 0);

	return 0;
}

static int amd_acp7x_sdw_pads_compute_masks(struct amd_sdw_manager *amd_manager,
					    u32 *keeper_en, u32 *schmen, u32 *disable_oe)
{
	const struct sdw_pin_config_group *pin_cfg_table;
	const s8 *keeper_map, *schmen_map, *disable_oe_map;
	u32 max_pin_config;
	u32 pin_config;
	int ret;

	pin_config = readl(amd_manager->acp_mmio + ACP7X_PIN_CONFIG);

	ret = amd_acp7x_select_pad_tables(amd_manager->acp_rev, amd_manager->dev,
					  &pin_cfg_table, &keeper_map, &schmen_map,
					  &disable_oe_map, &max_pin_config);
	if (ret)
		return ret;

	if (pin_config == 0 || pin_config > max_pin_config) {
		dev_err(amd_manager->dev,
			"%s unsupported ACP7X_PIN_CONFIG 0x%x for rev 0x%x\n",
			__func__, pin_config, amd_manager->acp_rev);
		return -ENODEV;
	}

	*keeper_en = acp7x_sdw_compute_pad_bit_mask(&pin_cfg_table[amd_manager->instance],
						    keeper_map);
	*schmen = acp7x_sdw_compute_pad_bit_mask(&pin_cfg_table[amd_manager->instance],
						 schmen_map);
	*disable_oe = acp7x_sdw_compute_pad_bit_mask(&pin_cfg_table[amd_manager->instance],
						     disable_oe_map);
	return 0;
}

int amd_acp7x_sdw_pads_save_masks(struct amd_sdw_manager *amd_manager)
{
	u32 pad_keeper_en, pad_schmen, pad_disable_oe_mask;
	int ret;

	ret = amd_acp7x_sdw_pads_compute_masks(amd_manager, &pad_keeper_en,
					       &pad_schmen, &pad_disable_oe_mask);
	if (ret)
		return ret;

	amd_manager->pad_keeper_en = pad_keeper_en;
	amd_manager->pad_schmen = pad_schmen;
	amd_manager->pad_disable_oe_mask = pad_disable_oe_mask;
	return 0;
}

int amd_acp7x_sdw_pads_enable(struct amd_sdw_manager *amd_manager)
{
	u32 pad_keeper_en, pad_schmen, pad_disable_oe_mask;
	int ret;

	ret = amd_acp7x_sdw_pads_compute_masks(amd_manager, &pad_keeper_en,
					       &pad_schmen, &pad_disable_oe_mask);
	if (ret)
		return ret;

	/* Program in HW-required sequence: KEEPER -> SCHMEN -> DISABLE_OE */
	mutex_lock(amd_manager->acp_sdw_lock);
	if (pad_keeper_en)
		amd_updatel(amd_manager->acp_mmio, ACP_SW_PAD_KEEPER_EN,
			    pad_keeper_en, pad_keeper_en);
	if (pad_schmen)
		amd_updatel(amd_manager->acp_mmio, ACP7X_PAD_SCHMEN_CTRL,
			    pad_schmen, pad_schmen);
	if (pad_disable_oe_mask)
		amd_updatel(amd_manager->acp_mmio, ACP7X_PAD_DISABLE_OE_CTRL,
			    pad_disable_oe_mask, 0);
	mutex_unlock(amd_manager->acp_sdw_lock);

	amd_manager->pad_keeper_en = pad_keeper_en;
	amd_manager->pad_schmen = pad_schmen;
	amd_manager->pad_disable_oe_mask = pad_disable_oe_mask;
	return 0;
}

void amd_acp7x_sdw_pads_disable(struct amd_sdw_manager *amd_manager)
{
	if (!amd_manager->pad_disable_oe_mask)
		return;

	mutex_lock(amd_manager->acp_sdw_lock);
	amd_updatel(amd_manager->acp_mmio, ACP7X_PAD_DISABLE_OE_CTRL,
		    amd_manager->pad_disable_oe_mask,
		    amd_manager->pad_disable_oe_mask);
	mutex_unlock(amd_manager->acp_sdw_lock);
}

void amd_acp7x_sdw_pads_clear_all(struct amd_sdw_manager *amd_manager)
{
	/* Clear all pad registers in reverse order: OE -> Schmen -> Keeper */
	mutex_lock(amd_manager->acp_sdw_lock);
	if (amd_manager->pad_disable_oe_mask)
		amd_updatel(amd_manager->acp_mmio, ACP7X_PAD_DISABLE_OE_CTRL,
			    amd_manager->pad_disable_oe_mask,
			    amd_manager->pad_disable_oe_mask);

	if (amd_manager->pad_schmen)
		amd_updatel(amd_manager->acp_mmio, ACP7X_PAD_SCHMEN_CTRL,
			    amd_manager->pad_schmen, 0);

	if (amd_manager->pad_keeper_en)
		amd_updatel(amd_manager->acp_mmio, ACP_SW_PAD_KEEPER_EN,
			    amd_manager->pad_keeper_en, 0);
	mutex_unlock(amd_manager->acp_sdw_lock);
}

/*
 * amd_acp7x_sdw_pads_oe_ctrl - enable or disable OE control for ACP7B/7E/7F
 *
 * Clock-stop suspend/resume sequence (power domain stays on):
 *   suspend: disable OE (set DISABLE_OE bits) to tri-state outputs
 *   resume:  enable OE (clear DISABLE_OE bits) to drive outputs again
 *
 * Uses pad_disable_oe_mask saved at probe time by amd_acp7x_sdw_pads_save_masks()
 * and reused for every clock-stop cycle.
 * Equivalent to amd_acp63_sdw_oe_ctrl() used by ACP6.3/7.0/7.1/7.2.
 */
void amd_acp7x_sdw_pads_oe_ctrl(struct amd_sdw_manager *amd_manager, bool enable)
{
	if (!amd_manager->pad_disable_oe_mask)
		return;

	mutex_lock(amd_manager->acp_sdw_lock);
	/*
	 * DISABLE_OE register: set bits = tri-state (OE off),
	 *                       clear bits = drive (OE on).
	 */
	amd_updatel(amd_manager->acp_mmio, ACP7X_PAD_DISABLE_OE_CTRL,
		    amd_manager->pad_disable_oe_mask,
		    enable ? 0 : amd_manager->pad_disable_oe_mask);
	mutex_unlock(amd_manager->acp_sdw_lock);
}

static int sdw_amd_cleanup(struct sdw_amd_ctx *ctx)
{
	int i;

	for (i = 0; i < ctx->count; i++) {
		if (!(ctx->link_mask & BIT(i)))
			continue;
		platform_device_unregister(ctx->pdev[i]);
	}
	kfree(ctx->pdev);

	return 0;
}

static struct sdw_amd_ctx *sdw_amd_probe_controller(struct sdw_amd_res *res)
{
	struct platform_device_info *pdevinfo;
	struct acp_sdw_pdata *sdw_pdata;
	struct sdw_amd_ctx *ctx;
	struct acpi_device *adev;
	u32 link_mask;
	int count, index, max_manager_count;
	int ret;

	if (!res)
		return NULL;

	adev = acpi_fetch_acpi_dev(res->handle);
	if (!adev)
		return NULL;

	if (!res->count)
		return NULL;

	count = res->count;
	dev_dbg(&adev->dev, "Creating %d SDW Link devices\n", count);
	switch (res->acp_rev) {
	case ACP63_PCI_REV_ID:
	case ACP70_PCI_REV_ID:
	case ACP71_PCI_REV_ID:
	case ACP72_PCI_REV_ID:
		max_manager_count = AMD_ACP63_SDW_MAX_MANAGER_COUNT;
		break;
	case ACP7B_PCI_REV_ID:
	case ACP7E_PCI_REV_ID:
	case ACP7F_PCI_REV_ID:
		max_manager_count = AMD_ACP7X_SDW_MAX_MANAGER_COUNT;
		break;
	default:
		dev_err(&adev->dev, "unsupported ACP revision: 0x%x\n", res->acp_rev);
		return NULL;
	}

	switch (res->acp_rev) {
	case ACP63_PCI_REV_ID:
	case ACP70_PCI_REV_ID:
	case ACP71_PCI_REV_ID:
	case ACP72_PCI_REV_ID:
		ret = amd_acp63_enable_sdw_pads(res->mmio_base, res->link_mask,
						res->acp_rev, res->parent);
		break;
	case ACP7B_PCI_REV_ID:
	case ACP7E_PCI_REV_ID:
	case ACP7F_PCI_REV_ID:
		ret = amd_acp7x_enable_sdw_pads(res->mmio_base, res->link_mask,
						res->parent, res->acp_rev);
		break;
	default:
		dev_err(&adev->dev, "unsupported ACP revision: 0x%x\n", res->acp_rev);
		return NULL;
	}
	if (ret)
		return NULL;

	/*
	 * we need to alloc/free memory manually and can't use devm:
	 * this routine may be called from a workqueue, and not from
	 * the parent .probe.
	 * If devm_ was used, the memory might never be freed on errors.
	 */
	ctx = kzalloc_obj(*ctx);
	if (!ctx)
		return NULL;

	ctx->count = count;
	ctx->link_mask = res->link_mask;

	ctx->pdev = kcalloc(max_manager_count, sizeof(*ctx->pdev), GFP_KERNEL);
	if (!ctx->pdev) {
		kfree(ctx);
		return NULL;
	}

	struct resource *sdw_res __free(kfree) = kzalloc_obj(*sdw_res);
	if (!sdw_res) {
		kfree(ctx->pdev);
		kfree(ctx);
		return NULL;
	}
	sdw_res->flags = IORESOURCE_MEM;
	sdw_res->start = res->addr;
	sdw_res->end = res->addr + res->reg_range;

	sdw_pdata = kcalloc(max_manager_count, sizeof(*sdw_pdata), GFP_KERNEL);
	if (!sdw_pdata) {
		kfree(ctx->pdev);
		kfree(ctx);
		return NULL;
	}

	pdevinfo = kcalloc(max_manager_count, sizeof(*pdevinfo), GFP_KERNEL);
	if (!pdevinfo) {
		kfree(sdw_pdata);
		kfree(ctx->pdev);
		kfree(ctx);
		return NULL;
	}

	link_mask = ctx->link_mask;
	for (index = 0; index < count; index++) {
		if (!(link_mask & BIT(index)))
			continue;

		sdw_pdata[index].instance = index;
		sdw_pdata[index].acp_sdw_lock = res->acp_lock;
		sdw_pdata[index].acp_wake_lock = res->acp_wake_lock;
		sdw_pdata[index].acp_rev = res->acp_rev;
		sdw_pdata[index].irq = res->irq;
		pdevinfo[index].name = "amd_sdw_manager";
		pdevinfo[index].id = index;
		pdevinfo[index].parent = res->parent;
		pdevinfo[index].num_res = 1;
		pdevinfo[index].res = sdw_res;
		pdevinfo[index].data = &sdw_pdata[index];
		pdevinfo[index].size_data = sizeof(struct acp_sdw_pdata);
		pdevinfo[index].fwnode = acpi_fwnode_handle(adev);
		ctx->pdev[index] = platform_device_register_full(&pdevinfo[index]);
		if (IS_ERR(ctx->pdev[index]))
			goto err;
	}
	kfree(pdevinfo);
	kfree(sdw_pdata);
	return ctx;
err:
	while (index--) {
		if (!(link_mask & BIT(index)))
			continue;

		platform_device_unregister(ctx->pdev[index]);
	}

	kfree(pdevinfo);
	kfree(sdw_pdata);
	kfree(ctx->pdev);
	kfree(ctx);
	return NULL;
}

static int sdw_amd_startup(struct sdw_amd_ctx *ctx)
{
	struct amd_sdw_manager *amd_manager;
	int i, ret;

	/* Startup SDW Manager devices */
	for (i = 0; i < ctx->count; i++) {
		if (!(ctx->link_mask & BIT(i)))
			continue;
		amd_manager = dev_get_drvdata(&ctx->pdev[i]->dev);
		if (!amd_manager) {
			dev_err(&ctx->pdev[i]->dev, "SoundWire manager not probed\n");
			return -ENODEV;
		}
		ret = amd_sdw_manager_start(amd_manager);
		if (ret)
			return ret;
	}

	return 0;
}

int sdw_amd_probe(struct sdw_amd_res *res, struct sdw_amd_ctx **sdw_ctx)
{
	struct sdw_amd_ctx *ctx;
	int ret;

	ctx = sdw_amd_probe_controller(res);
	if (!ctx)
		return -ENODEV;

	WRITE_ONCE(*sdw_ctx, ctx);
	ret = sdw_amd_startup(ctx);
	if (ret) {
		disable_irq(res->irq);
		WRITE_ONCE(*sdw_ctx, NULL);
		enable_irq(res->irq);
		sdw_amd_exit(ctx);
		return ret;
	}
	return 0;
}
EXPORT_SYMBOL_NS(sdw_amd_probe, "SOUNDWIRE_AMD_INIT");

void sdw_amd_exit(struct sdw_amd_ctx *ctx)
{
	sdw_amd_cleanup(ctx);
	kfree(ctx->peripherals);
	kfree(ctx);
}
EXPORT_SYMBOL_NS(sdw_amd_exit, "SOUNDWIRE_AMD_INIT");

int sdw_amd_get_slave_info(struct sdw_amd_ctx *ctx)
{
	struct amd_sdw_manager *amd_manager;
	struct sdw_bus *bus;
	struct sdw_slave *slave;
	struct list_head *node;
	int index;
	int i = 0;
	int num_slaves = 0;

	for (index = 0; index < ctx->count; index++) {
		if (!(ctx->link_mask & BIT(index)))
			continue;
		amd_manager = dev_get_drvdata(&ctx->pdev[index]->dev);
		if (!amd_manager)
			return -ENODEV;
		bus = &amd_manager->bus;
		/* Calculate number of slaves */
		list_for_each(node, &bus->slaves)
			num_slaves++;
	}

	ctx->peripherals = kmalloc_flex(*ctx->peripherals, array, num_slaves);
	if (!ctx->peripherals)
		return -ENOMEM;
	ctx->peripherals->num_peripherals = num_slaves;
	for (index = 0; index < ctx->count; index++) {
		if (!(ctx->link_mask & BIT(index)))
			continue;
		amd_manager = dev_get_drvdata(&ctx->pdev[index]->dev);
		if (amd_manager) {
			bus = &amd_manager->bus;
			list_for_each_entry(slave, &bus->slaves, node) {
				ctx->peripherals->array[i] = slave;
				i++;
			}
		}
	}
	return 0;
}
EXPORT_SYMBOL_NS(sdw_amd_get_slave_info, "SOUNDWIRE_AMD_INIT");

MODULE_AUTHOR("Vijendar.Mukunda@amd.com");
MODULE_DESCRIPTION("AMD SoundWire Init Library");
MODULE_LICENSE("Dual BSD/GPL");
