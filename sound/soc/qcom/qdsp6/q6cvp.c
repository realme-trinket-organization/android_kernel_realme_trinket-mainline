// SPDX-License-Identifier: GPL-2.0
// Copyright (c) 2012-2017, The Linux Foundation. All rights reserved.
// Copyright (c) 2020, Stephan Gerhold

#include <linux/module.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/soc/qcom/apr.h>
#include "q6cvp.h"
#include "q6voice-common.h"

#define VSS_IVOCPROC_DIRECTION_RX	0
#define VSS_IVOCPROC_DIRECTION_TX	1
#define VSS_IVOCPROC_DIRECTION_RX_TX	2

#define VSS_IVOCPROC_PORT_ID_NONE	0xFFFF

#define VSS_IVOCPROC_TOPOLOGY_ID_NONE			0x00010F70
#define VSS_IVOCPROC_TOPOLOGY_ID_TX_SM_ECNS		0x00010F71
#define VSS_IVOCPROC_TOPOLOGY_ID_TX_SM_ECNS_V2		0x00010F89
#define VSS_IVOCPROC_TOPOLOGY_ID_TX_DM_FLUENCE		0x00010F72

#define VSS_IVOCPROC_TOPOLOGY_ID_RX_DEFAULT		0x00010F77

#define VSS_IVOCPROC_VOCPROC_MODE_EC_INT_MIXING		0x00010F7C
#define VSS_IVOCPROC_VOCPROC_MODE_EC_EXT_MIXING		0x00010F7D

#define VSS_ICOMMON_CAL_NETWORK_ID_NONE			0x0001135E

#define VSS_IVOCPROC_CMD_ENABLE				0x000100C6
#define VSS_IVOCPROC_CMD_DISABLE			0x000110E1

#define VSS_IVOCPROC_CMD_CREATE_FULL_CONTROL_SESSION_V3	0x00013169
#define VSS_IVOCPROC_CMD_TOPOLOGY_COMMIT		0x00013198

#define VSS_IVOCPROC_CMD_REGISTER_DEVICE_CONFIG		0x00011371
#define VSS_IVOCPROC_CMD_DEREGISTER_DEVICE_CONFIG	0x00011372
#define VSS_IVOCPROC_CMD_REGISTER_CALIBRATION_DATA_V2	0x00011373
#define VSS_IVOCPROC_CMD_DEREGISTER_CALIBRATION_DATA	0x00011276
#define VSS_IVOCPROC_CMD_REGISTER_VOL_CALIBRATION_DATA	0x00011374
#define VSS_IVOCPROC_CMD_DEREGISTER_VOL_CALIBRATION_DATA	0x00011375

#define VSS_IVOLUME_CMD_SET_STEP			0x000112C2
#define VSS_ICOMMON_CMD_SET_PARAM_V2			0x0001133D

#define VSS_MODULE_CVD_GENERIC				0x0001316E
#define VSS_PARAM_TX_PORT_ENDPOINT_MEDIA_INFO		0x00013253
#define VSS_PARAM_RX_PORT_ENDPOINT_MEDIA_INFO		0x00013254
#define VSS_PARAM_VOCPROC_TX_CHANNEL_INFO		0x0001328E
#define VSS_PARAM_VOCPROC_RX_CHANNEL_INFO		0x0001328F
#define VSS_PARAM_VOCPROC_EC_REF_CHANNEL_INFO		0x00013290

/* The converter between the vocproc's mono output and the port */
#define AUDPROC_MODULE_ID_MFC				0x00010912
#define AUDPROC_PARAM_ID_MFC_OUTPUT_MEDIA_FORMAT	0x00010913
#define AUDPROC_CHMIXER_PARAM_ID_COEFF			0x00010342

#define VSS_NUM_CHANNELS_MAX				32
#define PCM_CHANNEL_FL					1
#define PCM_CHANNEL_FR					2
#define PCM_CHANNEL_FC					3
#define GAIN_Q14_UNITY					(1 << 14)

/*
 * The format of the ports on either side of the vocproc, as the machine
 * driver's back end fixup sets them: the mic's is mono, the output's stereo
 * for the headphones.
 */
#define Q6CVP_RATE					48000
#define Q6CVP_BITS					16
#define Q6CVP_TX_CHANNELS				1
#define Q6CVP_RX_CHANNELS				2
#define VSS_IVOLUME_DIRECTION_RX			1

struct vss_ivocproc_cmd_register_device_config_cmd {
	struct apr_hdr hdr;

	u32 mem_handle;
	u64 mem_address;
	u32 mem_size;
} __packed;

/* Both the vocproc and the volume calibration tables */
struct vss_ivocproc_cmd_register_calibration_data_cmd {
	struct apr_hdr hdr;

	u32 cal_mem_handle;
	u64 cal_mem_address;
	u32 cal_mem_size;
	/* The table's columns, in the order the table has them */
	u8 column_info[Q6VOICE_COL_INFO_MAX];
} __packed;

struct vss_ivolume_cmd_set_step_cmd {
	struct apr_hdr hdr;

	u16 direction;
	/* Step, matched against the volume calibration table */
	u32 value;
	u16 ramp_duration_ms;
} __packed;

/* A parameter carried in the command itself, not in shared memory */
struct vss_icommon_cmd_set_param_cmd {
	struct apr_hdr hdr;

	u32 mem_handle;		/* 0: in the command */
	u64 mem_address;
	u32 mem_size;

	u32 module_id;
	u32 param_id;
	u16 param_size;
	u16 reserved;
	u8 data[];
} __packed;

struct vss_param_vocproc_dev_channel_info {
	u32 num_channels;
	u32 bits_per_sample;
	u8 channel_mapping[VSS_NUM_CHANNELS_MAX];
} __packed;

struct vss_param_endpoint_media_format_info {
	u32 port_id;
	u16 num_channels;
	u16 bits_per_sample;
	u32 sample_rate;
	u8 channel_mapping[VSS_NUM_CHANNELS_MAX];
} __packed;

/* One input channel to two outputs */
struct vss_param_channel_mixer_info {
	u32 index;
	u16 num_output_channels;
	u16 num_input_channels;
	u16 out_channel_map[2];
	u16 in_channel_map[1];
	u16 channel_weight_coeff[2][1];
	u16 reserved;
} __packed;

struct vss_param_mfc_config_info {
	u32 sample_rate;
	u16 bits_per_sample;
	u16 num_channels;
	u16 channel_type[VSS_NUM_CHANNELS_MAX];
} __packed;

/* The same parameters in the V2 and V3 commands; V3 waits for a commit */
struct vss_ivocproc_cmd_create_full_control_session_v2_cmd {
	struct apr_hdr hdr;

	/*
	 * Vocproc direction. The supported values:
	 * VSS_IVOCPROC_DIRECTION_RX
	 * VSS_IVOCPROC_DIRECTION_TX
	 * VSS_IVOCPROC_DIRECTION_RX_TX
	 */
	u16 direction;

	/*
	 * Tx device port ID to which the vocproc connects. If a port ID is
	 * not being supplied, set this to #VSS_IVOCPROC_PORT_ID_NONE.
	 */
	u16 tx_port_id;

	/*
	 * Tx path topology ID. If a topology ID is not being supplied, set
	 * this to #VSS_IVOCPROC_TOPOLOGY_ID_NONE.
	 */
	u32 tx_topology_id;

	/*
	 * Rx device port ID to which the vocproc connects. If a port ID is
	 * not being supplied, set this to #VSS_IVOCPROC_PORT_ID_NONE.
	 */
	u16 rx_port_id;

	/*
	 * Rx path topology ID. If a topology ID is not being supplied, set
	 * this to #VSS_IVOCPROC_TOPOLOGY_ID_NONE.
	 */
	u32 rx_topology_id;

	/* Voice calibration profile ID. */
	u32 profile_id;

	/*
	 * Vocproc mode. The supported values:
	 * VSS_IVOCPROC_VOCPROC_MODE_EC_INT_MIXING
	 * VSS_IVOCPROC_VOCPROC_MODE_EC_EXT_MIXING
	 */
	u32 vocproc_mode;

	/*
	 * Port ID to which the vocproc connects for receiving echo
	 * cancellation reference signal. If a port ID is not being supplied,
	 * set this to #VSS_IVOCPROC_PORT_ID_NONE. This parameter value is
	 * ignored when the vocproc_mode parameter is set to
	 * VSS_IVOCPROC_VOCPROC_MODE_EC_INT_MIXING.
	 */
	u16 ec_ref_port_id;

	/*
	 * Session name string used to identify a session that can be shared
	 * with passive controllers (optional).
	 */
	char name[20];
} __packed;

/*
 * Topologies 0 take the generic single-mic noise suppression (TX) and the
 * default RX topology.
 */
struct q6voice_session *q6cvp_session_create(enum q6voice_path_type path,
					     u16 tx_port, u16 rx_port,
					     u32 tx_topology, u32 rx_topology)
{
	struct vss_ivocproc_cmd_create_full_control_session_v2_cmd cmd = {};

	cmd.hdr.pkt_size = sizeof(cmd);
	cmd.hdr.opcode = VSS_IVOCPROC_CMD_CREATE_FULL_CONTROL_SESSION_V3;

	/* the SM6125 DSP takes SM_ECNS but sends no audio through it */
	cmd.tx_topology_id = tx_topology ?: VSS_IVOCPROC_TOPOLOGY_ID_TX_SM_ECNS_V2;
	cmd.rx_topology_id = rx_topology ?: VSS_IVOCPROC_TOPOLOGY_ID_RX_DEFAULT;

	cmd.direction = VSS_IVOCPROC_DIRECTION_RX_TX;
	cmd.tx_port_id = tx_port;
	cmd.rx_port_id = rx_port;
	cmd.profile_id = VSS_ICOMMON_CAL_NETWORK_ID_NONE;
	cmd.vocproc_mode = VSS_IVOCPROC_VOCPROC_MODE_EC_INT_MIXING;
	cmd.ec_ref_port_id = VSS_IVOCPROC_PORT_ID_NONE;

	return q6voice_session_create(Q6VOICE_SERVICE_CVP, path, &cmd.hdr);
}
EXPORT_SYMBOL_GPL(q6cvp_session_create);

int q6cvp_enable(struct q6voice_session *cvp, bool state)
{
	struct apr_pkt cmd;

	cmd.hdr.pkt_size = APR_HDR_SIZE;
	cmd.hdr.opcode = state ? VSS_IVOCPROC_CMD_ENABLE : VSS_IVOCPROC_CMD_DISABLE;

	return q6voice_common_send(cvp, &cmd.hdr);
}
EXPORT_SYMBOL_GPL(q6cvp_enable);

int q6cvp_register_dev_cfg(struct q6voice_session *cvp, u32 handle, u64 addr,
			   u32 size)
{
	struct vss_ivocproc_cmd_register_device_config_cmd cmd;

	cmd.hdr.pkt_size = sizeof(cmd);
	cmd.hdr.opcode = VSS_IVOCPROC_CMD_REGISTER_DEVICE_CONFIG;
	cmd.mem_handle = handle;
	cmd.mem_address = addr;
	cmd.mem_size = size;

	return q6voice_common_send(cvp, &cmd.hdr);
}
EXPORT_SYMBOL_GPL(q6cvp_register_dev_cfg);

static int q6cvp_register_table(struct q6voice_session *cvp, u32 opcode,
				u32 handle, u64 addr, u32 size,
				const void *col, u32 col_size)
{
	struct vss_ivocproc_cmd_register_calibration_data_cmd cmd = {};

	if (col_size > sizeof(cmd.column_info))
		return -EINVAL;

	cmd.hdr.pkt_size = sizeof(cmd);
	cmd.hdr.opcode = opcode;
	cmd.cal_mem_handle = handle;
	cmd.cal_mem_address = addr;
	cmd.cal_mem_size = size;
	memcpy(cmd.column_info, col, col_size);

	return q6voice_common_send(cvp, &cmd.hdr);
}

int q6cvp_register_cal(struct q6voice_session *cvp, u32 handle, u64 addr,
		       u32 size, const void *col, u32 col_size)
{
	return q6cvp_register_table(cvp, VSS_IVOCPROC_CMD_REGISTER_CALIBRATION_DATA_V2,
				    handle, addr, size, col, col_size);
}
EXPORT_SYMBOL_GPL(q6cvp_register_cal);

int q6cvp_register_vol_cal(struct q6voice_session *cvp, u32 handle, u64 addr,
			   u32 size, const void *col, u32 col_size)
{
	return q6cvp_register_table(cvp, VSS_IVOCPROC_CMD_REGISTER_VOL_CALIBRATION_DATA,
				    handle, addr, size, col, col_size);
}
EXPORT_SYMBOL_GPL(q6cvp_register_vol_cal);

static int q6cvp_send_simple(struct q6voice_session *cvp, u32 opcode)
{
	struct apr_pkt cmd;

	cmd.hdr.pkt_size = APR_HDR_SIZE;
	cmd.hdr.opcode = opcode;

	return q6voice_common_send(cvp, &cmd.hdr);
}

static int q6cvp_set_param(struct q6voice_session *cvp, u32 module_id,
			   u32 param_id, const void *data, u16 size)
{
	struct vss_icommon_cmd_set_param_cmd *cmd __free(kfree) =
		kzalloc(struct_size(cmd, data, size), GFP_KERNEL);

	if (!cmd)
		return -ENOMEM;

	cmd->hdr.pkt_size = struct_size(cmd, data, size);
	cmd->hdr.opcode = VSS_ICOMMON_CMD_SET_PARAM_V2;
	/* the parameter's header and data */
	cmd->mem_size = sizeof(*cmd) -
			offsetof(struct vss_icommon_cmd_set_param_cmd, module_id) +
			size;
	cmd->module_id = module_id;
	cmd->param_id = param_id;
	cmd->param_size = size;
	memcpy(cmd->data, data, size);

	return q6voice_common_send(cvp, &cmd->hdr);
}

static void q6cvp_channel_map(u8 *map, unsigned int channels)
{
	if (channels == 1) {
		map[0] = PCM_CHANNEL_FC;
	} else {
		map[0] = PCM_CHANNEL_FL;
		map[1] = PCM_CHANNEL_FR;
	}
}

static int q6cvp_set_channels(struct q6voice_session *cvp, u32 param_id,
			      unsigned int channels)
{
	struct vss_param_vocproc_dev_channel_info info = {
		.num_channels = channels,
		.bits_per_sample = Q6CVP_BITS,
	};

	q6cvp_channel_map(info.channel_mapping, channels);

	return q6cvp_set_param(cvp, VSS_MODULE_CVD_GENERIC, param_id, &info,
			       sizeof(info));
}

static int q6cvp_set_media_format(struct q6voice_session *cvp, u32 param_id,
				  u16 port, unsigned int channels)
{
	struct vss_param_endpoint_media_format_info info = {
		.port_id = port,
		.num_channels = channels,
		.bits_per_sample = Q6CVP_BITS,
		.sample_rate = Q6CVP_RATE,
	};

	q6cvp_channel_map(info.channel_mapping, channels);

	return q6cvp_set_param(cvp, VSS_MODULE_CVD_GENERIC, param_id, &info,
			       sizeof(info));
}

/* The vocproc renders mono: copy it to both channels of the output's port */
static int q6cvp_set_output_converter(struct q6voice_session *cvp)
{
	struct vss_param_channel_mixer_info mixer = {
		.num_output_channels = Q6CVP_RX_CHANNELS,
		.num_input_channels = 1,
		.out_channel_map = { PCM_CHANNEL_FL, PCM_CHANNEL_FR },
		.in_channel_map = { PCM_CHANNEL_FL },
		.channel_weight_coeff = { { GAIN_Q14_UNITY }, { GAIN_Q14_UNITY } },
	};
	struct vss_param_mfc_config_info mfc = {
		.sample_rate = Q6CVP_RATE,
		.bits_per_sample = Q6CVP_BITS,
		.num_channels = Q6CVP_RX_CHANNELS,
		.channel_type = { PCM_CHANNEL_FL, PCM_CHANNEL_FR },
	};
	int ret;

	ret = q6cvp_set_param(cvp, AUDPROC_MODULE_ID_MFC,
			      AUDPROC_CHMIXER_PARAM_ID_COEFF, &mixer,
			      sizeof(mixer));
	if (ret)
		return ret;

	return q6cvp_set_param(cvp, AUDPROC_MODULE_ID_MFC,
			       AUDPROC_PARAM_ID_MFC_OUTPUT_MEDIA_FORMAT, &mfc,
			       sizeof(mfc));
}

/**
 * q6cvp_set_port_formats() - Tell the vocproc about its ports and commit
 * @cvp: vocproc session, not yet enabled
 * @tx_port: mic's AFE port
 * @rx_port: output's AFE port
 *
 * The vendor driver does this, in this order, before it enables the vocproc.
 */
int q6cvp_set_port_formats(struct q6voice_session *cvp, u16 tx_port,
			   u16 rx_port)
{
	int ret;

	ret = q6cvp_set_channels(cvp, VSS_PARAM_VOCPROC_RX_CHANNEL_INFO,
				 Q6CVP_RX_CHANNELS);
	if (ret)
		return ret;
	ret = q6cvp_set_channels(cvp, VSS_PARAM_VOCPROC_TX_CHANNEL_INFO,
				 Q6CVP_TX_CHANNELS);
	if (ret)
		return ret;
	/* the echo reference is the output */
	ret = q6cvp_set_channels(cvp, VSS_PARAM_VOCPROC_EC_REF_CHANNEL_INFO,
				 Q6CVP_RX_CHANNELS);
	if (ret)
		return ret;

	ret = q6cvp_set_media_format(cvp, VSS_PARAM_RX_PORT_ENDPOINT_MEDIA_INFO,
				     rx_port, Q6CVP_RX_CHANNELS);
	if (ret)
		return ret;
	ret = q6cvp_set_media_format(cvp, VSS_PARAM_TX_PORT_ENDPOINT_MEDIA_INFO,
				     tx_port, Q6CVP_TX_CHANNELS);
	if (ret)
		return ret;

	ret = q6cvp_send_simple(cvp, VSS_IVOCPROC_CMD_TOPOLOGY_COMMIT);
	if (ret)
		return ret;

	return q6cvp_set_output_converter(cvp);
}
EXPORT_SYMBOL_GPL(q6cvp_set_port_formats);

int q6cvp_deregister_dev_cfg(struct q6voice_session *cvp)
{
	return q6cvp_send_simple(cvp, VSS_IVOCPROC_CMD_DEREGISTER_DEVICE_CONFIG);
}
EXPORT_SYMBOL_GPL(q6cvp_deregister_dev_cfg);

int q6cvp_deregister_cal(struct q6voice_session *cvp)
{
	return q6cvp_send_simple(cvp, VSS_IVOCPROC_CMD_DEREGISTER_CALIBRATION_DATA);
}
EXPORT_SYMBOL_GPL(q6cvp_deregister_cal);

int q6cvp_deregister_vol_cal(struct q6voice_session *cvp)
{
	return q6cvp_send_simple(cvp, VSS_IVOCPROC_CMD_DEREGISTER_VOL_CALIBRATION_DATA);
}
EXPORT_SYMBOL_GPL(q6cvp_deregister_vol_cal);

int q6cvp_set_rx_vol_step(struct q6voice_session *cvp, u32 step, u16 ramp_ms)
{
	struct vss_ivolume_cmd_set_step_cmd cmd;

	cmd.hdr.pkt_size = sizeof(cmd);
	cmd.hdr.opcode = VSS_IVOLUME_CMD_SET_STEP;
	cmd.direction = VSS_IVOLUME_DIRECTION_RX;
	cmd.value = step;
	cmd.ramp_duration_ms = ramp_ms;

	return q6voice_common_send(cvp, &cmd.hdr);
}
EXPORT_SYMBOL_GPL(q6cvp_set_rx_vol_step);

static int q6cvp_probe(struct apr_device *adev)
{
	return q6voice_common_probe(adev, Q6VOICE_SERVICE_CVP);
}

static const struct of_device_id q6cvp_device_id[]  = {
	{ .compatible = "qcom,q6cvp" },
	{},
};
MODULE_DEVICE_TABLE(of, q6cvp_device_id);

static struct apr_driver qcom_q6cvp_driver = {
	.probe = q6cvp_probe,
	.remove = q6voice_common_remove,
	.callback = q6voice_common_callback,
	.driver = {
		.name = "qcom-q6cvp",
		.of_match_table = of_match_ptr(q6cvp_device_id),
	},
};

module_apr_driver(qcom_q6cvp_driver);

MODULE_AUTHOR("Stephan Gerhold <stephan@gerhold.net>");
MODULE_DESCRIPTION("Q6 Core Voice Processor");
MODULE_LICENSE("GPL v2");
