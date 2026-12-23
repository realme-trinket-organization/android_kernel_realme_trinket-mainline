// SPDX-License-Identifier: GPL-2.0-only
/*
 * The bootloader of OPPO and realme phones records in shared memory which
 * board it runs on. Userspace needs that to give the modem its NV data.
 */

#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/soc/qcom/smem.h>
#include <linux/sysfs.h>
#include <linux/unaligned.h>

#define SMEM_OPPO_PROJECT	135

/* Offsets into the record, which is packed */
#define RECORD_VERSION		0
#define RECORD_PROJECT		4
#define RECORD_RF		16
#define RECORD_MODEM		74
#define RECORD_OPERATOR		75
#define RECORD_MIN_SIZE		76

/* The modem type and operator code moved in this record version */
#define RECORD_VERSION_1_0	1

static ssize_t project_show(struct device *dev, struct device_attribute *attr,
			    char *buf)
{
	const u8 *record = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%u\n", get_unaligned_le32(record + RECORD_PROJECT));
}
static DEVICE_ATTR_RO(project);

static ssize_t modem_show(struct device *dev, struct device_attribute *attr,
			  char *buf)
{
	const u8 *record = dev_get_drvdata(dev);

	if (get_unaligned_le32(record + RECORD_VERSION) == RECORD_VERSION_1_0)
		return sysfs_emit(buf, "%u\n", record[RECORD_MODEM]);

	return sysfs_emit(buf, "%u\n", get_unaligned_le32(record + RECORD_RF));
}
static DEVICE_ATTR_RO(modem);

static ssize_t operator_show(struct device *dev, struct device_attribute *attr,
			     char *buf)
{
	const u8 *record = dev_get_drvdata(dev);

	/* Other record versions do not say: 0 is "unknown" */
	if (get_unaligned_le32(record + RECORD_VERSION) != RECORD_VERSION_1_0)
		return sysfs_emit(buf, "0\n");

	return sysfs_emit(buf, "%u\n", record[RECORD_OPERATOR]);
}
static DEVICE_ATTR_RO(operator);

static struct attribute *oppo_project_attrs[] = {
	&dev_attr_project.attr,
	&dev_attr_modem.attr,
	&dev_attr_operator.attr,
	NULL
};
ATTRIBUTE_GROUPS(oppo_project);

static int oppo_project_probe(struct platform_device *pdev)
{
	size_t size;
	void *record;

	record = qcom_smem_get(QCOM_SMEM_HOST_ANY, SMEM_OPPO_PROJECT, &size);
	if (IS_ERR(record))
		return dev_err_probe(&pdev->dev, PTR_ERR(record),
				     "no project record\n");

	if (size < RECORD_MIN_SIZE)
		return dev_err_probe(&pdev->dev, -EINVAL,
				     "project record of %zu bytes\n", size);

	platform_set_drvdata(pdev, record);

	return 0;
}

static const struct of_device_id oppo_project_of_match[] = {
	{ .compatible = "oppo,project-info" },
	{ }
};
MODULE_DEVICE_TABLE(of, oppo_project_of_match);

static struct platform_driver oppo_project_driver = {
	.probe = oppo_project_probe,
	.driver = {
		.name = "oppo-project-info",
		.of_match_table = oppo_project_of_match,
		.dev_groups = oppo_project_groups,
	},
};
module_platform_driver(oppo_project_driver);

MODULE_DESCRIPTION("OPPO project record");
MODULE_LICENSE("GPL");
