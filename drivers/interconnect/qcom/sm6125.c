// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
 *
 * The nodes, their values and links come from the msm-4.14 bus
 * description of the SoC.
 */

#include <dt-bindings/interconnect/qcom,sm6125.h>
#include <linux/device.h>
#include <linux/interconnect-provider.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

#include "icc-rpm.h"

static const char * const sys_noc_intf_clocks[] = {
	"cpu_axi",
	"ufs_axi",
	"usb_axi",
	"ipa",
};

static const char * const config_noc_intf_clocks[] = {
	"usb_axi",
};

enum {
	SM6125_MASTER_AMPSS_M0,
	SM6125_MASTER_SNOC_BIMC_RT,
	SM6125_MASTER_SNOC_BIMC_NRT,
	SM6125_SNOC_BIMC_MAS,
	SM6125_MASTER_GPU_CDSP_PROC,
	SM6125_MASTER_TCU_0,
	SM6125_SNOC_CNOC_MAS,
	SM6125_MASTER_CRYPTO_CORE0,
	SM6125_MASTER_QUP_CORE_0,
	SM6125_MASTER_QUP_CORE_1,
	SM6125_MASTER_SNOC_CFG,
	SM6125_MASTER_ANOC_SNOC,
	SM6125_BIMC_SNOC_MAS,
	SM6125_MASTER_CPP,
	SM6125_MASTER_JPEG,
	SM6125_MASTER_MDP_PORT0,
	SM6125_MASTER_PIMEM,
	SM6125_MASTER_VIDEO_P0,
	SM6125_MASTER_VIDEO_PROC,
	SM6125_MASTER_VFE0,
	SM6125_MASTER_QDSS_BAM,
	SM6125_MASTER_QUP_0,
	SM6125_MASTER_QUP_1,
	SM6125_MASTER_SPDM,
	SM6125_MASTER_IPA,
	SM6125_MASTER_QDSS_DAP,
	SM6125_MASTER_QDSS_ETR,
	SM6125_MASTER_SDCC_1,
	SM6125_MASTER_SDCC_2,
	SM6125_MASTER_UFS_MEM,
	SM6125_MASTER_USB3,
	SM6125_MASTER_GRAPHICS_3D_PORT1,
	SM6125_MASTER_GRAPHICS_3D,
	SM6125_SLAVE_EBI_CH0,
	SM6125_BIMC_SNOC_SLV,
	SM6125_SLAVE_BIMC_CFG,
	SM6125_SLAVE_CAMERA_NRT_THROTTLE_CFG,
	SM6125_SLAVE_CAMERA_RT_THROTTLE_CFG,
	SM6125_SLAVE_CAMERA_CFG,
	SM6125_SLAVE_CDSP_THROTTLE_CFG,
	SM6125_SLAVE_CLK_CTL,
	SM6125_SLAVE_CRYPTO_0_CFG,
	SM6125_SLAVE_DISPLAY_THROTTLE_CFG,
	SM6125_SLAVE_GPU_CFG,
	SM6125_SLAVE_IMEM_CFG,
	SM6125_SLAVE_IPA_CFG,
	SM6125_SLAVE_LPASS,
	SM6125_SLAVE_MESSAGE_RAM,
	SM6125_SLAVE_PDM,
	SM6125_SLAVE_PIMEM_CFG,
	SM6125_SLAVE_PMIC_ARB,
	SM6125_SLAVE_PRNG,
	SM6125_SLAVE_QDSS_CFG,
	SM6125_SLAVE_QM_CFG,
	SM6125_SLAVE_QM_MPU_CFG,
	SM6125_SLAVE_QUP_0,
	SM6125_SLAVE_QUP_1,
	SM6125_SLAVE_SDCC_1,
	SM6125_SLAVE_SDCC_2,
	SM6125_SLAVE_SNOC_CFG,
	SM6125_SLAVE_TCSR,
	SM6125_SLAVE_TLMM_EAST,
	SM6125_SLAVE_TLMM_SOUTH,
	SM6125_SLAVE_TLMM_WEST,
	SM6125_SLAVE_UFS_MEM_CFG,
	SM6125_SLAVE_USB3,
	SM6125_SLAVE_VENUS_CFG,
	SM6125_SLAVE_VENUS_THROTTLE_CFG,
	SM6125_SLAVE_VSENSE_CTRL_CFG,
	SM6125_SLAVE_SERVICE_CNOC,
	SM6125_SLAVE_QUP_CORE_0,
	SM6125_SLAVE_QUP_CORE_1,
	SM6125_SLAVE_APPSS,
	SM6125_SLAVE_SNOC_BIMC_NRT,
	SM6125_SLAVE_SNOC_BIMC_RT,
	SM6125_SNOC_CNOC_SLV,
	SM6125_SLAVE_OCIMEM,
	SM6125_SLAVE_PIMEM,
	SM6125_SNOC_BIMC_SLV,
	SM6125_SLAVE_SERVICE_SNOC,
	SM6125_SLAVE_QDSS_STM,
	SM6125_SLAVE_TCU,
	SM6125_SLAVE_ANOC_SNOC,
	SM6125_SLAVE_GPU_CDSP_BIMC,
};

static const u16 mas_apps_proc_links[] = {
	SM6125_SLAVE_EBI_CH0,
	SM6125_BIMC_SNOC_SLV,
};

static struct qcom_icc_node mas_apps_proc = {
	.name = "mas_apps_proc",
	.id = SM6125_MASTER_AMPSS_M0,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 0,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.mas_rpm_id = 0,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_apps_proc_links),
	.links = mas_apps_proc_links,
};

static const u16 mas_snoc_bimc_rt_links[] = {
	SM6125_SLAVE_EBI_CH0,
};

static struct qcom_icc_node mas_snoc_bimc_rt = {
	.name = "mas_snoc_bimc_rt",
	.id = SM6125_MASTER_SNOC_BIMC_RT,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 2,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.mas_rpm_id = 163,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_snoc_bimc_rt_links),
	.links = mas_snoc_bimc_rt_links,
};

static const u16 mas_snoc_bimc_nrt_links[] = {
	SM6125_SLAVE_EBI_CH0,
};

static struct qcom_icc_node mas_snoc_bimc_nrt = {
	.name = "mas_snoc_bimc_nrt",
	.id = SM6125_MASTER_SNOC_BIMC_NRT,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 3,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.mas_rpm_id = 164,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_snoc_bimc_nrt_links),
	.links = mas_snoc_bimc_nrt_links,
};

static const u16 mas_snoc_bimc_links[] = {
	SM6125_SLAVE_EBI_CH0,
};

static struct qcom_icc_node mas_snoc_bimc = {
	.name = "mas_snoc_bimc",
	.id = SM6125_SNOC_BIMC_MAS,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 6,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.mas_rpm_id = 3,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_snoc_bimc_links),
	.links = mas_snoc_bimc_links,
};

static const u16 mas_gpu_cdsp_bimc_links[] = {
	SM6125_SLAVE_EBI_CH0,
	SM6125_BIMC_SNOC_SLV,
};

static struct qcom_icc_node mas_gpu_cdsp_bimc = {
	.name = "mas_gpu_cdsp_bimc",
	.id = SM6125_MASTER_GPU_CDSP_PROC,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 1,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.mas_rpm_id = 165,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_gpu_cdsp_bimc_links),
	.links = mas_gpu_cdsp_bimc_links,
};

static const u16 mas_tcu_0_links[] = {
	SM6125_SLAVE_EBI_CH0,
	SM6125_BIMC_SNOC_SLV,
};

static struct qcom_icc_node mas_tcu_0 = {
	.name = "mas_tcu_0",
	.id = SM6125_MASTER_TCU_0,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 4,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 6,
	.qos.areq_prio = 6,
	.mas_rpm_id = 102,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_tcu_0_links),
	.links = mas_tcu_0_links,
};

static const u16 mas_snoc_cnoc_links[] = {
	SM6125_SLAVE_TLMM_SOUTH,
	SM6125_SLAVE_CAMERA_RT_THROTTLE_CFG,
	SM6125_SLAVE_CDSP_THROTTLE_CFG,
	SM6125_SLAVE_SDCC_2,
	SM6125_SLAVE_SDCC_1,
	SM6125_SLAVE_UFS_MEM_CFG,
	SM6125_SLAVE_QM_CFG,
	SM6125_SLAVE_TLMM_EAST,
	SM6125_SLAVE_BIMC_CFG,
	SM6125_SLAVE_QM_MPU_CFG,
	SM6125_SLAVE_CAMERA_NRT_THROTTLE_CFG,
	SM6125_SLAVE_TLMM_WEST,
	SM6125_SLAVE_QDSS_CFG,
	SM6125_SLAVE_PDM,
	SM6125_SLAVE_IPA_CFG,
	SM6125_SLAVE_DISPLAY_THROTTLE_CFG,
	SM6125_SLAVE_TCSR,
	SM6125_SLAVE_MESSAGE_RAM,
	SM6125_SLAVE_PMIC_ARB,
	SM6125_SLAVE_LPASS,
	SM6125_SLAVE_VENUS_CFG,
	SM6125_SLAVE_GPU_CFG,
	SM6125_SLAVE_IMEM_CFG,
	SM6125_SLAVE_SNOC_CFG,
	SM6125_SLAVE_SERVICE_CNOC,
	SM6125_SLAVE_VENUS_THROTTLE_CFG,
	SM6125_SLAVE_PRNG,
	SM6125_SLAVE_VSENSE_CTRL_CFG,
	SM6125_SLAVE_CRYPTO_0_CFG,
	SM6125_SLAVE_PIMEM_CFG,
	SM6125_SLAVE_USB3,
	SM6125_SLAVE_QUP_0,
	SM6125_SLAVE_QUP_1,
	SM6125_SLAVE_CAMERA_CFG,
	SM6125_SLAVE_CLK_CTL,
};

static struct qcom_icc_node mas_snoc_cnoc = {
	.name = "mas_snoc_cnoc",
	.id = SM6125_SNOC_CNOC_MAS,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = 52,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_snoc_cnoc_links),
	.links = mas_snoc_cnoc_links,
};

static const u16 mas_crypto_c0_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_crypto_c0 = {
	.name = "mas_crypto_c0",
	.id = SM6125_MASTER_CRYPTO_CORE0,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 22,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 23,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_crypto_c0_links),
	.links = mas_crypto_c0_links,
};

static const u16 mas_qup_core_master_0_links[] = {
	SM6125_SLAVE_QUP_CORE_0,
};

static struct qcom_icc_node mas_qup_core_master_0 = {
	.name = "mas_qup_core_master_0",
	.id = SM6125_MASTER_QUP_CORE_0,
	.channels = 1,
	.buswidth = 4,
	.mas_rpm_id = 170,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qup_core_master_0_links),
	.links = mas_qup_core_master_0_links,
};

static const u16 mas_qup_core_master_1_links[] = {
	SM6125_SLAVE_QUP_CORE_1,
};

static struct qcom_icc_node mas_qup_core_master_1 = {
	.name = "mas_qup_core_master_1",
	.id = SM6125_MASTER_QUP_CORE_1,
	.channels = 1,
	.buswidth = 4,
	.mas_rpm_id = 171,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qup_core_master_1_links),
	.links = mas_qup_core_master_1_links,
};

static const u16 mas_snoc_cfg_links[] = {
	SM6125_SLAVE_SERVICE_SNOC,
};

static struct qcom_icc_node mas_snoc_cfg = {
	.name = "mas_snoc_cfg",
	.id = SM6125_MASTER_SNOC_CFG,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = 20,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_snoc_cfg_links),
	.links = mas_snoc_cfg_links,
};

static const u16 mas_anoc_snoc_links[] = {
	SM6125_SLAVE_PIMEM,
	SM6125_SLAVE_OCIMEM,
	SM6125_SLAVE_APPSS,
	SM6125_SNOC_BIMC_SLV,
	SM6125_SNOC_CNOC_SLV,
	SM6125_SLAVE_TCU,
	SM6125_SLAVE_QDSS_STM,
};

static struct qcom_icc_node mas_anoc_snoc = {
	.name = "mas_anoc_snoc",
	.id = SM6125_MASTER_ANOC_SNOC,
	.channels = 1,
	.buswidth = 16,
	.mas_rpm_id = 110,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_anoc_snoc_links),
	.links = mas_anoc_snoc_links,
};

static const u16 mas_bimc_snoc_links[] = {
	SM6125_SLAVE_PIMEM,
	SM6125_SLAVE_OCIMEM,
	SM6125_SLAVE_APPSS,
	SM6125_SNOC_CNOC_SLV,
	SM6125_SLAVE_TCU,
	SM6125_SLAVE_QDSS_STM,
};

static struct qcom_icc_node mas_bimc_snoc = {
	.name = "mas_bimc_snoc",
	.id = SM6125_BIMC_SNOC_MAS,
	.channels = 1,
	.buswidth = 8,
	.mas_rpm_id = 21,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_bimc_snoc_links),
	.links = mas_bimc_snoc_links,
};

static const u16 mas_qxm_cpp_links[] = {
	SM6125_SLAVE_SNOC_BIMC_NRT,
};

static struct qcom_icc_node mas_qxm_cpp = {
	.name = "mas_qxm_cpp",
	.id = SM6125_MASTER_CPP,
	.channels = 1,
	.buswidth = 16,
	.qos.ap_owned = true,
	.qos.qos_port = 15,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 3,
	.mas_rpm_id = 115,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_cpp_links),
	.links = mas_qxm_cpp_links,
};

static const u16 mas_qxm_jpeg_links[] = {
	SM6125_SLAVE_SNOC_BIMC_NRT,
};

static struct qcom_icc_node mas_qxm_jpeg = {
	.name = "mas_qxm_jpeg",
	.id = SM6125_MASTER_JPEG,
	.channels = 1,
	.buswidth = 16,
	.qos.ap_owned = true,
	.qos.qos_port = 4,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 1,
	.mas_rpm_id = 7,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_jpeg_links),
	.links = mas_qxm_jpeg_links,
};

static const u16 mas_qxm_mdp0_links[] = {
	SM6125_SLAVE_SNOC_BIMC_RT,
};

static struct qcom_icc_node mas_qxm_mdp0 = {
	.name = "mas_qxm_mdp0",
	.id = SM6125_MASTER_MDP_PORT0,
	.channels = 1,
	.buswidth = 16,
	.qos.ap_owned = true,
	.qos.qos_port = 5,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.qos.urg_fwd_en = true,
	.mas_rpm_id = 8,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_mdp0_links),
	.links = mas_qxm_mdp0_links,
};

static const u16 mas_qxm_pimem_links[] = {
	SM6125_SLAVE_OCIMEM,
	SM6125_SNOC_BIMC_SLV,
};

static struct qcom_icc_node mas_qxm_pimem = {
	.name = "mas_qxm_pimem",
	.id = SM6125_MASTER_PIMEM,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 20,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 113,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_pimem_links),
	.links = mas_qxm_pimem_links,
};

static const u16 mas_qxm_venus0_links[] = {
	SM6125_SLAVE_SNOC_BIMC_NRT,
};

static struct qcom_icc_node mas_qxm_venus0 = {
	.name = "mas_qxm_venus0",
	.id = SM6125_MASTER_VIDEO_P0,
	.channels = 1,
	.buswidth = 32,
	.qos.ap_owned = true,
	.qos.qos_port = 9,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.qos.urg_fwd_en = true,
	.mas_rpm_id = 9,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_venus0_links),
	.links = mas_qxm_venus0_links,
};

static const u16 mas_qxm_venus_arm9_links[] = {
	SM6125_SLAVE_SNOC_BIMC_NRT,
};

static struct qcom_icc_node mas_qxm_venus_arm9 = {
	.name = "mas_qxm_venus_arm9",
	.id = SM6125_MASTER_VIDEO_PROC,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 13,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 4,
	.qos.urg_fwd_en = true,
	.mas_rpm_id = 168,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_venus_arm9_links),
	.links = mas_qxm_venus_arm9_links,
};

static const u16 mas_qxm_vfe0_links[] = {
	SM6125_SLAVE_SNOC_BIMC_RT,
};

static struct qcom_icc_node mas_qxm_vfe0 = {
	.name = "mas_qxm_vfe0",
	.id = SM6125_MASTER_VFE0,
	.channels = 1,
	.buswidth = 16,
	.qos.ap_owned = true,
	.qos.qos_port = 10,
	.qos.qos_mode = NOC_QOS_MODE_BYPASS,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.qos.urg_fwd_en = true,
	.mas_rpm_id = 11,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_vfe0_links),
	.links = mas_qxm_vfe0_links,
};

static const u16 mas_qhm_qdss_bam_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_qhm_qdss_bam = {
	.name = "mas_qhm_qdss_bam",
	.id = SM6125_MASTER_QDSS_BAM,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.qos.qos_port = 2,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 19,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qhm_qdss_bam_links),
	.links = mas_qhm_qdss_bam_links,
};

static const u16 mas_qhm_qup0_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_qhm_qup0 = {
	.name = "mas_qhm_qup0",
	.id = SM6125_MASTER_QUP_0,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.qos.qos_port = 0,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 166,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qhm_qup0_links),
	.links = mas_qhm_qup0_links,
};

static const u16 mas_qhm_qup1_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_qhm_qup1 = {
	.name = "mas_qhm_qup1",
	.id = SM6125_MASTER_QUP_1,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.qos.qos_port = 1,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 41,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qhm_qup1_links),
	.links = mas_qhm_qup1_links,
};

static const u16 mas_qhm_spdm_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_qhm_spdm = {
	.name = "mas_qhm_spdm",
	.id = SM6125_MASTER_SPDM,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = 50,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qhm_spdm_links),
	.links = mas_qhm_spdm_links,
};

static const u16 mas_qxm_ipa_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_qxm_ipa = {
	.name = "mas_qxm_ipa",
	.id = SM6125_MASTER_IPA,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 3,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 59,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qxm_ipa_links),
	.links = mas_qxm_ipa_links,
};

static const u16 mas_xm_dap_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_xm_dap = {
	.name = "mas_xm_dap",
	.id = SM6125_MASTER_QDSS_DAP,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = 49,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_xm_dap_links),
	.links = mas_xm_dap_links,
};

static const u16 mas_xm_qdss_etr_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_xm_qdss_etr = {
	.name = "mas_xm_qdss_etr",
	.id = SM6125_MASTER_QDSS_ETR,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 12,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 31,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_xm_qdss_etr_links),
	.links = mas_xm_qdss_etr_links,
};

static const u16 mas_xm_sdc1_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_xm_sdc1 = {
	.name = "mas_xm_sdc1",
	.id = SM6125_MASTER_SDCC_1,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 17,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 33,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_xm_sdc1_links),
	.links = mas_xm_sdc1_links,
};

static const u16 mas_xm_sdc2_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_xm_sdc2 = {
	.name = "mas_xm_sdc2",
	.id = SM6125_MASTER_SDCC_2,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 23,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 35,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_xm_sdc2_links),
	.links = mas_xm_sdc2_links,
};

static const u16 mas_xm_ufs_mem_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_xm_ufs_mem = {
	.name = "mas_xm_ufs_mem",
	.id = SM6125_MASTER_UFS_MEM,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 25,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 167,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_xm_ufs_mem_links),
	.links = mas_xm_ufs_mem_links,
};

static const u16 mas_xm_usb3_0_links[] = {
	SM6125_SLAVE_ANOC_SNOC,
};

static struct qcom_icc_node mas_xm_usb3_0 = {
	.name = "mas_xm_usb3_0",
	.id = SM6125_MASTER_USB3,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.qos.qos_port = 24,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 2,
	.mas_rpm_id = 32,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_xm_usb3_0_links),
	.links = mas_xm_usb3_0_links,
};

static struct qcom_icc_node mas_qnm_gpu_qos = {
	.name = "mas_qnm_gpu_qos",
	.id = SM6125_MASTER_GRAPHICS_3D_PORT1,
	.channels = 1,
	.buswidth = 32,
	.qos.ap_owned = true,
	.qos.qos_port = 16,
	.qos.qos_mode = NOC_QOS_MODE_FIXED,
	.qos.prio_level = 0,
	.qos.areq_prio = 0,
	.mas_rpm_id = 6,
	.slv_rpm_id = -1,
};

static const u16 mas_qnm_gpu_links[] = {
	SM6125_SLAVE_GPU_CDSP_BIMC,
};

static struct qcom_icc_node mas_qnm_gpu = {
	.name = "mas_qnm_gpu",
	.id = SM6125_MASTER_GRAPHICS_3D,
	.channels = 1,
	.buswidth = 32,
	.qos.ap_owned = true,
	.mas_rpm_id = 6,
	.slv_rpm_id = -1,
	.num_links = ARRAY_SIZE(mas_qnm_gpu_links),
	.links = mas_qnm_gpu_links,
};

static struct qcom_icc_node slv_ebi = {
	.name = "slv_ebi",
	.id = SM6125_SLAVE_EBI_CH0,
	.channels = 1,
	.buswidth = 8,
	.mas_rpm_id = -1,
	.slv_rpm_id = 0,
};

static const u16 slv_bimc_snoc_links[] = {
	SM6125_BIMC_SNOC_MAS,
};

static struct qcom_icc_node slv_bimc_snoc = {
	.name = "slv_bimc_snoc",
	.id = SM6125_BIMC_SNOC_SLV,
	.channels = 1,
	.buswidth = 8,
	.mas_rpm_id = -1,
	.slv_rpm_id = 2,
	.num_links = ARRAY_SIZE(slv_bimc_snoc_links),
	.links = slv_bimc_snoc_links,
};

static struct qcom_icc_node slv_qhs_bimc_cfg = {
	.name = "slv_qhs_bimc_cfg",
	.id = SM6125_SLAVE_BIMC_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 56,
};

static struct qcom_icc_node slv_qhs_camera_nrt_throttle_cfg = {
	.name = "slv_qhs_camera_nrt_throttle_cfg",
	.id = SM6125_SLAVE_CAMERA_NRT_THROTTLE_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 271,
};

static struct qcom_icc_node slv_qhs_camera_rt_throttle_cfg = {
	.name = "slv_qhs_camera_rt_throttle_cfg",
	.id = SM6125_SLAVE_CAMERA_RT_THROTTLE_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 279,
};

static struct qcom_icc_node slv_qhs_camera_ss_cfg = {
	.name = "slv_qhs_camera_ss_cfg",
	.id = SM6125_SLAVE_CAMERA_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 3,
};

static struct qcom_icc_node slv_qhs_cdsp_throttle_cfg = {
	.name = "slv_qhs_cdsp_throttle_cfg",
	.id = SM6125_SLAVE_CDSP_THROTTLE_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 272,
};

static struct qcom_icc_node slv_qhs_clk_ctl = {
	.name = "slv_qhs_clk_ctl",
	.id = SM6125_SLAVE_CLK_CTL,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 47,
};

static struct qcom_icc_node slv_qhs_crypto0_cfg = {
	.name = "slv_qhs_crypto0_cfg",
	.id = SM6125_SLAVE_CRYPTO_0_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 52,
};

static struct qcom_icc_node slv_qhs_display_throttle_cfg = {
	.name = "slv_qhs_display_throttle_cfg",
	.id = SM6125_SLAVE_DISPLAY_THROTTLE_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 156,
};

static struct qcom_icc_node slv_qhs_gpu_cfg = {
	.name = "slv_qhs_gpu_cfg",
	.id = SM6125_SLAVE_GPU_CFG,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 275,
};

static struct qcom_icc_node slv_qhs_imem_cfg = {
	.name = "slv_qhs_imem_cfg",
	.id = SM6125_SLAVE_IMEM_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 54,
};

static struct qcom_icc_node slv_qhs_ipa_cfg = {
	.name = "slv_qhs_ipa_cfg",
	.id = SM6125_SLAVE_IPA_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 183,
};

static struct qcom_icc_node slv_qhs_lpass = {
	.name = "slv_qhs_lpass",
	.id = SM6125_SLAVE_LPASS,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 21,
};

static struct qcom_icc_node slv_qhs_mesg_ram = {
	.name = "slv_qhs_mesg_ram",
	.id = SM6125_SLAVE_MESSAGE_RAM,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 55,
};

static struct qcom_icc_node slv_qhs_pdm = {
	.name = "slv_qhs_pdm",
	.id = SM6125_SLAVE_PDM,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 41,
};

static struct qcom_icc_node slv_qhs_pimem_cfg = {
	.name = "slv_qhs_pimem_cfg",
	.id = SM6125_SLAVE_PIMEM_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 167,
};

static struct qcom_icc_node slv_qhs_pmic_arb = {
	.name = "slv_qhs_pmic_arb",
	.id = SM6125_SLAVE_PMIC_ARB,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 59,
};

static struct qcom_icc_node slv_qhs_prng = {
	.name = "slv_qhs_prng",
	.id = SM6125_SLAVE_PRNG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 44,
};

static struct qcom_icc_node slv_qhs_qdss_cfg = {
	.name = "slv_qhs_qdss_cfg",
	.id = SM6125_SLAVE_QDSS_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 63,
};

static struct qcom_icc_node slv_qhs_qm_cfg = {
	.name = "slv_qhs_qm_cfg",
	.id = SM6125_SLAVE_QM_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 212,
};

static struct qcom_icc_node slv_qhs_qm_mpu_cfg = {
	.name = "slv_qhs_qm_mpu_cfg",
	.id = SM6125_SLAVE_QM_MPU_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 232,
};

static struct qcom_icc_node slv_qhs_qup0 = {
	.name = "slv_qhs_qup0",
	.id = SM6125_SLAVE_QUP_0,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 261,
};

static struct qcom_icc_node slv_qhs_qup1 = {
	.name = "slv_qhs_qup1",
	.id = SM6125_SLAVE_QUP_1,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 39,
};

static struct qcom_icc_node slv_qhs_sdc1 = {
	.name = "slv_qhs_sdc1",
	.id = SM6125_SLAVE_SDCC_1,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 31,
};

static struct qcom_icc_node slv_qhs_sdc2 = {
	.name = "slv_qhs_sdc2",
	.id = SM6125_SLAVE_SDCC_2,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 33,
};

static const u16 slv_snoc_cfg_links[] = {
	SM6125_MASTER_SNOC_CFG,
};

static struct qcom_icc_node slv_snoc_cfg = {
	.name = "slv_snoc_cfg",
	.id = SM6125_SLAVE_SNOC_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 70,
	.num_links = ARRAY_SIZE(slv_snoc_cfg_links),
	.links = slv_snoc_cfg_links,
};

static struct qcom_icc_node slv_qhs_tcsr = {
	.name = "slv_qhs_tcsr",
	.id = SM6125_SLAVE_TCSR,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 50,
};

static struct qcom_icc_node slv_qhs_tlmm_east = {
	.name = "slv_qhs_tlmm_east",
	.id = SM6125_SLAVE_TLMM_EAST,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 213,
};

static struct qcom_icc_node slv_qhs_tlmm_south = {
	.name = "slv_qhs_tlmm_south",
	.id = SM6125_SLAVE_TLMM_SOUTH,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 217,
};

static struct qcom_icc_node slv_qhs_tlmm_west = {
	.name = "slv_qhs_tlmm_west",
	.id = SM6125_SLAVE_TLMM_WEST,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 215,
};

static struct qcom_icc_node slv_qhs_ufs_mem_cfg = {
	.name = "slv_qhs_ufs_mem_cfg",
	.id = SM6125_SLAVE_UFS_MEM_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 262,
};

static struct qcom_icc_node slv_qhs_usb3 = {
	.name = "slv_qhs_usb3",
	.id = SM6125_SLAVE_USB3,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 22,
};

static struct qcom_icc_node slv_qhs_venus_cfg = {
	.name = "slv_qhs_venus_cfg",
	.id = SM6125_SLAVE_VENUS_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 10,
};

static struct qcom_icc_node slv_qhs_venus_throttle_cfg = {
	.name = "slv_qhs_venus_throttle_cfg",
	.id = SM6125_SLAVE_VENUS_THROTTLE_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 178,
};

static struct qcom_icc_node slv_qhs_vsense_ctrl_cfg = {
	.name = "slv_qhs_vsense_ctrl_cfg",
	.id = SM6125_SLAVE_VSENSE_CTRL_CFG,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 263,
};

static struct qcom_icc_node slv_srvc_cnoc = {
	.name = "slv_srvc_cnoc",
	.id = SM6125_SLAVE_SERVICE_CNOC,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 76,
};

static struct qcom_icc_node slv_qup_core_slave_0 = {
	.name = "slv_qup_core_slave_0",
	.id = SM6125_SLAVE_QUP_CORE_0,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 264,
};

static struct qcom_icc_node slv_qup_core_slave_1 = {
	.name = "slv_qup_core_slave_1",
	.id = SM6125_SLAVE_QUP_CORE_1,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 265,
};

static struct qcom_icc_node slv_qhs_apss = {
	.name = "slv_qhs_apss",
	.id = SM6125_SLAVE_APPSS,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 20,
};

static const u16 slv_snoc_bimc_nrt_links[] = {
	SM6125_MASTER_SNOC_BIMC_NRT,
};

static struct qcom_icc_node slv_snoc_bimc_nrt = {
	.name = "slv_snoc_bimc_nrt",
	.id = SM6125_SLAVE_SNOC_BIMC_NRT,
	.channels = 1,
	.buswidth = 16,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 259,
	.num_links = ARRAY_SIZE(slv_snoc_bimc_nrt_links),
	.links = slv_snoc_bimc_nrt_links,
};

static const u16 slv_snoc_bimc_rt_links[] = {
	SM6125_MASTER_SNOC_BIMC_RT,
};

static struct qcom_icc_node slv_snoc_bimc_rt = {
	.name = "slv_snoc_bimc_rt",
	.id = SM6125_SLAVE_SNOC_BIMC_RT,
	.channels = 1,
	.buswidth = 16,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 260,
	.num_links = ARRAY_SIZE(slv_snoc_bimc_rt_links),
	.links = slv_snoc_bimc_rt_links,
};

static const u16 slv_snoc_cnoc_links[] = {
	SM6125_SNOC_CNOC_MAS,
};

static struct qcom_icc_node slv_snoc_cnoc = {
	.name = "slv_snoc_cnoc",
	.id = SM6125_SNOC_CNOC_SLV,
	.channels = 1,
	.buswidth = 8,
	.mas_rpm_id = -1,
	.slv_rpm_id = 25,
	.num_links = ARRAY_SIZE(slv_snoc_cnoc_links),
	.links = slv_snoc_cnoc_links,
};

static struct qcom_icc_node slv_qxs_imem = {
	.name = "slv_qxs_imem",
	.id = SM6125_SLAVE_OCIMEM,
	.channels = 1,
	.buswidth = 8,
	.mas_rpm_id = -1,
	.slv_rpm_id = 26,
};

static struct qcom_icc_node slv_qxs_pimem = {
	.name = "slv_qxs_pimem",
	.id = SM6125_SLAVE_PIMEM,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 166,
};

static const u16 slv_snoc_bimc_links[] = {
	SM6125_SNOC_BIMC_MAS,
};

static struct qcom_icc_node slv_snoc_bimc = {
	.name = "slv_snoc_bimc",
	.id = SM6125_SNOC_BIMC_SLV,
	.channels = 1,
	.buswidth = 16,
	.mas_rpm_id = -1,
	.slv_rpm_id = 24,
	.num_links = ARRAY_SIZE(slv_snoc_bimc_links),
	.links = slv_snoc_bimc_links,
};

static struct qcom_icc_node slv_srvc_snoc = {
	.name = "slv_srvc_snoc",
	.id = SM6125_SLAVE_SERVICE_SNOC,
	.channels = 1,
	.buswidth = 4,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 29,
};

static struct qcom_icc_node slv_xs_qdss_stm = {
	.name = "slv_xs_qdss_stm",
	.id = SM6125_SLAVE_QDSS_STM,
	.channels = 1,
	.buswidth = 4,
	.mas_rpm_id = -1,
	.slv_rpm_id = 30,
};

static struct qcom_icc_node slv_xs_sys_tcu_cfg = {
	.name = "slv_xs_sys_tcu_cfg",
	.id = SM6125_SLAVE_TCU,
	.channels = 1,
	.buswidth = 8,
	.qos.ap_owned = true,
	.mas_rpm_id = -1,
	.slv_rpm_id = 133,
};

static const u16 slv_anoc_snoc_links[] = {
	SM6125_MASTER_ANOC_SNOC,
};

static struct qcom_icc_node slv_anoc_snoc = {
	.name = "slv_anoc_snoc",
	.id = SM6125_SLAVE_ANOC_SNOC,
	.channels = 1,
	.buswidth = 16,
	.mas_rpm_id = -1,
	.slv_rpm_id = 141,
	.num_links = ARRAY_SIZE(slv_anoc_snoc_links),
	.links = slv_anoc_snoc_links,
};

static const u16 slv_gpu_cdsp_bimc_links[] = {
	SM6125_MASTER_GPU_CDSP_PROC,
};

static struct qcom_icc_node slv_gpu_cdsp_bimc = {
	.name = "slv_gpu_cdsp_bimc",
	.id = SM6125_SLAVE_GPU_CDSP_BIMC,
	.channels = 1,
	.buswidth = 32,
	.mas_rpm_id = -1,
	.slv_rpm_id = 266,
	.num_links = ARRAY_SIZE(slv_gpu_cdsp_bimc_links),
	.links = slv_gpu_cdsp_bimc_links,
};

static struct qcom_icc_node * const bimc_nodes[] = {
	[MASTER_AMPSS_M0] = &mas_apps_proc,
	[MASTER_SNOC_BIMC_RT] = &mas_snoc_bimc_rt,
	[MASTER_SNOC_BIMC_NRT] = &mas_snoc_bimc_nrt,
	[SNOC_BIMC_MAS] = &mas_snoc_bimc,
	[MASTER_GPU_CDSP_PROC] = &mas_gpu_cdsp_bimc,
	[MASTER_TCU_0] = &mas_tcu_0,
	[MASTER_GRAPHICS_3D] = &mas_qnm_gpu,
	[SLAVE_EBI_CH0] = &slv_ebi,
	[BIMC_SNOC_SLV] = &slv_bimc_snoc,
	[SLAVE_GPU_CDSP_BIMC] = &slv_gpu_cdsp_bimc,
};

static struct qcom_icc_node * const config_noc_nodes[] = {
	[SNOC_CNOC_MAS] = &mas_snoc_cnoc,
	[SLAVE_BIMC_CFG] = &slv_qhs_bimc_cfg,
	[SLAVE_CAMERA_NRT_THROTTLE_CFG] = &slv_qhs_camera_nrt_throttle_cfg,
	[SLAVE_CAMERA_RT_THROTTLE_CFG] = &slv_qhs_camera_rt_throttle_cfg,
	[SLAVE_CAMERA_CFG] = &slv_qhs_camera_ss_cfg,
	[SLAVE_CDSP_THROTTLE_CFG] = &slv_qhs_cdsp_throttle_cfg,
	[SLAVE_CLK_CTL] = &slv_qhs_clk_ctl,
	[SLAVE_CRYPTO_0_CFG] = &slv_qhs_crypto0_cfg,
	[SLAVE_DISPLAY_THROTTLE_CFG] = &slv_qhs_display_throttle_cfg,
	[SLAVE_GPU_CFG] = &slv_qhs_gpu_cfg,
	[SLAVE_IMEM_CFG] = &slv_qhs_imem_cfg,
	[SLAVE_IPA_CFG] = &slv_qhs_ipa_cfg,
	[SLAVE_LPASS] = &slv_qhs_lpass,
	[SLAVE_MESSAGE_RAM] = &slv_qhs_mesg_ram,
	[SLAVE_PDM] = &slv_qhs_pdm,
	[SLAVE_PIMEM_CFG] = &slv_qhs_pimem_cfg,
	[SLAVE_PMIC_ARB] = &slv_qhs_pmic_arb,
	[SLAVE_PRNG] = &slv_qhs_prng,
	[SLAVE_QDSS_CFG] = &slv_qhs_qdss_cfg,
	[SLAVE_QM_CFG] = &slv_qhs_qm_cfg,
	[SLAVE_QM_MPU_CFG] = &slv_qhs_qm_mpu_cfg,
	[SLAVE_QUP_0] = &slv_qhs_qup0,
	[SLAVE_QUP_1] = &slv_qhs_qup1,
	[SLAVE_SDCC_1] = &slv_qhs_sdc1,
	[SLAVE_SDCC_2] = &slv_qhs_sdc2,
	[SLAVE_SNOC_CFG] = &slv_snoc_cfg,
	[SLAVE_TCSR] = &slv_qhs_tcsr,
	[SLAVE_TLMM_EAST] = &slv_qhs_tlmm_east,
	[SLAVE_TLMM_SOUTH] = &slv_qhs_tlmm_south,
	[SLAVE_TLMM_WEST] = &slv_qhs_tlmm_west,
	[SLAVE_UFS_MEM_CFG] = &slv_qhs_ufs_mem_cfg,
	[SLAVE_USB3] = &slv_qhs_usb3,
	[SLAVE_VENUS_CFG] = &slv_qhs_venus_cfg,
	[SLAVE_VENUS_THROTTLE_CFG] = &slv_qhs_venus_throttle_cfg,
	[SLAVE_VSENSE_CTRL_CFG] = &slv_qhs_vsense_ctrl_cfg,
	[SLAVE_SERVICE_CNOC] = &slv_srvc_cnoc,
};

static struct qcom_icc_node * const sys_noc_nodes[] = {
	[MASTER_CRYPTO_CORE0] = &mas_crypto_c0,
	[MASTER_SNOC_CFG] = &mas_snoc_cfg,
	[MASTER_ANOC_SNOC] = &mas_anoc_snoc,
	[BIMC_SNOC_MAS] = &mas_bimc_snoc,
	[MASTER_PIMEM] = &mas_qxm_pimem,
	[MASTER_QDSS_BAM] = &mas_qhm_qdss_bam,
	[MASTER_QUP_0] = &mas_qhm_qup0,
	[MASTER_QUP_1] = &mas_qhm_qup1,
	[MASTER_SPDM] = &mas_qhm_spdm,
	[MASTER_IPA] = &mas_qxm_ipa,
	[MASTER_QDSS_DAP] = &mas_xm_dap,
	[MASTER_QDSS_ETR] = &mas_xm_qdss_etr,
	[MASTER_SDCC_1] = &mas_xm_sdc1,
	[MASTER_SDCC_2] = &mas_xm_sdc2,
	[MASTER_UFS_MEM] = &mas_xm_ufs_mem,
	[MASTER_USB3] = &mas_xm_usb3_0,
	[MASTER_GRAPHICS_3D_PORT1] = &mas_qnm_gpu_qos,
	[SLAVE_APPSS] = &slv_qhs_apss,
	[SNOC_CNOC_SLV] = &slv_snoc_cnoc,
	[SLAVE_OCIMEM] = &slv_qxs_imem,
	[SLAVE_PIMEM] = &slv_qxs_pimem,
	[SNOC_BIMC_SLV] = &slv_snoc_bimc,
	[SLAVE_SERVICE_SNOC] = &slv_srvc_snoc,
	[SLAVE_QDSS_STM] = &slv_xs_qdss_stm,
	[SLAVE_TCU] = &slv_xs_sys_tcu_cfg,
	[SLAVE_ANOC_SNOC] = &slv_anoc_snoc,
};

static struct qcom_icc_node * const clk_virt_nodes[] = {
	[MASTER_QUP_CORE_0] = &mas_qup_core_master_0,
	[MASTER_QUP_CORE_1] = &mas_qup_core_master_1,
	[SLAVE_QUP_CORE_0] = &slv_qup_core_slave_0,
	[SLAVE_QUP_CORE_1] = &slv_qup_core_slave_1,
};

static struct qcom_icc_node * const mmnrt_virt_nodes[] = {
	[MASTER_CPP] = &mas_qxm_cpp,
	[MASTER_JPEG] = &mas_qxm_jpeg,
	[MASTER_VIDEO_P0] = &mas_qxm_venus0,
	[MASTER_VIDEO_PROC] = &mas_qxm_venus_arm9,
	[SLAVE_SNOC_BIMC_NRT] = &slv_snoc_bimc_nrt,
};

static struct qcom_icc_node * const mmrt_virt_nodes[] = {
	[MASTER_MDP_PORT0] = &mas_qxm_mdp0,
	[MASTER_VFE0] = &mas_qxm_vfe0,
	[SLAVE_SNOC_BIMC_RT] = &slv_snoc_bimc_rt,
};

static const struct regmap_config bimc_regmap_config = {
	.reg_bits	= 32,
	.reg_stride	= 4,
	.val_bits	= 32,
	.max_register	= 0x7fffc,
	.fast_io	= true,
};

static const struct regmap_config cnoc_regmap_config = {
	.reg_bits	= 32,
	.reg_stride	= 4,
	.val_bits	= 32,
	.max_register	= 0x81fc,
	.fast_io	= true,
};

static const struct regmap_config sys_noc_regmap_config = {
	.reg_bits	= 32,
	.reg_stride	= 4,
	.val_bits	= 32,
	.max_register	= 0x601fc,
	.fast_io	= true,
};

static const struct qcom_icc_desc sm6125_bimc = {
	.type = QCOM_ICC_BIMC,
	.nodes = bimc_nodes,
	.num_nodes = ARRAY_SIZE(bimc_nodes),
	.regmap_cfg = &bimc_regmap_config,
	.bus_clk_desc = &bimc_clk,
	.keep_alive = true,
	.qos_offset = 0x8000,
	.ab_coeff = 153,
};

static const struct qcom_icc_desc sm6125_config_noc = {
	.type = QCOM_ICC_QNOC,
	.nodes = config_noc_nodes,
	.num_nodes = ARRAY_SIZE(config_noc_nodes),
	.regmap_cfg = &cnoc_regmap_config,
	.intf_clocks = config_noc_intf_clocks,
	.num_intf_clocks = ARRAY_SIZE(config_noc_intf_clocks),
	.bus_clk_desc = &bus_1_clk,
	.keep_alive = true,
};

static const struct qcom_icc_desc sm6125_sys_noc = {
	.type = QCOM_ICC_QNOC,
	.nodes = sys_noc_nodes,
	.num_nodes = ARRAY_SIZE(sys_noc_nodes),
	.regmap_cfg = &sys_noc_regmap_config,
	.intf_clocks = sys_noc_intf_clocks,
	.num_intf_clocks = ARRAY_SIZE(sys_noc_intf_clocks),
	.bus_clk_desc = &bus_2_clk,
	.keep_alive = true,
	.qos_offset = 0x15000,
};

static const struct qcom_icc_desc sm6125_clk_virt = {
	.type = QCOM_ICC_QNOC,
	.nodes = clk_virt_nodes,
	.num_nodes = ARRAY_SIZE(clk_virt_nodes),
	.regmap_cfg = &sys_noc_regmap_config,
	.bus_clk_desc = &qup_clk,
	.keep_alive = true,
};

static const struct qcom_icc_desc sm6125_mmnrt_virt = {
	.type = QCOM_ICC_QNOC,
	.nodes = mmnrt_virt_nodes,
	.num_nodes = ARRAY_SIZE(mmnrt_virt_nodes),
	.regmap_cfg = &sys_noc_regmap_config,
	.bus_clk_desc = &mmaxi_0_clk,
	.keep_alive = true,
	.qos_offset = 0x15000,
	.ab_coeff = 142,
};

static const struct qcom_icc_desc sm6125_mmrt_virt = {
	.type = QCOM_ICC_QNOC,
	.nodes = mmrt_virt_nodes,
	.num_nodes = ARRAY_SIZE(mmrt_virt_nodes),
	.regmap_cfg = &sys_noc_regmap_config,
	.bus_clk_desc = &mmaxi_1_clk,
	.keep_alive = true,
	.qos_offset = 0x15000,
	.ab_coeff = 139,
};

static const struct of_device_id qnoc_of_match[] = {
	{ .compatible = "qcom,sm6125-bimc", .data = &sm6125_bimc },
	{ .compatible = "qcom,sm6125-clk-virt", .data = &sm6125_clk_virt },
	{ .compatible = "qcom,sm6125-cnoc", .data = &sm6125_config_noc },
	{ .compatible = "qcom,sm6125-mmnrt-virt", .data = &sm6125_mmnrt_virt },
	{ .compatible = "qcom,sm6125-mmrt-virt", .data = &sm6125_mmrt_virt },
	{ .compatible = "qcom,sm6125-snoc", .data = &sm6125_sys_noc },
	{ }
};
MODULE_DEVICE_TABLE(of, qnoc_of_match);

static struct platform_driver qnoc_driver = {
	.probe = qnoc_probe,
	.remove = qnoc_remove,
	.driver = {
		.name = "qnoc-sm6125",
		.of_match_table = qnoc_of_match,
		.sync_state = icc_sync_state,
	},
};

static int __init qnoc_driver_init(void)
{
	return platform_driver_register(&qnoc_driver);
}
core_initcall(qnoc_driver_init);

static void __exit qnoc_driver_exit(void)
{
	platform_driver_unregister(&qnoc_driver);
}
module_exit(qnoc_driver_exit);

MODULE_DESCRIPTION("SM6125 NoC driver");
MODULE_LICENSE("GPL");
