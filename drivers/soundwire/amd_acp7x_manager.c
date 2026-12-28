// SPDX-License-Identifier: (GPL-2.0 OR BSD-3-Clause)
/*
 * SoundWire AMD ACP7x (ACP7B/7E/7F) Manager hardware ops
 *
 * Copyright 2026 Advanced Micro Devices, Inc.
 */

#include <linux/completion.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/soundwire/sdw.h>
#include <linux/soundwire/sdw_registers.h>
#include <linux/pm_runtime.h>
#include <linux/wait.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include "bus.h"
#include "amd_init.h"
#include "amd_manager.h"

#define to_amd_sdw(b)	container_of(b, struct amd_sdw_manager, bus)

static u32 acp7x_sdw_manager_reg_mask_array[AMD_ACP7X_SDW_MAX_MANAGER_COUNT] = {
	ACP7X_SDW0_EXT_INTR_MASK,
	ACP7X_SDW1_EXT_INTR_MASK,
	ACP7X_SDW2_EXT_INTR_MASK,
	ACP7X_SDW3_EXT_INTR_MASK,
};

static struct sdw_manager_acp7x_dp_reg acp7x_sdw_dp_reg[] = {
	{ACP7X_SW_TX_DP0_FRAME_FORMAT, ACP7X_SW_TX_DP0_0_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP0_0_HCTRL_BANK0, ACP7X_SW_TX_DP0_0_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP0_0_LANE_CTRL_BANK0, ACP7X_SW_TX_DP0_0_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP0_0_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP0_FRAME_FORMAT, ACP7X_SW_TX_DP0_1_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP0_1_HCTRL_BANK0, ACP7X_SW_TX_DP0_1_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP0_1_LANE_CTRL_BANK0, ACP7X_SW_TX_DP0_1_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP0_1_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP0_FRAME_FORMAT, ACP7X_SW_TX_DP0_2_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP0_2_HCTRL_BANK0, ACP7X_SW_TX_DP0_2_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP0_2_LANE_CTRL_BANK0, ACP7X_SW_TX_DP0_2_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP0_2_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP0_FRAME_FORMAT, ACP7X_SW_TX_DP0_3_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP0_3_HCTRL_BANK0, ACP7X_SW_TX_DP0_3_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP0_3_LANE_CTRL_BANK0, ACP7X_SW_TX_DP0_3_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP0_3_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP1_FRAME_FORMAT, ACP7X_SW_TX_DP1_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP1_HCTRL_BANK0, ACP7X_SW_TX_DP1_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP1_LANE_CTRL_BANK0, ACP7X_SW_TX_DP1_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP1_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP2_FRAME_FORMAT, ACP7X_SW_TX_DP2_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP2_HCTRL_BANK0, ACP7X_SW_TX_DP2_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP2_LANE_CTRL_BANK0, ACP7X_SW_TX_DP2_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP2_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP3_FRAME_FORMAT, ACP7X_SW_TX_DP3_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP3_HCTRL_BANK0, ACP7X_SW_TX_DP3_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP3_LANE_CTRL_BANK0, ACP7X_SW_TX_DP3_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP3_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP4_FRAME_FORMAT, ACP7X_SW_TX_DP4_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP4_HCTRL_BANK0, ACP7X_SW_TX_DP4_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP4_LANE_CTRL_BANK0, ACP7X_SW_TX_DP4_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP4_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP5_FRAME_FORMAT, ACP7X_SW_TX_DP5_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP5_HCTRL_BANK0, ACP7X_SW_TX_DP5_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP5_LANE_CTRL_BANK0, ACP7X_SW_TX_DP5_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP5_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP6_FRAME_FORMAT, ACP7X_SW_TX_DP6_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP6_HCTRL_BANK0, ACP7X_SW_TX_DP6_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP6_LANE_CTRL_BANK0, ACP7X_SW_TX_DP6_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP6_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_TX_DP7_FRAME_FORMAT, ACP7X_SW_TX_DP7_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_TX_DP7_HCTRL_BANK0, ACP7X_SW_TX_DP7_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_TX_DP7_LANE_CTRL_BANK0, ACP7X_SW_TX_DP7_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_TX_DP7_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP0_FRAME_FORMAT, ACP7X_SW_RX_DP0_0_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP0_0_HCTRL_BANK0, ACP7X_SW_RX_DP0_0_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP0_0_LANE_CTRL_BANK0, ACP7X_SW_RX_DP0_0_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP0_0_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP0_FRAME_FORMAT, ACP7X_SW_RX_DP0_1_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP0_1_HCTRL_BANK0, ACP7X_SW_RX_DP0_1_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP0_1_LANE_CTRL_BANK0, ACP7X_SW_RX_DP0_1_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP0_1_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP0_FRAME_FORMAT, ACP7X_SW_RX_DP0_2_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP0_2_HCTRL_BANK0, ACP7X_SW_RX_DP0_2_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP0_2_LANE_CTRL_BANK0, ACP7X_SW_RX_DP0_2_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP0_2_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP0_FRAME_FORMAT, ACP7X_SW_RX_DP0_3_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP0_3_HCTRL_BANK0, ACP7X_SW_RX_DP0_3_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP0_3_LANE_CTRL_BANK0, ACP7X_SW_RX_DP0_3_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP0_3_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP1_FRAME_FORMAT, ACP7X_SW_RX_DP1_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP1_HCTRL_BANK0, ACP7X_SW_RX_DP1_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP1_LANE_CTRL_BANK0, ACP7X_SW_RX_DP1_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP1_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP2_FRAME_FORMAT, ACP7X_SW_RX_DP2_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP2_HCTRL_BANK0, ACP7X_SW_RX_DP2_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP2_LANE_CTRL_BANK0, ACP7X_SW_RX_DP2_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP2_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP3_FRAME_FORMAT, ACP7X_SW_RX_DP3_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP3_HCTRL_BANK0, ACP7X_SW_RX_DP3_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP3_LANE_CTRL_BANK0, ACP7X_SW_RX_DP3_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP3_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP4_FRAME_FORMAT, ACP7X_SW_RX_DP4_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP4_HCTRL_BANK0, ACP7X_SW_RX_DP4_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP4_LANE_CTRL_BANK0, ACP7X_SW_RX_DP4_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP4_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP5_FRAME_FORMAT, ACP7X_SW_RX_DP5_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP5_HCTRL_BANK0, ACP7X_SW_RX_DP5_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP5_LANE_CTRL_BANK0, ACP7X_SW_RX_DP5_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP5_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP6_FRAME_FORMAT, ACP7X_SW_RX_DP6_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP6_HCTRL_BANK0, ACP7X_SW_RX_DP6_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP6_LANE_CTRL_BANK0, ACP7X_SW_RX_DP6_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP6_BLOCK_PKGMODE_GRPCTRL_BANK0},
	{ACP7X_SW_RX_DP7_FRAME_FORMAT, ACP7X_SW_RX_DP7_SAMPLEINTERVAL_BANK0,
	 ACP7X_SW_RX_DP7_HCTRL_BANK0, ACP7X_SW_RX_DP7_HCTRL_OFFSET_BANK0,
	 ACP7X_SW_RX_DP7_LANE_CTRL_BANK0, ACP7X_SW_RX_DP7_CHANNEL_ENABLE_BANK0,
	 ACP7X_SW_RX_DP7_BLOCK_PKGMODE_GRPCTRL_BANK0},
};

static_assert(ARRAY_SIZE(acp7x_sdw_dp_reg) == ACP7X_SDW_MAX_DAI);

/* =========================================================
 * ACP7.x (ACP7B/7E/7F) hardware-specific implementation
 * =========================================================
 */

static int amd_acp7x_sdw_set_clk_sel(struct amd_sdw_manager *amd_manager, u32 freq)
{
	u32 clk_sel;

	if (!freq) {
		dev_err(amd_manager->dev, "Invalid bus clock frequency: %d\n", freq);
		return -EINVAL;
	}
	switch (freq) {
	case 3072000:
	case 6144000:
	case 12288000:
	case 24576000:
		mutex_lock(amd_manager->acp_sdw_lock);
		clk_sel = readl(amd_manager->acp_mmio + ACP_SW_48MHZ_CLK_SEL);
		clk_sel |= BIT(amd_manager->instance);
		writel(clk_sel, amd_manager->acp_mmio + ACP_SW_48MHZ_CLK_SEL);
		mutex_unlock(amd_manager->acp_sdw_lock);
		break;
	default:
		break;
	}
	return 0;
}

static u32 amd_sdw_set_initial_frame_shape(u32 rows, u32 cols)
{
	u32 val = 0;
	int c;
	int r;

	r = sdw_find_row_index(rows);
	c = sdw_find_col_index(cols);
	val = FIELD_PREP(AMD_SDW_MCP_FRAME_SHAPE_ROW_MASK, r);
	val |= FIELD_PREP(AMD_SDW_MCP_FRAME_SHAPE_COL_MASK, c);
	return val;
}

static int amd_acp7x_sdw_clk_init_ctrl(struct amd_sdw_manager *amd_manager)
{
	struct sdw_bus *bus = &amd_manager->bus;
	struct sdw_master_prop *prop = &bus->prop;
	u32 val;
	int divider;
	int ret;

	dev_dbg(amd_manager->dev, "mclk %d max %d row %d col %d frame_rate:%d\n",
		prop->mclk_freq, prop->max_clk_freq, prop->default_row,
		prop->default_col, prop->default_frame_rate);

	if (!prop->default_frame_rate || !prop->default_row) {
		dev_err(amd_manager->dev, "Default frame_rate %d or row %d is invalid\n",
			prop->default_frame_rate, prop->default_row);
		return -EINVAL;
	}
	ret = amd_acp7x_sdw_set_clk_sel(amd_manager, prop->max_clk_freq);
	if (ret)
		return ret;
	if (!bus->params.curr_dr_freq) {
		dev_err(amd_manager->dev, "Invalid current bus frequency\n");
		return -EINVAL;
	}
	divider = (prop->mclk_freq / bus->params.curr_dr_freq);
	if (divider == 4)
		divider = 3;
	writel(divider, amd_manager->mmio + ACP7X_SW_CLK_FREQUENCY_CTRL_BANK0);
	writel(divider, amd_manager->mmio + ACP7X_SW_CLK_FREQUENCY_CTRL_BANK1);

	/*
	 * Sync rows_index/cols_index and bus params from the already-selected
	 * default_row/col. For dynamic_frame, these were set by compute_params()
	 * in the frequency switch-case; for static frame, they come from firmware.
	 * Both set_frameshape() and pre_bank_switch() rely on these fields.
	 */
	amd_manager->cols_index = sdw_find_col_index(prop->default_col);
	amd_manager->rows_index = sdw_find_row_index(prop->default_row);
	bus->params.col = prop->default_col;
	bus->params.row = prop->default_row;
	val = amd_sdw_set_initial_frame_shape(prop->default_row, prop->default_col);
	writel(val, amd_manager->mmio + ACP7X_SW_FRAMESIZE_BANK0);
	writel(val, amd_manager->mmio + ACP7X_SW_FRAMESIZE_BANK1);
	return 0;
}

static int amd_acp7x_sdw_send_cmd_get_resp(struct amd_sdw_manager *amd_manager,
					   u32 lower_data, u32 upper_data,
					   u64 *response)
{
	u32 lower_resp, upper_resp;
	u32 sts;
	int ret;

	ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_IMM_CMD_STS, sts,
				 !(sts & AMD_SDW_IMM_CMD_BUSY), ACP_DELAY_US, AMD_SDW_TIMEOUT);
	if (ret) {
		dev_err(amd_manager->dev, "SDW%x previous cmd status clear failed -CMD BUSY\n",
			amd_manager->instance);
		return ret;
	}
	if (sts & AMD_SDW_IMM_RES_VALID) {
		dev_err(amd_manager->dev, "SDW%x manager is in bad state sts:0x%x\n",
			amd_manager->instance, sts);
		writel(AMD_SDW_IMM_RES_VALID, amd_manager->mmio + ACP7X_SW_IMM_CMD_STS);
	}
	if (!readl(amd_manager->mmio + ACP7X_SW_SSP_COUNTER))
		writel(AMD_SDW_SSP_COUNTER_VAL, amd_manager->mmio + ACP7X_SW_SSP_COUNTER);
	writel(upper_data, amd_manager->mmio + ACP7X_SW_IMM_CMD_UPPER_WORD);
	writel(lower_data, amd_manager->mmio + ACP7X_SW_IMM_CMD_LOWER_QWORD);
	ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_IMM_CMD_STS, sts,
				 (sts & AMD_SDW_IMM_RES_VALID), ACP_DELAY_US, AMD_SDW_TIMEOUT);
	if (ret) {
		dev_err(amd_manager->dev, "SDW%x cmd response timeout occurred\n",
			amd_manager->instance);
		return ret;
	}
	upper_resp = readl(amd_manager->mmio + ACP7X_SW_IMM_RESP_UPPER_WORD);
	lower_resp = readl(amd_manager->mmio + ACP7X_SW_IMM_RESP_LOWER_QWORD);
	writel(AMD_SDW_IMM_RES_VALID, amd_manager->mmio + ACP7X_SW_IMM_CMD_STS);
	ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_IMM_CMD_STS, sts,
				 !(sts & AMD_SDW_IMM_RES_VALID), ACP_DELAY_US, AMD_SDW_TIMEOUT);
	if (ret) {
		dev_err(amd_manager->dev, "SDW%x cmd status retry failed\n",
			amd_manager->instance);
		return ret;
	}
	*response = ((u64)upper_resp << 32) | lower_resp;
	return 0;
}

static void amd_acp7x_sdw_read_and_process_ping_status(struct amd_sdw_manager *amd_manager)
{
	u64 response;
	u32 resp_low, resp_high;

	mutex_lock(&amd_manager->bus.msg_lock);
	resp_low = readl(amd_manager->mmio + ACP7X_SW_PING_STATUS_REGISTER_LOW);
	resp_high = readl(amd_manager->mmio + ACP7X_SW_PING_STATUS_REGISTER_HIGH);
	response = (u64)resp_high << 32 | resp_low;
	amd_manager->ping_slave_stat =
		FIELD_GET(AMD_SDW_MCP_SLAVE_STAT_0_3, response) |
		(FIELD_GET(AMD_SDW_MCP_SLAVE_STAT_4_11, response) << 8);
	mutex_unlock(&amd_manager->bus.msg_lock);
	amd_sdw_process_ping_status(response, amd_manager);
}

static u32 amd_acp7x_sdw_read_ping_status(struct sdw_bus *bus)
{
	struct amd_sdw_manager *amd_manager = to_amd_sdw(bus);
	u64 response;
	u32 slave_stat;
	u32 resp_low, resp_high;

	/* Called by sdw_show_ping_status() which holds msg_lock. */
	lockdep_assert_held(&bus->msg_lock);

	resp_low = readl(amd_manager->mmio + ACP7X_SW_PING_STATUS_REGISTER_LOW);
	resp_high = readl(amd_manager->mmio + ACP7X_SW_PING_STATUS_REGISTER_HIGH);
	response = (u64)resp_high << 32 | resp_low;
	slave_stat = FIELD_GET(AMD_SDW_MCP_SLAVE_STAT_0_3, response);
	slave_stat |= FIELD_GET(AMD_SDW_MCP_SLAVE_STAT_4_11, response) << 8;
	dev_dbg(amd_manager->dev, "slave_stat:0x%x\n", slave_stat);
	return slave_stat;
}

static int amd_acp7x_init_sdw_manager(struct amd_sdw_manager *amd_manager)
{
	u32 val;
	int ret;

	writel(AMD_SDW_ENABLE, amd_manager->mmio + ACP7X_SW_EN);
	ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_EN_STATUS, val, val, ACP_DELAY_US,
				 AMD_SDW_TIMEOUT);
	if (ret)
		return ret;
	writel(AMD_SDW_BUS_RESET_REQ, amd_manager->mmio + ACP7X_SW_BUS_RESET_CTRL);
	ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_BUS_RESET_CTRL, val,
				 (val & AMD_SDW_BUS_RESET_DONE), ACP_DELAY_US, AMD_SDW_TIMEOUT);
	if (ret)
		return ret;
	writel(AMD_SDW_BUS_RESET_CLEAR_REQ, amd_manager->mmio + ACP7X_SW_BUS_RESET_CTRL);
	ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_BUS_RESET_CTRL, val, !val,
				 ACP_DELAY_US, AMD_SDW_TIMEOUT);
	if (ret) {
		dev_err(amd_manager->dev, "Failed to reset SoundWire manager instance%d\n",
			amd_manager->instance);
		return ret;
	}
	writel(AMD_SDW_DISABLE, amd_manager->mmio + ACP7X_SW_EN);
	return readl_poll_timeout(amd_manager->mmio + ACP7X_SW_EN_STATUS, val, !val,
				  ACP_DELAY_US, AMD_SDW_TIMEOUT);
}

static int amd_acp7x_enable_sdw_manager(struct amd_sdw_manager *amd_manager)
{
	u32 val;

	writel(AMD_SDW_ENABLE, amd_manager->mmio + ACP7X_SW_EN);
	return readl_poll_timeout(amd_manager->mmio + ACP7X_SW_EN_STATUS, val, val, ACP_DELAY_US,
				  AMD_SDW_TIMEOUT);
}

static int amd_acp7x_disable_sdw_manager(struct amd_sdw_manager *amd_manager)
{
	u32 val;

	writel(AMD_SDW_DISABLE, amd_manager->mmio + ACP7X_SW_EN);
	return readl_poll_timeout(amd_manager->mmio + ACP7X_SW_EN_STATUS, val, !val, ACP_DELAY_US,
				  AMD_SDW_TIMEOUT);
}

static void amd_acp7x_enable_sdw_interrupts(struct amd_sdw_manager *amd_manager)
{
	u32 val, acp_ext_intr_cntl, sdw_intr_cntl;

	WRITE_ONCE(amd_manager->interrupt_enabled, true);
	mutex_lock(amd_manager->acp_sdw_lock);
	val = acp7x_sdw_manager_reg_mask_array[amd_manager->instance];
	acp_ext_intr_cntl = readl(amd_manager->acp_mmio + ACP7X_EXTERNAL_INTR_CNTL);
	acp_ext_intr_cntl |= val;
	writel(acp_ext_intr_cntl, amd_manager->acp_mmio + ACP7X_EXTERNAL_INTR_CNTL);
	mutex_unlock(amd_manager->acp_sdw_lock);

	/* This interrupt control register is private to this manager instance. */
	sdw_intr_cntl = readl(amd_manager->acp_mmio +
			      ACP7X_EXTERNAL_SW_INTR_CNTL + (amd_manager->instance * 4));
	sdw_intr_cntl |= BIT(16);
	writel(sdw_intr_cntl, amd_manager->acp_mmio +
	       ACP7X_EXTERNAL_SW_INTR_CNTL + (amd_manager->instance * 4));
	writel(AMD_SDW_IRQ_MASK_0TO7, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_0TO7);
	writel(AMD_SDW_IRQ_MASK_8TO11, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11);
	writel(AMD_SDW_IRQ_ERROR_MASK, amd_manager->mmio + ACP7X_SW_ERROR_INTR_MASK);
}

static void amd_acp7x_disable_sdw_interrupts(struct amd_sdw_manager *amd_manager)
{
	u32 val, acp_ext_intr_cntl, sdw_intr_cntl;

	/*
	 * Clear the flag before updating hardware masks so that any IRQ
	 * that fires during the mask-register writes sees the flag as false
	 * and does not queue new work.
	 */
	WRITE_ONCE(amd_manager->interrupt_enabled, false);

	mutex_lock(amd_manager->acp_sdw_lock);
	val = acp7x_sdw_manager_reg_mask_array[amd_manager->instance];
	acp_ext_intr_cntl = readl(amd_manager->acp_mmio + ACP7X_EXTERNAL_INTR_CNTL);
	acp_ext_intr_cntl &= ~val;
	writel(acp_ext_intr_cntl, amd_manager->acp_mmio + ACP7X_EXTERNAL_INTR_CNTL);
	mutex_unlock(amd_manager->acp_sdw_lock);

	/* This interrupt control register is private to this manager instance. */
	sdw_intr_cntl = readl(amd_manager->acp_mmio +
			      ACP7X_EXTERNAL_SW_INTR_CNTL + (amd_manager->instance * 4));
	sdw_intr_cntl &= ~BIT(16);
	writel(sdw_intr_cntl, amd_manager->acp_mmio +
	       ACP7X_EXTERNAL_SW_INTR_CNTL + (amd_manager->instance * 4));
	writel(0x00, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_0TO7);
	writel(0x00, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11);
	writel(0x00, amd_manager->mmio + ACP7X_SW_ERROR_INTR_MASK);
}

static void amd_acp7x_sdw_set_frameshape(struct amd_sdw_manager *amd_manager)
{
	u32 frame_size;

	frame_size = (amd_manager->rows_index << 3) | amd_manager->cols_index;
	writel(frame_size, amd_manager->mmio + ACP7X_SW_FRAMESIZE_BANK0);
	writel(frame_size, amd_manager->mmio + ACP7X_SW_FRAMESIZE_BANK1);
}

static void amd_acp7x_sdw_wake_enable(struct amd_sdw_manager *amd_manager, bool enable)
{
	u32 wake_ctrl;

	wake_ctrl = readl(amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11);
	if (enable)
		wake_ctrl |= AMD_SDW_WAKE_INTR_MASK;
	else
		wake_ctrl &= ~AMD_SDW_WAKE_INTR_MASK;
	writel(wake_ctrl, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11);
}

static int amd_acp7x_sdw_host_wake_enable(struct amd_sdw_manager *amd_manager, bool enable)
{
	u32 intr_cntl1;
	u32 sdw_host_wake_irq_mask;

	if (!amd_manager->wake_en_mask)
		return 0;
	switch (amd_manager->instance) {
	case ACP_SDW0:
		sdw_host_wake_irq_mask = ACP7X_SDW0_HOST_WAKE_INTR_MASK;
		break;
	case ACP_SDW1:
		sdw_host_wake_irq_mask = ACP7X_SDW1_HOST_WAKE_INTR_MASK;
		break;
	case ACP_SDW2:
		sdw_host_wake_irq_mask = ACP7X_SDW2_HOST_WAKE_INTR_MASK;
		break;
	case ACP_SDW3:
		sdw_host_wake_irq_mask = ACP7X_SDW3_HOST_WAKE_INTR_MASK;
		break;
	default:
		return -EINVAL;
	}
	mutex_lock(amd_manager->acp_sdw_lock);
	intr_cntl1 = readl(amd_manager->acp_mmio + ACP7X_EXTERNAL_INTR_CNTL1);
	if (enable)
		intr_cntl1 |= sdw_host_wake_irq_mask;
	else
		intr_cntl1 &= ~sdw_host_wake_irq_mask;
	writel(intr_cntl1, amd_manager->acp_mmio + ACP7X_EXTERNAL_INTR_CNTL1);
	mutex_unlock(amd_manager->acp_sdw_lock);
	return 0;
}

static int amd_acp7x_sdw_set_device_state(struct amd_sdw_manager *amd_manager,
					  u32 target_device_state)
{
	u32 sdw_dev_state;

	mutex_lock(amd_manager->acp_sdw_lock);
	sdw_dev_state = readl(amd_manager->acp_mmio + AMD_SDW_DEVICE_STATE);
	dev_dbg(amd_manager->dev, "AMD_SDW_DEVICE_STATE:0x%x\n", sdw_dev_state);
	switch (amd_manager->instance) {
	case ACP_SDW0:
		u32p_replace_bits(&sdw_dev_state, target_device_state,
				  ACP7X_SDW0_DEVICE_STATE_MASK);
		break;
	case ACP_SDW1:
		u32p_replace_bits(&sdw_dev_state, target_device_state,
				  ACP7X_SDW1_DEVICE_STATE_MASK);
		break;
	case ACP_SDW2:
		u32p_replace_bits(&sdw_dev_state, target_device_state,
				  ACP7X_SDW2_DEVICE_STATE_MASK);
		break;
	case ACP_SDW3:
		u32p_replace_bits(&sdw_dev_state, target_device_state,
				  ACP7X_SDW3_DEVICE_STATE_MASK);
		break;
	default:
		mutex_unlock(amd_manager->acp_sdw_lock);
		return -EINVAL;
	}
	writel(sdw_dev_state, amd_manager->acp_mmio + AMD_SDW_DEVICE_STATE);
	mutex_unlock(amd_manager->acp_sdw_lock);
	return 0;
}

void amd_acp7x_sdw_update_slave_status_work(struct amd_sdw_manager *amd_manager)
{
	int retry_count = 0;

	if (amd_manager->status[0] == SDW_SLAVE_ATTACHED) {
		writel(0, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_0TO7);
		writel(0, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11);
	}

update_status:
	sdw_handle_slave_status(&amd_manager->bus, amd_manager->status);
	/*
	 * During the peripheral enumeration sequence, the SoundWire manager interrupts
	 * are masked. Once the device number programming is done for all peripherals,
	 * interrupts will be unmasked. Read the peripheral device status from ping command
	 * and process the response. This sequence will ensure all peripheral devices enumerated
	 * and initialized properly.
	 */
	if (amd_manager->status[0] == SDW_SLAVE_ATTACHED) {
		if (retry_count++ < SDW_MAX_DEVICES) {
			writel(AMD_SDW_IRQ_MASK_0TO7, amd_manager->mmio +
			       ACP7X_SW_STATE_CHANGE_STATUS_MASK_0TO7);
			writel(AMD_SDW_IRQ_MASK_8TO11, amd_manager->mmio +
			       ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11);
			acp_sdw_read_and_process_ping_status(amd_manager);
			goto update_status;
		} else {
			dev_err_ratelimited(amd_manager->dev,
					    "Device0 detected after %d iterations\n",
					    retry_count);
		}
	}
}

static void amd_acp7x_sdw_process_wake_event(struct amd_sdw_manager *amd_manager)
{
	unsigned long flags;
	u32 wake_en, wake_en_mask;

	pm_request_resume(amd_manager->dev);
	switch (amd_manager->instance) {
	case ACP_SDW0:
		wake_en_mask = BIT(ACP_SDW0);
		break;
	case ACP_SDW1:
		wake_en_mask = BIT(ACP_SDW1);
		break;
	case ACP_SDW2:
		wake_en_mask = BIT(ACP_SDW2);
		break;
	case ACP_SDW3:
		wake_en_mask = BIT(ACP_SDW3);
		break;
	default:
		return;
	}
	spin_lock_irqsave(amd_manager->acp_wake_lock, flags);
	wake_en = readl(amd_manager->acp_mmio + ACP7X_SW_WAKE_EN);
	wake_en &= ~wake_en_mask;
	writel(wake_en, amd_manager->acp_mmio + ACP7X_SW_WAKE_EN);
	spin_unlock_irqrestore(amd_manager->acp_wake_lock, flags);
}

void amd_acp7x_sdw_irq_thread(struct amd_sdw_manager *amd_manager)
{
	u32 status_change_8to11;
	u32 status_change_0to7;

	if (!READ_ONCE(amd_manager->interrupt_enabled))
		return;

	status_change_8to11 = readl(amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_8TO11);
	status_change_0to7 = readl(amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_0TO7);
	if (!status_change_0to7 && !status_change_8to11)
		return;

	/*
	 * Clear both hardware status registers immediately after reading,
	 * before any processing.  New events that arrive during processing
	 * are captured in the next IRQ cycle rather than being missed in
	 * the read-to-clear window.  All subsequent logic works entirely
	 * from the local copies.
	 * All bits in both STATUS_8TO11 and STATUS_0TO7 are write-zero-to-clear
	 * (W0C) per the hardware register specification.
	 */
	writel(0x00, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_8TO11);
	writel(0x00, amd_manager->mmio + ACP7X_SW_STATE_CHANGE_STATUS_0TO7);

	if (status_change_8to11 & AMD_SDW_WAKE_STAT_MASK) {
		amd_acp7x_sdw_process_wake_event(amd_manager);
		/*
		 * Strip the wake bit from the local copy and continue to
		 * process any device-state-change in STATUS_0TO7 that arrived
		 * simultaneously (e.g. slave attaching during POWER_OFF_MODE
		 * resume while the slave's SDCA interrupt keeps wake asserted).
		 */
		status_change_8to11 &= ~AMD_SDW_WAKE_STAT_MASK;
		if (!status_change_8to11 && !status_change_0to7)
			return;
	}
	/*
	 * PREQ requires the SoundWire bus clock to be running and cannot
	 * be asserted while the manager is in POWER_OFF_MODE D3.  When WAKE
	 * and PREQ arrive simultaneously the manager is in clock-stop mode
	 * (D0 with bus clock stopped), where hardware registers are
	 * accessible and reading PING status is valid.
	 */
	if (status_change_8to11 & AMD_SDW_PREQ_INTR_STAT)
		amd_acp7x_sdw_read_and_process_ping_status(amd_manager);
	else if (status_change_0to7 || (status_change_8to11 & AMD_SDW_8TO11_DEV_STATUS))
		amd_sdw_update_slave_status(status_change_0to7, status_change_8to11, amd_manager);
	if ((status_change_8to11 & AMD_SDW_PREQ_INTR_STAT) ||
	    (status_change_8to11 & AMD_SDW_8TO11_DEV_STATUS) || status_change_0to7)
		schedule_work(&amd_manager->amd_sdw_work);
}

static int amd_acp7x_sdw_clock_stop_exit(struct amd_sdw_manager *amd_manager)
{
	u32 val;
	int ret;

	if (amd_manager->clk_stopped) {
		val = readl(amd_manager->mmio + ACP7X_SW_CLK_RESUME_CTRL);
		val |= AMD_SDW_CLK_RESUME_REQ;
		writel(val, amd_manager->mmio + ACP7X_SW_CLK_RESUME_CTRL);
		ret = readl_poll_timeout(amd_manager->mmio + ACP7X_SW_CLK_RESUME_CTRL, val,
					 (val & AMD_SDW_CLK_RESUME_DONE), ACP_DELAY_US,
					 AMD_SDW_TIMEOUT);
		if (ret) {
			dev_err(amd_manager->dev, "SDW%d clock stop exit failed: %d\n",
				amd_manager->instance, ret);
			return ret;
		}

		writel(0, amd_manager->mmio + ACP7X_SW_CLK_RESUME_CTRL);
		ret = sdw_bus_exit_clk_stop(&amd_manager->bus);
		if (ret < 0) {
			dev_err(amd_manager->dev, "bus failed to exit clock stop %d\n", ret);
			return ret;
		}
		amd_manager->clk_stopped = false;
	}
	return 0;
}

static int amd_acp7x_sdw_suspend(struct amd_sdw_manager *amd_manager)
{
	struct sdw_bus *bus = &amd_manager->bus;
	int ret;

	if (bus->prop.hw_disabled) {
		dev_dbg(bus->dev, "SoundWire manager %d is disabled, ignoring\n", bus->link_id);
		return 0;
	}
	if (amd_manager->power_mode_mask & AMD_SDW_CLK_STOP_MODE) {
		acp_disable_sdw_interrupts(amd_manager);
		cancel_work_sync(&amd_manager->amd_sdw_irq_thread);
		cancel_work_sync(&amd_manager->amd_sdw_work);
		acp_sdw_wake_enable(amd_manager, false);
		ret = amd_sdw_host_wake_enable_by_rev(amd_manager, false);
		if (ret)
			return ret;
		ret = amd_sdw_clock_stop(amd_manager);
		if (ret)
			return ret;
		amd_acp7x_sdw_pads_oe_ctrl(amd_manager, false);
		acp_enable_sdw_interrupts(amd_manager);
	} else if (amd_manager->power_mode_mask & AMD_SDW_POWER_OFF_MODE) {
		acp_disable_sdw_interrupts(amd_manager);
		cancel_work_sync(&amd_manager->amd_sdw_irq_thread);
		cancel_work_sync(&amd_manager->amd_sdw_work);
		acp_sdw_wake_enable(amd_manager, false);
		ret = amd_sdw_host_wake_enable_by_rev(amd_manager, false);
		if (ret)
			return ret;
		ret = amd_sdw_clock_stop(amd_manager);
		if (ret)
			return ret;
		ret = acp_disable_sdw_manager(amd_manager);
		if (ret)
			return ret;
		amd_acp7x_sdw_pads_clear_all(amd_manager);
		amd_manager->pad_fully_torn_down = true;
	}
	return acp_sdw_set_device_state(amd_manager, AMD_SDW_DEVICE_STATE_D3);
}

static int amd_acp7x_sdw_suspend_runtime(struct amd_sdw_manager *amd_manager)
{
	struct sdw_bus *bus = &amd_manager->bus;
	int ret;

	if (bus->prop.hw_disabled) {
		dev_dbg(bus->dev, "SoundWire manager %d is disabled, ignoring\n", bus->link_id);
		return 0;
	}
	if (amd_manager->power_mode_mask & AMD_SDW_CLK_STOP_MODE) {
		acp_disable_sdw_interrupts(amd_manager);
		cancel_work_sync(&amd_manager->amd_sdw_irq_thread);
		cancel_work_sync(&amd_manager->amd_sdw_work);
		ret = amd_sdw_host_wake_enable_by_rev(amd_manager, true);
		if (ret)
			return ret;
		ret = amd_sdw_clock_stop(amd_manager);
		if (ret)
			return ret;
		amd_acp7x_sdw_pads_oe_ctrl(amd_manager, false);
		acp_enable_sdw_interrupts(amd_manager);
		acp_sdw_wake_enable(amd_manager, true);
	} else if (amd_manager->power_mode_mask & AMD_SDW_POWER_OFF_MODE) {
		acp_disable_sdw_interrupts(amd_manager);
		cancel_work_sync(&amd_manager->amd_sdw_irq_thread);
		cancel_work_sync(&amd_manager->amd_sdw_work);
		acp_sdw_wake_enable(amd_manager, true);
		ret = amd_sdw_host_wake_enable_by_rev(amd_manager, true);
		if (ret)
			return ret;
		ret = amd_sdw_clock_stop(amd_manager);
		if (ret)
			return ret;
		ret = acp_disable_sdw_manager(amd_manager);
		if (ret)
			return ret;
		amd_acp7x_sdw_pads_disable(amd_manager);
	}
	ret = acp_sdw_set_device_state(amd_manager, AMD_SDW_DEVICE_STATE_D3);
	if (ret)
		return ret;
	if (amd_manager->wake_en_mask) {
		u32 val = readl(amd_manager->acp_mmio + ACP_PME_EN);

		if (!val) {
			writel(1, amd_manager->acp_mmio + ACP_PME_EN);
			dev_dbg(amd_manager->dev, "ACP_PME_EN enabled\n");
		}
	}
	return 0;
}

static int amd_acp7x_sdw_resume_runtime(struct amd_sdw_manager *amd_manager)
{
	struct sdw_bus *bus = &amd_manager->bus;
	unsigned long flags;
	u32 wake_en;
	int ret;

	if (bus->prop.hw_disabled) {
		dev_dbg(bus->dev, "SoundWire manager %d is disabled, ignoring\n", bus->link_id);
		return 0;
	}
	if (amd_manager->power_mode_mask & AMD_SDW_CLK_STOP_MODE) {
		ret = amd_sdw_host_wake_enable_by_rev(amd_manager, false);
		if (ret)
			return ret;
		amd_acp7x_sdw_pads_oe_ctrl(amd_manager, true);
		ret = acp_sdw_clock_stop_exit(amd_manager);
		if (ret)
			return ret;
	} else if (amd_manager->power_mode_mask & AMD_SDW_POWER_OFF_MODE) {
		spin_lock_irqsave(amd_manager->acp_wake_lock, flags);
		wake_en = readl(amd_manager->acp_mmio + ACP7X_SW_WAKE_EN);
		wake_en &= ~BIT(amd_manager->instance);
		writel(wake_en, amd_manager->acp_mmio + ACP7X_SW_WAKE_EN);
		spin_unlock_irqrestore(amd_manager->acp_wake_lock, flags);
		ret = amd_sdw_host_wake_enable_by_rev(amd_manager, false);
		if (ret)
			return ret;
		if (amd_manager->pad_fully_torn_down) {
			ret = amd_acp7x_sdw_pads_enable(amd_manager);
			if (ret)
				return ret;
			amd_manager->pad_fully_torn_down = false;
		} else {
			amd_acp7x_sdw_pads_oe_ctrl(amd_manager, true);
		}
		sdw_clear_slave_status(bus, SDW_UNATTACH_REQUEST_MASTER_RESET);
		ret = acp_sdw_clk_init_ctrl(amd_manager);
		if (ret)
			return ret;
		ret = acp_init_sdw_manager(amd_manager);
		if (ret)
			return ret;
		acp_enable_sdw_interrupts(amd_manager);
		ret = acp_enable_sdw_manager(amd_manager);
		if (ret)
			return ret;
		acp_sdw_set_frameshape(amd_manager);
	}
	return acp_sdw_set_device_state(amd_manager, AMD_SDW_DEVICE_STATE_D0);
}

static int amd_acp7x_sdw_bus_conf(struct sdw_bus *bus, struct sdw_bus_params *params)
{
	struct sdw_master_prop *prop = &bus->prop;
	struct amd_sdw_manager *amd_manager = to_amd_sdw(bus);
	int clkctrl_reg;
	int divider;

	if (!params->curr_dr_freq) {
		dev_err(amd_manager->dev, "NULL curr_dr_freq\n");
		return -EINVAL;
	}
	divider = (prop->mclk_freq / params->curr_dr_freq);
	if (divider == 4)
		divider = 3;
	if (params->next_bank)
		clkctrl_reg = ACP7X_SW_CLK_FREQUENCY_CTRL_BANK1;
	else
		clkctrl_reg = ACP7X_SW_CLK_FREQUENCY_CTRL_BANK0;
	writel(divider, amd_manager->mmio + clkctrl_reg);
	return 0;
}

static int amd_acp7x_sdw_port_params(struct sdw_bus *bus, struct sdw_port_params *p_params,
				     unsigned int bank)
{
	struct amd_sdw_manager *amd_manager = to_amd_sdw(bus);
	u32 frame_fmt_reg, dpn_frame_fmt;

	if (p_params->num >= ACP7X_SDW_MAX_DAI) {
		dev_err(amd_manager->dev, "port_num %d out of range\n", p_params->num);
		return -EINVAL;
	}
	frame_fmt_reg = acp7x_sdw_dp_reg[p_params->num].frame_fmt_reg;
	dpn_frame_fmt = readl(amd_manager->mmio + frame_fmt_reg);
	u32p_replace_bits(&dpn_frame_fmt, p_params->flow_mode, AMD_DPN_FRAME_FMT_PFM);
	u32p_replace_bits(&dpn_frame_fmt, p_params->data_mode, AMD_DPN_FRAME_FMT_PDM);
	u32p_replace_bits(&dpn_frame_fmt, p_params->bps - 1, AMD_DPN_FRAME_FMT_WORD_LEN);
	writel(dpn_frame_fmt, amd_manager->mmio + frame_fmt_reg);
	return 0;
}

static int amd_acp7x_sdw_transport_params(struct sdw_bus *bus,
					  struct sdw_transport_params *params,
					  enum sdw_reg_bank bank)
{
	struct amd_sdw_manager *amd_manager = to_amd_sdw(bus);
	u32 dpn_frame_fmt;
	u32 dpn_config;
	u32 dpn_sampleinterval;
	u32 dpn_hctrl;
	u32 dpn_offsetctrl;
	u32 dpn_lanectrl;
	u32 frame_fmt_reg, sample_int_reg, hctrl_dp_reg;
	u32 offset_reg, lane_ctrl_reg, block_config_reg;
	u32 val;
	u32 reg_offset;

	if (params->port_num >= ACP7X_SDW_MAX_DAI) {
		dev_err(amd_manager->dev, "port_num %d out of range\n", params->port_num);
		return -EINVAL;
	}
	frame_fmt_reg = acp7x_sdw_dp_reg[params->port_num].frame_fmt_reg;
	reg_offset = bank ? ACP7X_SDW_BANK_REG_OFFSET : 0;
	sample_int_reg = acp7x_sdw_dp_reg[params->port_num].sample_int_reg + reg_offset;
	hctrl_dp_reg = acp7x_sdw_dp_reg[params->port_num].hctrl_dp_reg + reg_offset;
	offset_reg = acp7x_sdw_dp_reg[params->port_num].offset_reg + reg_offset;
	lane_ctrl_reg = acp7x_sdw_dp_reg[params->port_num].lane_ctrl_reg + reg_offset;
	block_config_reg = acp7x_sdw_dp_reg[params->port_num].config_reg + reg_offset;

	val = readl(amd_manager->mmio + ACP7X_SW_SSP_COUNTER);
	if (!val) {
		writel(AMD_SDW_SSP_COUNTER_VAL, amd_manager->mmio + ACP7X_SW_SSP_COUNTER);
		val = readl(amd_manager->mmio + ACP7X_SW_SSP_COUNTER);
	}
	dpn_frame_fmt = readl(amd_manager->mmio + frame_fmt_reg);
	u32p_replace_bits(&dpn_frame_fmt, 0, ACP7X_DPN_FRAME_FMT_INVERTED);
	u32p_replace_bits(&dpn_frame_fmt, SDW_STREAM_PCM, AMD_DPN_FRAME_FMT_PCM_OR_PDM);
	writel(dpn_frame_fmt, amd_manager->mmio + frame_fmt_reg);

	dpn_config = readl(amd_manager->mmio + block_config_reg);
	u32p_replace_bits(&dpn_config, params->blk_pkg_mode, ACP7X_DPN_FRAME_FMT_BLK_PKG_MODE);
	u32p_replace_bits(&dpn_config, params->blk_grp_ctrl, ACP7X_DPN_FRAME_FMT_BLK_GRP_CTRL);
	writel(dpn_config, amd_manager->mmio + block_config_reg);

	dpn_sampleinterval = params->sample_interval - 1;
	writel(dpn_sampleinterval, amd_manager->mmio + sample_int_reg);

	dpn_hctrl = FIELD_PREP(AMD_DPN_HCTRL_HSTOP, params->hstop);
	dpn_hctrl |= FIELD_PREP(AMD_DPN_HCTRL_HSTART, params->hstart);
	writel(dpn_hctrl, amd_manager->mmio + hctrl_dp_reg);

	dpn_offsetctrl = FIELD_PREP(AMD_DPN_OFFSET_CTRL_1, params->offset1);
	dpn_offsetctrl |= FIELD_PREP(AMD_DPN_OFFSET_CTRL_2, params->offset2);
	writel(dpn_offsetctrl, amd_manager->mmio + offset_reg);

	dpn_lanectrl = readl(amd_manager->mmio + lane_ctrl_reg);
	u32p_replace_bits(&dpn_lanectrl, params->lane_ctrl, ACP7X_DPN_LCTRL);
	writel(dpn_lanectrl, amd_manager->mmio + lane_ctrl_reg);
	return 0;
}

static int amd_acp7x_sdw_port_enable(struct sdw_bus *bus,
				     struct sdw_enable_ch *enable_ch,
				     unsigned int bank)
{
	struct amd_sdw_manager *amd_manager = to_amd_sdw(bus);
	u32 dpn_ch_enable;
	u32 ch_en_reg;
	u32 reg_offset;

	if (enable_ch->port_num >= ACP7X_SDW_MAX_DAI) {
		dev_err(amd_manager->dev, "port_num %d out of range\n", enable_ch->port_num);
		return -EINVAL;
	}
	reg_offset = bank ? ACP7X_SDW_BANK_REG_OFFSET : 0;
	ch_en_reg = acp7x_sdw_dp_reg[enable_ch->port_num].ch_en_reg + reg_offset;
	dpn_ch_enable = readl(amd_manager->mmio + ch_en_reg);
	u32p_replace_bits(&dpn_ch_enable, enable_ch->ch_mask, ACP7X_DPN_CH_EN_CHMASK);
	if (enable_ch->enable)
		writel(dpn_ch_enable, amd_manager->mmio + ch_en_reg);
	else
		writel(0, amd_manager->mmio + ch_en_reg);
	return 0;
}

static int amd_acp7x_sdw_pre_bank_switch(struct sdw_bus *bus)
{
	struct amd_sdw_manager *amd_manager = to_amd_sdw(bus);
	u32 frame_size;
	u32 rows_index, cols_index;

	rows_index = sdw_find_row_index(bus->params.row);
	cols_index = sdw_find_col_index(bus->params.col);
	frame_size = (rows_index << 3) | cols_index;
	if (amd_manager->bus.params.next_bank)
		writel(frame_size, amd_manager->mmio + ACP7X_SW_FRAMESIZE_BANK1);
	else
		writel(frame_size, amd_manager->mmio + ACP7X_SW_FRAMESIZE_BANK0);
	return 0;
}

static int amd_acp7x_sdw_post_bank_switch(struct sdw_bus *bus)
{
	u32 frame_size, frame_rate;
	u32 us_delay;

	frame_size = bus->params.row * bus->params.col;
	if (!frame_size || !bus->params.curr_dr_freq)
		return 0;

	frame_rate = bus->params.curr_dr_freq / frame_size;
	if (!frame_rate)
		return 0;

	/* Wait for one frame period after switching banks. */
	us_delay = 1000000 / frame_rate;
	udelay(us_delay);
	return 0;
}

/*
 * Reuses grouping, lane-selection, and transport helpers exported by
 * the generic bandwidth allocator (see bus.h) for ACP7x bus params.
 */

/**
 * amd_acp7x_sdw_compute_bus_params() - Compute bus parameters for AMD ACP7x
 *
 * @bus: SDW Bus instance
 */
static int amd_acp7x_sdw_compute_bus_params(struct sdw_bus *bus,
					    struct sdw_stream_runtime *stream)
{
	struct sdw_master_prop *mstr_prop = &bus->prop;
	struct sdw_slave_prop *slave_prop;
	struct sdw_port_runtime *m_p_rt;
	struct sdw_port_runtime *s_p_rt;
	struct sdw_master_runtime *m_rt;
	struct sdw_slave_runtime *s_rt;
	unsigned int curr_dr_freq = 0;
	unsigned int old_default_row, old_default_col;
	unsigned int default_row = 0, default_col = 0;
	int i, l, clk_values, ret;
	bool is_gear = false;
	int m_lane = 0;
	u32 *clk_buf;

	if (mstr_prop->num_clk_gears) {
		clk_values = mstr_prop->num_clk_gears;
		clk_buf = mstr_prop->clk_gears;
		is_gear = true;
	} else if (mstr_prop->num_clk_freq) {
		clk_values = mstr_prop->num_clk_freq;
		clk_buf = mstr_prop->clk_freq;
	} else {
		clk_values = 1;
		clk_buf = NULL;
	}
	if (!is_clock_scaling_supported(bus))
		clk_values = 1;

	if (!mstr_prop->default_frame_rate ||
	    (!mstr_prop->dynamic_frame &&
	     (!mstr_prop->default_row || !mstr_prop->default_col)))
		return -EINVAL;
	old_default_row = mstr_prop->default_row;
	old_default_col = mstr_prop->default_col;

	for (i = 0; i < clk_values; i++) {
		if (!clk_buf) {
			curr_dr_freq = bus->params.max_dr_freq;
		} else {
			curr_dr_freq = is_gear ?
				(bus->params.max_dr_freq / clk_buf[i]) :
				clk_buf[i] * SDW_DOUBLE_RATE_FACTOR;
		}

		if (mstr_prop->dynamic_frame) {
			switch (curr_dr_freq) {
			case 24000000:
				default_row = 50;
				default_col = 10;
				break;
			case 12000000:
				default_row = 125;
				default_col = 2;
				break;
			case 24576000:
				default_row = 64;
				default_col = 8;
				break;
			case 12288000:
				default_row = 64;
				default_col = 4;
				break;
			case 6144000:
				default_row = 64;
				default_col = 2;
				break;
			default:
				dev_dbg(bus->dev, "unsupported clock frequency %u, skipping\n",
					curr_dr_freq);
				continue;
			}
		} else {
			/* Static frame row and column are provided as a pair by ACPI. */
			default_row = mstr_prop->default_row;
			default_col = mstr_prop->default_col;
		}
		/*
		 * The row and column pair is complete here: dynamic values are
		 * selected by frequency above, while static values come from ACPI.
		 */

		dev_dbg(bus->dev, "Trying clock frequency %d bandwidth:%d default_col:%d\n",
			curr_dr_freq, bus->params.bandwidth, default_col);

		if (curr_dr_freq * (default_col - 1) >=
		    bus->params.bandwidth * default_col) {
			ret = sdw_check_column_allocation(bus, stream, curr_dr_freq,
							  default_col);
			if (ret < 0)
				return ret;
			if (ret)
				break;
			dev_dbg(bus->dev, "freq %d: column allocation failed\n",
				curr_dr_freq);
		}
		/* Try multi-lane when single-lane at this frequency is insufficient. */

		list_for_each_entry(m_rt, &bus->m_rt_list, bus_node) {
			/*
			 * Get the first s_rt that will be used to find the available lane that
			 * can be used. No need to check all Peripherals because we can't use
			 * multi-lane if we can't find any available lane for the first Peripheral.
			 */
			if (list_empty(&m_rt->slave_rt_list))
				continue;

			s_rt = list_first_entry(&m_rt->slave_rt_list,
						struct sdw_slave_runtime, m_rt_node);
			m_lane = get_manager_lane(bus, m_rt, s_rt, curr_dr_freq);
			if (m_lane > 0)
				goto out;
		}
	}
	if (i == clk_values) {
		dev_err(bus->dev, "%s: could not find clock value for bandwidth %d\n",
			__func__, bus->params.bandwidth);
		return -EINVAL;
	}
out:
	if (m_lane > 0) {
		list_for_each_entry(s_rt, &m_rt->slave_rt_list, m_rt_node) {
			slave_prop = &s_rt->slave->prop;
			for (l = 1; l < SDW_MAX_LANES; l++) {
				if (slave_prop->lane_maps[l] == m_lane) {
					list_for_each_entry(s_p_rt, &s_rt->port_list, port_node) {
						s_p_rt->lane = l;
					}
					break;
				}
			}
		}
		list_for_each_entry(m_p_rt, &m_rt->port_list, port_node)
			m_p_rt->lane = m_lane;
	}

	mstr_prop->default_row = default_row;
	mstr_prop->default_col = default_col;
	ret = sdw_select_row_col(bus, curr_dr_freq);
	if (ret < 0) {
		dev_err(bus->dev, "%s: could not find frame configuration for bus dr_freq %d\n",
			__func__, curr_dr_freq);
		mstr_prop->default_row = old_default_row;
		mstr_prop->default_col = old_default_col;
		return -EINVAL;
	}
	bus->params.curr_dr_freq = curr_dr_freq;
	return 0;
}

/**
 * amd_acp7x_sdw_compute_params() - Compute bus, transport and port parameters
 * for AMD ACP7x
 *
 * @bus: SDW Bus instance
 * @stream: Soundwire stream
 */
int amd_acp7x_sdw_compute_params(struct sdw_bus *bus, struct sdw_stream_runtime *stream)
{
	int ret;

	ret = amd_acp7x_sdw_compute_bus_params(bus, stream);
	if (ret < 0)
		return ret;

	if (stream->type == SDW_STREAM_BPT) {
		sdw_compute_dp0_port_params(bus);
		return 0;
	}

	ret = sdw_compute_port_params(bus, stream);
	if (ret < 0) {
		dev_err(bus->dev, "Compute transport params failed: %d\n", ret);
		return ret;
	}

	return 0;
}

const struct sdw_master_port_ops amd_acp7x_sdw_port_ops = {
	.dpn_set_port_params = amd_acp7x_sdw_port_params,
	.dpn_set_port_transport_params = amd_acp7x_sdw_transport_params,
	.dpn_port_enable_ch = amd_acp7x_sdw_port_enable,
};

const struct sdw_master_ops amd_acp7x_sdw_ops = {
	.read_prop = amd_prop_read,
	.set_bus_conf = amd_acp7x_sdw_bus_conf,
	.xfer_msg = amd_sdw_xfer_msg,
	.read_ping_status = amd_acp7x_sdw_read_ping_status,
	.pre_bank_switch = amd_acp7x_sdw_pre_bank_switch,
	.post_bank_switch = amd_acp7x_sdw_post_bank_switch,
};

static const struct amd_sdw_hw_ops amd_acp7x_hw_ops = {
	.init_sdw_manager = amd_acp7x_init_sdw_manager,
	.enable_sdw_manager = amd_acp7x_enable_sdw_manager,
	.disable_sdw_manager = amd_acp7x_disable_sdw_manager,
	.enable_sdw_interrupts = amd_acp7x_enable_sdw_interrupts,
	.disable_sdw_interrupts = amd_acp7x_disable_sdw_interrupts,
	.set_frameshape = amd_acp7x_sdw_set_frameshape,
	.send_cmd_get_resp = amd_acp7x_sdw_send_cmd_get_resp,
	.wake_enable = amd_acp7x_sdw_wake_enable,
	.host_wake_enable = amd_acp7x_sdw_host_wake_enable,
	.set_device_state = amd_acp7x_sdw_set_device_state,
	.read_and_process_ping_status = amd_acp7x_sdw_read_and_process_ping_status,
	.process_wake_event = amd_acp7x_sdw_process_wake_event,
	.clk_init_ctrl = amd_acp7x_sdw_clk_init_ctrl,
	.clock_stop_exit = amd_acp7x_sdw_clock_stop_exit,
	.suspend = amd_acp7x_sdw_suspend,
	.suspend_runtime = amd_acp7x_sdw_suspend_runtime,
	.resume_runtime = amd_acp7x_sdw_resume_runtime,
};

int amd_sdw_hw_init_ops_acp7x(struct amd_sdw_manager *amd_manager)
{
	amd_manager->hw_ops = &amd_acp7x_hw_ops;
	return 0;
}
