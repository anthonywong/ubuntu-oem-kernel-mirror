/* SPDX-License-Identifier: (GPL-2.0 OR BSD-3-Clause) */
/*
 * Copyright (C) 2023-24 Advanced Micro Devices, Inc. All rights reserved.
 */

#ifndef __AMD_MANAGER_H
#define __AMD_MANAGER_H

#include <linux/interrupt.h>
#include <linux/soundwire/sdw_amd.h>

/*
 * Register offset between successive SoundWire manager instances.
 * ACP7.0, ACP7.1, and ACP7.2 share the ACP6.3 IP base and use this
 * same offset; the ACP63_ prefix denotes the shared base revision, not
 * ACP6.3 exclusivity. A future revision with a different offset should
 * define its own constant.
 */
#define ACP63_SDW_MANAGER_REG_OFFSET				0xc00
#define AMD_SDW_DEFAULT_ROWS				50
#define AMD_SDW_DEFAULT_COLUMNS				10
#define ACP_SW0_WAKE_EN					0x0001458
#define ACP_EXTERNAL_INTR_CNTL0				0x0001a04
#define ACP_EXTERNAL_INTR_STAT0				0x0001a0c
#define ACP_EXTERNAL_INTR_CNTL(i)			(ACP_EXTERNAL_INTR_CNTL0 + ((i) * 4))
#define ACP_EXTERNAL_INTR_STAT(i)			(ACP_EXTERNAL_INTR_STAT0 + ((i) * 4))
#define ACP_SW_WAKE_EN(i)				(ACP_SW0_WAKE_EN + ((i) * 8))

#define ACP_SW_EN					0x0003000
#define ACP_SW_EN_STATUS				0x0003004
#define ACP_SW_FRAMESIZE				0x0003008
#define ACP_SW_SSP_COUNTER				0x000300c
#define ACP_SW_AUDIO0_TX_EN				0x0003010
#define ACP_SW_AUDIO0_TX_EN_STATUS			0x0003014
#define ACP_SW_AUDIO0_TX_FRAME_FORMAT			0x0003018
#define ACP_SW_AUDIO0_TX_SAMPLEINTERVAL			0x000301c
#define ACP_SW_AUDIO0_TX_HCTRL_DP0			0x0003020
#define ACP_SW_AUDIO0_TX_HCTRL_DP1			0x0003024
#define ACP_SW_AUDIO0_TX_HCTRL_DP2			0x0003028
#define ACP_SW_AUDIO0_TX_HCTRL_DP3			0x000302c
#define ACP_SW_AUDIO0_TX_OFFSET_DP0			0x0003030
#define ACP_SW_AUDIO0_TX_OFFSET_DP1			0x0003034
#define ACP_SW_AUDIO0_TX_OFFSET_DP2			0x0003038
#define ACP_SW_AUDIO0_TX_OFFSET_DP3			0x000303c
#define ACP_SW_AUDIO0_TX_CHANNEL_ENABLE_DP0		0x0003040
#define ACP_SW_AUDIO0_TX_CHANNEL_ENABLE_DP1		0x0003044
#define ACP_SW_AUDIO0_TX_CHANNEL_ENABLE_DP2		0x0003048
#define ACP_SW_AUDIO0_TX_CHANNEL_ENABLE_DP3		0x000304c
#define ACP_SW_AUDIO1_TX_EN				0x0003050
#define ACP_SW_AUDIO1_TX_EN_STATUS			0x0003054
#define ACP_SW_AUDIO1_TX_FRAME_FORMAT			0x0003058
#define ACP_SW_AUDIO1_TX_SAMPLEINTERVAL			0x000305c
#define ACP_SW_AUDIO1_TX_HCTRL				0x0003060
#define ACP_SW_AUDIO1_TX_OFFSET				0x0003064
#define ACP_SW_AUDIO1_TX_CHANNEL_ENABLE_DP0		0x0003068
#define ACP_SW_AUDIO2_TX_EN				0x000306c
#define ACP_SW_AUDIO2_TX_EN_STATUS			0x0003070
#define ACP_SW_AUDIO2_TX_FRAME_FORMAT			0x0003074
#define ACP_SW_AUDIO2_TX_SAMPLEINTERVAL			0x0003078
#define ACP_SW_AUDIO2_TX_HCTRL				0x000307c
#define ACP_SW_AUDIO2_TX_OFFSET				0x0003080
#define ACP_SW_AUDIO2_TX_CHANNEL_ENABLE_DP0		0x0003084
#define ACP_SW_AUDIO0_RX_EN				0x0003088
#define ACP_SW_AUDIO0_RX_EN_STATUS			0x000308c
#define ACP_SW_AUDIO0_RX_FRAME_FORMAT			0x0003090
#define ACP_SW_AUDIO0_RX_SAMPLEINTERVAL			0x0003094
#define ACP_SW_AUDIO0_RX_HCTRL_DP0			0x0003098
#define ACP_SW_AUDIO0_RX_HCTRL_DP1			0x000309c
#define ACP_SW_AUDIO0_RX_HCTRL_DP2			0x0003100
#define ACP_SW_AUDIO0_RX_HCTRL_DP3			0x0003104
#define ACP_SW_AUDIO0_RX_OFFSET_DP0			0x0003108
#define ACP_SW_AUDIO0_RX_OFFSET_DP1			0x000310c
#define ACP_SW_AUDIO0_RX_OFFSET_DP2			0x0003110
#define ACP_SW_AUDIO0_RX_OFFSET_DP3			0x0003114
#define ACP_SW_AUDIO0_RX_CHANNEL_ENABLE_DP0		0x0003118
#define ACP_SW_AUDIO0_RX_CHANNEL_ENABLE_DP1		0x000311c
#define ACP_SW_AUDIO0_RX_CHANNEL_ENABLE_DP2		0x0003120
#define ACP_SW_AUDIO0_RX_CHANNEL_ENABLE_DP3		0x0003124
#define ACP_SW_AUDIO1_RX_EN				0x0003128
#define ACP_SW_AUDIO1_RX_EN_STATUS			0x000312c
#define ACP_SW_AUDIO1_RX_FRAME_FORMAT			0x0003130
#define ACP_SW_AUDIO1_RX_SAMPLEINTERVAL			0x0003134
#define ACP_SW_AUDIO1_RX_HCTRL				0x0003138
#define ACP_SW_AUDIO1_RX_OFFSET				0x000313c
#define ACP_SW_AUDIO1_RX_CHANNEL_ENABLE_DP0		0x0003140
#define ACP_SW_AUDIO2_RX_EN				0x0003144
#define ACP_SW_AUDIO2_RX_EN_STATUS			0x0003148
#define ACP_SW_AUDIO2_RX_FRAME_FORMAT			0x000314c
#define ACP_SW_AUDIO2_RX_SAMPLEINTERVAL			0x0003150
#define ACP_SW_AUDIO2_RX_HCTRL				0x0003154
#define ACP_SW_AUDIO2_RX_OFFSET				0x0003158
#define ACP_SW_AUDIO2_RX_CHANNEL_ENABLE_DP0		0x000315c
#define ACP_SW_BPT_PORT_EN				0x0003160
#define ACP_SW_BPT_PORT_EN_STATUS			0x0003164
#define ACP_SW_BPT_PORT_FRAME_FORMAT			0x0003168
#define ACP_SW_BPT_PORT_SAMPLEINTERVAL			0x000316c
#define ACP_SW_BPT_PORT_HCTRL				0x0003170
#define ACP_SW_BPT_PORT_OFFSET				0x0003174
#define ACP_SW_BPT_PORT_CHANNEL_ENABLE			0x0003178
#define ACP_SW_BPT_PORT_FIRST_BYTE_ADDR			0x000317c
#define ACP_SW_CLK_RESUME_CTRL				0x0003180
#define ACP_SW_CLK_RESUME_DELAY_CNTR			0x0003184
#define ACP_SW_BUS_RESET_CTRL				0x0003188
#define ACP_SW_PRBS_ERR_STATUS				0x000318c
#define ACP_SW_IMM_CMD_UPPER_WORD			0x0003230
#define ACP_SW_IMM_CMD_LOWER_QWORD			0x0003234
#define ACP_SW_IMM_RESP_UPPER_WORD			0x0003238
#define ACP_SW_IMM_RESP_LOWER_QWORD			0x000323c
#define ACP_SW_IMM_CMD_STS				0x0003240
#define ACP_SW_BRA_BASE_ADDRESS				0x0003244
#define ACP_SW_BRA_TRANSFER_SIZE			0x0003248
#define ACP_SW_BRA_DMA_BUSY				0x000324c
#define ACP_SW_BRA_RESP					0x0003250
#define ACP_SW_BRA_RESP_FRAME_ADDR			0x0003254
#define ACP_SW_BRA_CURRENT_TRANSFER_SIZE		0x0003258
#define ACP_SW_STATE_CHANGE_STATUS_0TO7			0x000325c
#define ACP_SW_STATE_CHANGE_STATUS_8TO11		0x0003260
#define ACP_SW_STATE_CHANGE_STATUS_MASK_0TO7		0x0003264
#define ACP_SW_STATE_CHANGE_STATUS_MASK_8TO11		0x0003268
#define ACP_SW_CLK_FREQUENCY_CTRL			0x000326c
#define ACP_SW_ERROR_INTR_MASK				0x0003270
#define ACP_SW_PHY_TEST_MODE_DATA_OFF			0x0003274

/* ACP7B/7E/7F SoundWire manager register offset between successive instances */
#define ACP7X_SDW_MANAGER_REG_OFFSET			0x2000

/* ACP7B/7E/7F IMM command/response registers (ACP-base relative) */
#define ACP7X_SW_IMM_CMD_UPPER_WORD			0x005130
#define ACP7X_SW_IMM_CMD_LOWER_QWORD			0x005134
#define ACP7X_SW_IMM_RESP_UPPER_WORD			0x005138
#define ACP7X_SW_IMM_RESP_LOWER_QWORD			0x00513c
#define ACP7X_SW_IMM_CMD_STS				0x005140

/* ACP7B/7E/7F slave state-change status registers */
#define ACP7X_SW_STATE_CHANGE_STATUS_0TO7		0x00515c
#define ACP7X_SW_STATE_CHANGE_STATUS_8TO11		0x005160
#define ACP7X_SW_STATE_CHANGE_STATUS_MASK_0TO7		0x005164
#define ACP7X_SW_STATE_CHANGE_STATUS_MASK_8TO11		0x005168

/* ACP7B/7E/7F clock frequency control registers (one per bank) */
#define ACP7X_SW_CLK_FREQUENCY_CTRL_BANK0		0x00516c
#define ACP7X_SW_CLK_FREQUENCY_CTRL_BANK1		0x005170

/* ACP7B/7E/7F error interrupt mask */
#define ACP7X_SW_ERROR_INTR_MASK			0x005174

/* ACP7B/7E/7F manager enable / frame-shape registers */
#define ACP7X_SW_EN					0x005200
#define ACP7X_SW_EN_STATUS				0x005204
#define ACP7X_SW_FRAMESIZE_BANK0			0x005208
#define ACP7X_SW_FRAMESIZE_BANK1			0x00520c

/* ACP7B/7E/7F clock-stop resume control */
#define ACP7X_SW_CLK_RESUME_CTRL			0x0057f8
#define ACP7X_SW_CLK_RESUME_DELAY_CNTR			0x0057fc
#define ACP7X_SW_BUS_RESET_CTRL				0x005800

/* ACP7B/7E/7F ping status registers */
#define ACP7X_SW_PING_STATUS_REGISTER_LOW		0x005810
#define ACP7X_SW_PING_STATUS_REGISTER_HIGH		0x005814
#define ACP7X_SW_PING_STATUS_CURRENT_BANK_SEL		0x005818

/* ACP7B/7E/7F capabilities register */
#define ACP7X_SW_GLOBAL_CAPABILITIES			0x004e00

/* ACP7B/7E/7F wake enable */
#define ACP7X_SW_WAKE_EN				0x0001458

/*
 * ACP7B/7E/7F external interrupt control registers (ACP-level).
 * Offset 0x1a0c is a status register on ACP63 and a control register here.
 */
#define ACP7X_EXTERNAL_INTR_CNTL			0x0001a04
#define ACP7X_EXTERNAL_INTR_CNTL1			0x0001a08
#define ACP7X_EXTERNAL_SW_INTR_CNTL			0x0001a0c

/* ACP7B/7E/7F per-manager interrupt masks (within ACP7X_EXTERNAL_INTR_CNTL) */
#define ACP7X_SDW0_EXT_INTR_MASK			BIT(23)
#define ACP7X_SDW1_EXT_INTR_MASK			BIT(24)
#define ACP7X_SDW2_EXT_INTR_MASK			BIT(25)
#define ACP7X_SDW3_EXT_INTR_MASK			BIT(26)

/* ACP7B/7E/7F host-wake interrupt masks (within ACP7X_EXTERNAL_INTR_CNTL1, 0x1a08) */
#define ACP7X_SDW0_HOST_WAKE_INTR_MASK			BIT(22)
#define ACP7X_SDW1_HOST_WAKE_INTR_MASK			BIT(23)
#define ACP7X_SDW2_HOST_WAKE_INTR_MASK			BIT(24)
#define ACP7X_SDW3_HOST_WAKE_INTR_MASK			BIT(25)

/* ACP7B/7E/7F device state masks within AMD_SDW_DEVICE_STATE register */
#define ACP7X_SDW0_DEVICE_STATE_MASK			GENMASK(1, 0)
#define ACP7X_SDW1_DEVICE_STATE_MASK			GENMASK(3, 2)
#define ACP7X_SDW2_DEVICE_STATE_MASK			GENMASK(5, 4)
#define ACP7X_SDW3_DEVICE_STATE_MASK			GENMASK(7, 6)

/*
 * ACP7B/7E/7F GLOBAL_CAPABILITIES bitmasks for extracting TX/RX port counts.
 * The register encodes #TX ports in bits[3:0] and #RX ports in bits[7:4].
 */
#define ACP7X_SDW_NO_OF_TX_DATA_PORTS			0x0f
#define ACP7X_SDW_NO_OF_RX_DATA_PORTS			0xf0
#define ACP7X_SDW_MAX_DAI				22

/* ACP7B/7E/7F DP register bank stride (bank1 = bank0 + ACP7X_SDW_BANK_REG_OFFSET) */
#define ACP7X_SDW_BANK_REG_OFFSET			0x18

/* ACP7B/7E/7F field masks for DP registers */
#define ACP7X_DPN_LCTRL				GENMASK(2, 0)
#define ACP7X_DPN_FRAME_FMT_BLK_PKG_MODE		BIT(0)
#define ACP7X_DPN_FRAME_FMT_BLK_GRP_CTRL		GENMASK(2, 1)
#define ACP7X_DPN_FRAME_FMT_INVERTED			BIT(4)
#define ACP7X_DPN_CH_EN_CHMASK			GENMASK(7, 0)

/* ACP7B/7E/7F TX DP frame-format registers (one per data port) */
#define ACP7X_SW_TX_DP0_FRAME_FORMAT			0x005254
#define ACP7X_SW_TX_DP1_FRAME_FORMAT			0x005258
#define ACP7X_SW_TX_DP2_FRAME_FORMAT			0x00525c
#define ACP7X_SW_TX_DP3_FRAME_FORMAT			0x005260
#define ACP7X_SW_TX_DP4_FRAME_FORMAT			0x005264
#define ACP7X_SW_TX_DP5_FRAME_FORMAT			0x005268
#define ACP7X_SW_TX_DP6_FRAME_FORMAT			0x00526c
#define ACP7X_SW_TX_DP7_FRAME_FORMAT			0x005270

/* ACP7B/7E/7F TX DP0 sub-port bank-0 transport registers (DP0_0 .. DP0_3) */
#define ACP7X_SW_TX_DP0_0_SAMPLEINTERVAL_BANK0		0x005280
#define ACP7X_SW_TX_DP0_0_HCTRL_BANK0			0x005284
#define ACP7X_SW_TX_DP0_0_HCTRL_OFFSET_BANK0		0x005288
#define ACP7X_SW_TX_DP0_0_LANE_CTRL_BANK0		0x00528c
#define ACP7X_SW_TX_DP0_0_CHANNEL_ENABLE_BANK0		0x005290
#define ACP7X_SW_TX_DP0_0_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005294

#define ACP7X_SW_TX_DP0_1_SAMPLEINTERVAL_BANK0		0x0052b0
#define ACP7X_SW_TX_DP0_1_HCTRL_BANK0			0x0052b4
#define ACP7X_SW_TX_DP0_1_HCTRL_OFFSET_BANK0		0x0052b8
#define ACP7X_SW_TX_DP0_1_LANE_CTRL_BANK0		0x0052bc
#define ACP7X_SW_TX_DP0_1_CHANNEL_ENABLE_BANK0		0x0052c0
#define ACP7X_SW_TX_DP0_1_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0052c4

#define ACP7X_SW_TX_DP0_2_SAMPLEINTERVAL_BANK0		0x0052e0
#define ACP7X_SW_TX_DP0_2_HCTRL_BANK0			0x0052e4
#define ACP7X_SW_TX_DP0_2_HCTRL_OFFSET_BANK0		0x0052e8
#define ACP7X_SW_TX_DP0_2_LANE_CTRL_BANK0		0x0052ec
#define ACP7X_SW_TX_DP0_2_CHANNEL_ENABLE_BANK0		0x0052f0
#define ACP7X_SW_TX_DP0_2_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0052f4

#define ACP7X_SW_TX_DP0_3_SAMPLEINTERVAL_BANK0		0x005310
#define ACP7X_SW_TX_DP0_3_HCTRL_BANK0			0x005314
#define ACP7X_SW_TX_DP0_3_HCTRL_OFFSET_BANK0		0x005318
#define ACP7X_SW_TX_DP0_3_LANE_CTRL_BANK0		0x00531c
#define ACP7X_SW_TX_DP0_3_CHANNEL_ENABLE_BANK0		0x005320
#define ACP7X_SW_TX_DP0_3_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005324

/* ACP7B/7E/7F TX DP1-DP7 bank-0 transport registers */
#define ACP7X_SW_TX_DP1_SAMPLEINTERVAL_BANK0		0x005370
#define ACP7X_SW_TX_DP1_HCTRL_BANK0			0x005374
#define ACP7X_SW_TX_DP1_HCTRL_OFFSET_BANK0		0x005378
#define ACP7X_SW_TX_DP1_LANE_CTRL_BANK0		0x00537c
#define ACP7X_SW_TX_DP1_CHANNEL_ENABLE_BANK0		0x005380
#define ACP7X_SW_TX_DP1_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005384

#define ACP7X_SW_TX_DP2_SAMPLEINTERVAL_BANK0		0x0053a0
#define ACP7X_SW_TX_DP2_HCTRL_BANK0			0x0053a4
#define ACP7X_SW_TX_DP2_HCTRL_OFFSET_BANK0		0x0053a8
#define ACP7X_SW_TX_DP2_LANE_CTRL_BANK0		0x0053ac
#define ACP7X_SW_TX_DP2_CHANNEL_ENABLE_BANK0		0x0053b0
#define ACP7X_SW_TX_DP2_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0053b4

#define ACP7X_SW_TX_DP3_SAMPLEINTERVAL_BANK0		0x0053d0
#define ACP7X_SW_TX_DP3_HCTRL_BANK0			0x0053d4
#define ACP7X_SW_TX_DP3_HCTRL_OFFSET_BANK0		0x0053d8
#define ACP7X_SW_TX_DP3_LANE_CTRL_BANK0		0x0053dc
#define ACP7X_SW_TX_DP3_CHANNEL_ENABLE_BANK0		0x0053e0
#define ACP7X_SW_TX_DP3_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0053e4

#define ACP7X_SW_TX_DP4_SAMPLEINTERVAL_BANK0		0x005400
#define ACP7X_SW_TX_DP4_HCTRL_BANK0			0x005404
#define ACP7X_SW_TX_DP4_HCTRL_OFFSET_BANK0		0x005408
#define ACP7X_SW_TX_DP4_LANE_CTRL_BANK0		0x00540c
#define ACP7X_SW_TX_DP4_CHANNEL_ENABLE_BANK0		0x005410
#define ACP7X_SW_TX_DP4_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005414

#define ACP7X_SW_TX_DP5_SAMPLEINTERVAL_BANK0		0x005430
#define ACP7X_SW_TX_DP5_HCTRL_BANK0			0x005434
#define ACP7X_SW_TX_DP5_HCTRL_OFFSET_BANK0		0x005438
#define ACP7X_SW_TX_DP5_LANE_CTRL_BANK0		0x00543c
#define ACP7X_SW_TX_DP5_CHANNEL_ENABLE_BANK0		0x005440
#define ACP7X_SW_TX_DP5_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005444

#define ACP7X_SW_TX_DP6_SAMPLEINTERVAL_BANK0		0x005460
#define ACP7X_SW_TX_DP6_HCTRL_BANK0			0x005464
#define ACP7X_SW_TX_DP6_HCTRL_OFFSET_BANK0		0x005468
#define ACP7X_SW_TX_DP6_LANE_CTRL_BANK0		0x00546c
#define ACP7X_SW_TX_DP6_CHANNEL_ENABLE_BANK0		0x005470
#define ACP7X_SW_TX_DP6_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005474

#define ACP7X_SW_TX_DP7_SAMPLEINTERVAL_BANK0		0x005490
#define ACP7X_SW_TX_DP7_HCTRL_BANK0			0x005494
#define ACP7X_SW_TX_DP7_HCTRL_OFFSET_BANK0		0x005498
#define ACP7X_SW_TX_DP7_LANE_CTRL_BANK0		0x00549c
#define ACP7X_SW_TX_DP7_CHANNEL_ENABLE_BANK0		0x0054a0
#define ACP7X_SW_TX_DP7_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0054a4

/* ACP7B/7E/7F RX DP frame-format registers */
#define ACP7X_SW_RX_DP0_FRAME_FORMAT			0x005554
#define ACP7X_SW_RX_DP1_FRAME_FORMAT			0x005558
#define ACP7X_SW_RX_DP2_FRAME_FORMAT			0x00555c
#define ACP7X_SW_RX_DP3_FRAME_FORMAT			0x005560
#define ACP7X_SW_RX_DP4_FRAME_FORMAT			0x005564
#define ACP7X_SW_RX_DP5_FRAME_FORMAT			0x005568
#define ACP7X_SW_RX_DP6_FRAME_FORMAT			0x00556c
#define ACP7X_SW_RX_DP7_FRAME_FORMAT			0x005570

/* ACP7B/7E/7F RX DP0 sub-port bank-0 transport registers (DP0_0 .. DP0_3) */
#define ACP7X_SW_RX_DP0_0_SAMPLEINTERVAL_BANK0		0x005580
#define ACP7X_SW_RX_DP0_0_HCTRL_BANK0			0x005584
#define ACP7X_SW_RX_DP0_0_HCTRL_OFFSET_BANK0		0x005588
#define ACP7X_SW_RX_DP0_0_LANE_CTRL_BANK0		0x00558c
#define ACP7X_SW_RX_DP0_0_CHANNEL_ENABLE_BANK0		0x005590
#define ACP7X_SW_RX_DP0_0_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005594

#define ACP7X_SW_RX_DP0_1_SAMPLEINTERVAL_BANK0		0x0055b0
#define ACP7X_SW_RX_DP0_1_HCTRL_BANK0			0x0055b4
#define ACP7X_SW_RX_DP0_1_HCTRL_OFFSET_BANK0		0x0055b8
#define ACP7X_SW_RX_DP0_1_LANE_CTRL_BANK0		0x0055bc
#define ACP7X_SW_RX_DP0_1_CHANNEL_ENABLE_BANK0		0x0055c0
#define ACP7X_SW_RX_DP0_1_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0055c4

#define ACP7X_SW_RX_DP0_2_SAMPLEINTERVAL_BANK0		0x0055e0
#define ACP7X_SW_RX_DP0_2_HCTRL_BANK0			0x0055e4
#define ACP7X_SW_RX_DP0_2_HCTRL_OFFSET_BANK0		0x0055e8
#define ACP7X_SW_RX_DP0_2_LANE_CTRL_BANK0		0x0055ec
#define ACP7X_SW_RX_DP0_2_CHANNEL_ENABLE_BANK0		0x0055f0
#define ACP7X_SW_RX_DP0_2_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0055f4

#define ACP7X_SW_RX_DP0_3_SAMPLEINTERVAL_BANK0		0x005610
#define ACP7X_SW_RX_DP0_3_HCTRL_BANK0			0x005614
#define ACP7X_SW_RX_DP0_3_HCTRL_OFFSET_BANK0		0x005618
#define ACP7X_SW_RX_DP0_3_LANE_CTRL_BANK0		0x00561c
#define ACP7X_SW_RX_DP0_3_CHANNEL_ENABLE_BANK0		0x005620
#define ACP7X_SW_RX_DP0_3_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005624

/* ACP7B/7E/7F RX DP1-DP7 bank-0 transport registers */
#define ACP7X_SW_RX_DP1_SAMPLEINTERVAL_BANK0		0x005670
#define ACP7X_SW_RX_DP1_HCTRL_BANK0			0x005674
#define ACP7X_SW_RX_DP1_HCTRL_OFFSET_BANK0		0x005678
#define ACP7X_SW_RX_DP1_LANE_CTRL_BANK0		0x00567c
#define ACP7X_SW_RX_DP1_CHANNEL_ENABLE_BANK0		0x005680
#define ACP7X_SW_RX_DP1_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005684

#define ACP7X_SW_RX_DP2_SAMPLEINTERVAL_BANK0		0x0056a0
#define ACP7X_SW_RX_DP2_HCTRL_BANK0			0x0056a4
#define ACP7X_SW_RX_DP2_HCTRL_OFFSET_BANK0		0x0056a8
#define ACP7X_SW_RX_DP2_LANE_CTRL_BANK0		0x0056ac
#define ACP7X_SW_RX_DP2_CHANNEL_ENABLE_BANK0		0x0056b0
#define ACP7X_SW_RX_DP2_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0056b4

#define ACP7X_SW_RX_DP3_SAMPLEINTERVAL_BANK0		0x0056d0
#define ACP7X_SW_RX_DP3_HCTRL_BANK0			0x0056d4
#define ACP7X_SW_RX_DP3_HCTRL_OFFSET_BANK0		0x0056d8
#define ACP7X_SW_RX_DP3_LANE_CTRL_BANK0		0x0056dc
#define ACP7X_SW_RX_DP3_CHANNEL_ENABLE_BANK0		0x0056e0
#define ACP7X_SW_RX_DP3_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0056e4

#define ACP7X_SW_RX_DP4_SAMPLEINTERVAL_BANK0		0x005700
#define ACP7X_SW_RX_DP4_HCTRL_BANK0			0x005704
#define ACP7X_SW_RX_DP4_HCTRL_OFFSET_BANK0		0x005708
#define ACP7X_SW_RX_DP4_LANE_CTRL_BANK0		0x00570c
#define ACP7X_SW_RX_DP4_CHANNEL_ENABLE_BANK0		0x005710
#define ACP7X_SW_RX_DP4_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005714

#define ACP7X_SW_RX_DP5_SAMPLEINTERVAL_BANK0		0x005730
#define ACP7X_SW_RX_DP5_HCTRL_BANK0			0x005734
#define ACP7X_SW_RX_DP5_HCTRL_OFFSET_BANK0		0x005738
#define ACP7X_SW_RX_DP5_LANE_CTRL_BANK0		0x00573c
#define ACP7X_SW_RX_DP5_CHANNEL_ENABLE_BANK0		0x005740
#define ACP7X_SW_RX_DP5_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005744

#define ACP7X_SW_RX_DP6_SAMPLEINTERVAL_BANK0		0x005760
#define ACP7X_SW_RX_DP6_HCTRL_BANK0			0x005764
#define ACP7X_SW_RX_DP6_HCTRL_OFFSET_BANK0		0x005768
#define ACP7X_SW_RX_DP6_LANE_CTRL_BANK0		0x00576c
#define ACP7X_SW_RX_DP6_CHANNEL_ENABLE_BANK0		0x005770
#define ACP7X_SW_RX_DP6_BLOCK_PKGMODE_GRPCTRL_BANK0	0x005774

#define ACP7X_SW_RX_DP7_SAMPLEINTERVAL_BANK0		0x005790
#define ACP7X_SW_RX_DP7_HCTRL_BANK0			0x005794
#define ACP7X_SW_RX_DP7_HCTRL_OFFSET_BANK0		0x005798
#define ACP7X_SW_RX_DP7_LANE_CTRL_BANK0		0x00579c
#define ACP7X_SW_RX_DP7_CHANNEL_ENABLE_BANK0		0x0057a0
#define ACP7X_SW_RX_DP7_BLOCK_PKGMODE_GRPCTRL_BANK0	0x0057a4

/* ACP7B/7E/7F SSP counter (shared with ACP63 naming but different base) */
#define ACP7X_SW_SSP_COUNTER				0x005210

#define ACP_DELAY_US					10
#define AMD_SDW_TIMEOUT					1000
#define AMD_SDW_DEFAULT_CLK_FREQ			12000000

#define AMD_SDW_MCP_RESP_ACK				BIT(0)
#define AMD_SDW_MCP_RESP_NACK				BIT(1)
#define AMD_SDW_MCP_RESP_RDATA				GENMASK(14, 7)

#define AMD_SDW_MCP_CMD_SSP_TAG				BIT(31)
#define AMD_SDW_MCP_CMD_COMMAND				GENMASK(14, 12)
#define AMD_SDW_MCP_CMD_DEV_ADDR			GENMASK(11, 8)
#define AMD_SDW_MCP_CMD_REG_ADDR_HIGH			GENMASK(7, 0)
#define AMD_SDW_MCP_CMD_REG_ADDR_LOW			GENMASK(31, 24)
#define AMD_SDW_MCP_CMD_REG_DATA			GENMASK(14, 7)
#define AMD_SDW_MCP_SLAVE_STAT_0_3			GENMASK(14, 7)
#define AMD_SDW_MCP_SLAVE_STAT_4_11			GENMASK_ULL(39, 24)
#define AMD_SDW_MCP_SLAVE_STATUS_MASK			GENMASK(1, 0)
#define AMD_SDW_MCP_SLAVE_STATUS_BITS			GENMASK(3, 2)
#define AMD_SDW_MCP_SLAVE_STATUS_8TO_11			GENMASK_ULL(15, 0)
#define AMD_SDW_MCP_SLAVE_STATUS_VALID_MASK(x)		BIT(((x) * 4))
#define AMD_SDW_MCP_SLAVE_STAT_SHIFT_MASK(x)		(((x) * 4) + 1)

#define AMD_SDW_MASTER_SUSPEND_DELAY_MS			2000
#define AMD_SDW_QUIRK_MASK_BUS_ENABLE			BIT(0)

#define AMD_SDW_IMM_RES_VALID		1
#define AMD_SDW_IMM_CMD_BUSY		2
#define AMD_SDW_ENABLE			1
#define AMD_SDW_DISABLE			0
#define AMD_SDW_BUS_RESET_CLEAR_REQ	0
#define AMD_SDW_BUS_RESET_REQ		1
#define AMD_SDW_BUS_RESET_DONE		2
#define AMD_SDW_BUS_BASE_FREQ		24000000

#define AMD_SDW0_EXT_INTR_MASK		0x200000
#define AMD_SDW1_EXT_INTR_MASK		4
#define AMD_SDW_IRQ_MASK_0TO7		0x77777777
#define AMD_SDW_IRQ_MASK_8TO11		0x000c7777
#define AMD_SDW_IRQ_ERROR_MASK		0xff
#define AMD_ACP63_SDW0_MAX_TX_PORTS		3
#define AMD_ACP63_SDW0_MAX_RX_PORTS		3
#define AMD_ACP63_SDW1_MAX_TX_PORTS		1
#define AMD_ACP63_SDW1_MAX_RX_PORTS		1
#define AMD_ACP70_SDW_MAX_TX_PORTS		3
#define AMD_ACP70_SDW_MAX_RX_PORTS		3
#define AMD_ACP63_SDW0_MAX_DAI		6
#define AMD_ACP63_SDW1_MAX_DAI		2
#define AMD_ACP70_SDW_MAX_DAI		6
#define AMD_SDW_SLAVE_0_ATTACHED	5
#define AMD_SDW_SSP_COUNTER_VAL		3

#define AMD_DPN_FRAME_FMT_PFM				GENMASK(1, 0)
#define AMD_DPN_FRAME_FMT_PDM				GENMASK(3, 2)
#define AMD_DPN_FRAME_FMT_BLK_PKG_MODE			BIT(4)
#define AMD_DPN_FRAME_FMT_BLK_GRP_CTRL			GENMASK(6, 5)
#define AMD_DPN_FRAME_FMT_WORD_LEN			GENMASK(12, 7)
#define AMD_DPN_FRAME_FMT_PCM_OR_PDM			BIT(13)
#define AMD_DPN_HCTRL_HSTOP				GENMASK(3, 0)
#define AMD_DPN_HCTRL_HSTART				GENMASK(7, 4)
#define AMD_DPN_OFFSET_CTRL_1				GENMASK(7, 0)
#define AMD_DPN_OFFSET_CTRL_2				GENMASK(15, 8)
#define AMD_DPN_CH_EN_LCTRL				GENMASK(2, 0)
#define AMD_DPN_CH_EN_CHMASK				GENMASK(10, 3)
#define AMD_SDW_STAT_MAX_RETRY_COUNT			100
#define AMD_SDW_PREQ_INTR_STAT				BIT(19)
#define AMD_SDW_CLK_STOP_DONE				1
#define AMD_SDW_CLK_RESUME_REQ				2
#define AMD_SDW_CLK_RESUME_DONE				3
#define AMD_SDW_WAKE_STAT_MASK				BIT(16)
#define AMD_SDW_WAKE_INTR_MASK				BIT(16)
#define AMD_SDW0_HOST_WAKE_INTR_MASK			BIT(22)
#define AMD_SDW1_HOST_WAKE_INTR_MASK			BIT(23)
#define AMD_SDW_DEVICE_STATE				0x1430
#define AMD_SDW0_DEVICE_STATE_MASK			GENMASK(1, 0)
#define AMD_SDW1_DEVICE_STATE_MASK			GENMASK(3, 2)
#define AMD_SDW_DEVICE_STATE_D0				0
#define AMD_SDW_DEVICE_STATE_D3				3
#define ACP_PME_EN					0x0001400
#define ACP_SW_48MHZ_CLK_SEL				0x1030
#define AMD_SDW_MCP_FRAME_SHAPE_COL_MASK		GENMASK(2, 0)
#define AMD_SDW_MCP_FRAME_SHAPE_ROW_MASK		GENMASK(7, 3)
#define AMD_SDW_8TO11_DEV_STATUS			0xffff

/*
 * ACP7B/7E/7F DP register layout. Frame-format is shared across banks; sample
 * interval, hctrl, offset, lane-ctrl, channel-enable, and config registers
 * are bank-0 base addresses (bank-1 = bank-0 + ACP7X_SDW_BANK_REG_OFFSET).
 */
struct sdw_manager_acp7x_dp_reg {
	u32 frame_fmt_reg;
	u32 sample_int_reg;
	u32 hctrl_dp_reg;
	u32 offset_reg;
	u32 lane_ctrl_reg;
	u32 ch_en_reg;
	u32 config_reg;
};

/* Cross-file prototypes: amd_manager_common.c functions used by amd_acp63_manager.c */
enum sdw_command_response amd_sdw_xfer_msg(struct sdw_bus *bus, struct sdw_msg *msg);
void amd_sdw_process_ping_status(u64 response, struct amd_sdw_manager *amd_manager);
void amd_sdw_update_slave_status(u32 status_change_0to7, u32 status_change_8to11,
				 struct amd_sdw_manager *amd_manager);
int amd_sdw_clock_stop(struct amd_sdw_manager *amd_manager);
int amd_sdw_host_wake_enable_by_rev(struct amd_sdw_manager *amd_manager, bool enable);
int amd_prop_read(struct sdw_bus *bus);

/* Cross-file prototypes: amd_acp63_manager.c symbols used by amd_manager_common.c */
int amd_acp63_sdw_hw_init_ops(struct amd_sdw_manager *amd_manager);
int amd_acp63_sdw_compute_params(struct sdw_bus *bus, struct sdw_stream_runtime *stream);
extern const struct sdw_master_port_ops amd_acp63_sdw_port_ops;
extern const struct sdw_master_ops amd_acp63_sdw_ops;
void amd_acp63_sdw_irq_thread(struct amd_sdw_manager *amd_manager);
void amd_acp63_sdw_update_slave_status_work(struct amd_sdw_manager *amd_manager);

/* Cross-file prototypes: amd_acp7x_manager.c symbols used by amd_manager_common.c */
void amd_acp7x_sdw_irq_thread(struct amd_sdw_manager *amd_manager);
void amd_acp7x_sdw_update_slave_status_work(struct amd_sdw_manager *amd_manager);
int amd_sdw_hw_init_ops_acp7x(struct amd_sdw_manager *amd_manager);
extern const struct sdw_master_ops amd_acp7x_sdw_ops;
extern const struct sdw_master_port_ops amd_acp7x_sdw_port_ops;
int amd_acp7x_sdw_compute_params(struct sdw_bus *bus, struct sdw_stream_runtime *stream);

#define AMD_SDW_HW_OPS(amd_manager, cb)	((amd_manager)->hw_ops->cb)

/**
 * struct amd_sdw_hw_ops - hardware-revision-specific SoundWire manager ops
 *
 * @init_sdw_manager: enable the SoundWire manager hardware and perform bus reset
 * @enable_sdw_manager: set the manager enable bit and wait for it to assert
 * @disable_sdw_manager: clear the manager enable bit and wait for it to deassert
 * @enable_sdw_interrupts: unmask ACP-level and per-manager interrupt bits
 * @disable_sdw_interrupts: mask ACP-level and per-manager interrupt bits
 * @set_frameshape: write the row/column frame-shape register
 * @send_cmd_get_resp: issue an immediate command and return the response;
 *   returns 0 on success with the raw u64 response in @response,
 *   or negative on hardware timeout
 * @wake_enable: enable or disable the in-band SoundWire wake interrupt
 * @host_wake_enable: enable or disable the host-side wake interrupt
 * @set_device_state: write the D0/D3 device power state for the manager instance
 * @read_and_process_ping_status: issue a PING command and process the slave
 *   attach/detach status; called from the IRQ work path
 * @process_wake_event: handle an in-band wake notification from a slave
 * @clk_init_ctrl: set the clock divider and update the frame shape registers
 *   based on the current bus clock frequency
 * @clock_stop_exit: restart the SoundWire bus clock after a CLK_STOP_MODE
 *   suspend; implementation differs across ACP revisions
 * @suspend: system-suspend hook; stops the bus and powers down the manager
 * @suspend_runtime: runtime-suspend hook; stops the bus like @suspend but
 * arms host-wake interrupts (host_wake_enable true) so the hardware can
 * wake the host, where @suspend disarms them
 * @resume_runtime: runtime-resume hook; reinitialises the manager and restarts
 *   the bus after a POWER_OFF_MODE or CLK_STOP_MODE suspend
 */
struct amd_sdw_hw_ops {
	int (*init_sdw_manager)(struct amd_sdw_manager *amd_manager);
	int (*enable_sdw_manager)(struct amd_sdw_manager *amd_manager);
	int (*disable_sdw_manager)(struct amd_sdw_manager *amd_manager);
	void (*enable_sdw_interrupts)(struct amd_sdw_manager *amd_manager);
	void (*disable_sdw_interrupts)(struct amd_sdw_manager *amd_manager);
	void (*set_frameshape)(struct amd_sdw_manager *amd_manager);
	int (*send_cmd_get_resp)(struct amd_sdw_manager *amd_manager, u32 lower_data,
				 u32 upper_data, u64 *response);
	void (*wake_enable)(struct amd_sdw_manager *amd_manager, bool enable);
	int (*host_wake_enable)(struct amd_sdw_manager *amd_manager, bool enable);
	int (*set_device_state)(struct amd_sdw_manager *amd_manager, u32 target_device_state);
	void (*read_and_process_ping_status)(struct amd_sdw_manager *amd_manager);
	void (*process_wake_event)(struct amd_sdw_manager *amd_manager);
	int (*clk_init_ctrl)(struct amd_sdw_manager *amd_manager);
	int (*clock_stop_exit)(struct amd_sdw_manager *amd_manager);
	int (*suspend)(struct amd_sdw_manager *amd_manager);
	int (*suspend_runtime)(struct amd_sdw_manager *amd_manager);
	int (*resume_runtime)(struct amd_sdw_manager *amd_manager);
};

static inline int acp_init_sdw_manager(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->init_sdw_manager)
		return AMD_SDW_HW_OPS(amd_manager, init_sdw_manager)(amd_manager);
	return -EOPNOTSUPP;
}

static inline int acp_enable_sdw_manager(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->enable_sdw_manager)
		return AMD_SDW_HW_OPS(amd_manager, enable_sdw_manager)(amd_manager);
	return -EOPNOTSUPP;
}

static inline int acp_disable_sdw_manager(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->disable_sdw_manager)
		return AMD_SDW_HW_OPS(amd_manager, disable_sdw_manager)(amd_manager);
	return -EOPNOTSUPP;
}

static inline void acp_enable_sdw_interrupts(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->enable_sdw_interrupts)
		AMD_SDW_HW_OPS(amd_manager, enable_sdw_interrupts)(amd_manager);
}

static inline void acp_disable_sdw_interrupts(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->disable_sdw_interrupts) {
		AMD_SDW_HW_OPS(amd_manager, disable_sdw_interrupts)(amd_manager);
		synchronize_hardirq(amd_manager->irq);
	}
}

static inline void acp_sdw_set_frameshape(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->set_frameshape)
		AMD_SDW_HW_OPS(amd_manager, set_frameshape)(amd_manager);
}

static inline int acp_sdw_send_cmd_get_resp(struct amd_sdw_manager *amd_manager,
					    u32 lower_data, u32 upper_data, u64 *response)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->send_cmd_get_resp)
		return AMD_SDW_HW_OPS(amd_manager, send_cmd_get_resp)(amd_manager,
								      lower_data, upper_data,
								      response);
	return -EOPNOTSUPP;
}

static inline void acp_sdw_wake_enable(struct amd_sdw_manager *amd_manager, bool enable)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->wake_enable)
		AMD_SDW_HW_OPS(amd_manager, wake_enable)(amd_manager, enable);
}

static inline int acp_sdw_host_wake_enable(struct amd_sdw_manager *amd_manager, bool enable)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->host_wake_enable)
		return AMD_SDW_HW_OPS(amd_manager, host_wake_enable)(amd_manager, enable);
	return -EOPNOTSUPP;
}

static inline int acp_sdw_set_device_state(struct amd_sdw_manager *amd_manager,
					   u32 target_device_state)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->set_device_state)
		return AMD_SDW_HW_OPS(amd_manager, set_device_state)(amd_manager,
								      target_device_state);
	return -EOPNOTSUPP;
}

static inline void acp_sdw_read_and_process_ping_status(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->read_and_process_ping_status)
		AMD_SDW_HW_OPS(amd_manager, read_and_process_ping_status)(amd_manager);
}

static inline void acp_sdw_process_wake_event(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->process_wake_event)
		AMD_SDW_HW_OPS(amd_manager, process_wake_event)(amd_manager);
}

static inline int acp_sdw_clk_init_ctrl(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->clk_init_ctrl)
		return AMD_SDW_HW_OPS(amd_manager, clk_init_ctrl)(amd_manager);
	return -EOPNOTSUPP;
}

static inline int acp_sdw_clock_stop_exit(struct amd_sdw_manager *amd_manager)
{
	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->clock_stop_exit)
		return AMD_SDW_HW_OPS(amd_manager, clock_stop_exit)(amd_manager);
	return -EOPNOTSUPP;
}

static inline int acp_sdw_suspend(struct device *dev)
{
	struct amd_sdw_manager *amd_manager = dev_get_drvdata(dev);

	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->suspend)
		return AMD_SDW_HW_OPS(amd_manager, suspend)(amd_manager);
	return -EOPNOTSUPP;
}

static inline int acp_sdw_suspend_runtime(struct device *dev)
{
	struct amd_sdw_manager *amd_manager = dev_get_drvdata(dev);

	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->suspend_runtime)
		return AMD_SDW_HW_OPS(amd_manager, suspend_runtime)(amd_manager);
	return -EOPNOTSUPP;
}

static inline int acp_sdw_resume_runtime(struct device *dev)
{
	struct amd_sdw_manager *amd_manager = dev_get_drvdata(dev);

	if (amd_manager && amd_manager->hw_ops && amd_manager->hw_ops->resume_runtime)
		return AMD_SDW_HW_OPS(amd_manager, resume_runtime)(amd_manager);
	return -EOPNOTSUPP;
}

#endif
