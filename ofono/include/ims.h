/*
 *
 *  oFono - Open Source Telephony
 *
 *  Copyright (C) 2017  Intel Corporation. All rights reserved.
 *  Copyright (C) 2022  Jolla Ltd.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License version 2 as
 *  published by the Free Software Foundation.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#ifndef __OFONO_IMS_H
#define __OFONO_IMS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <ofono/types.h>

struct ofono_ims;

enum ofono_ims_registration_technology {
	OFONO_IMS_REGISTRATION_TECHNOLOGY_UNKNOWN,
	OFONO_IMS_REGISTRATION_TECHNOLOGY_CELLULAR,
	OFONO_IMS_REGISTRATION_TECHNOLOGY_IWLAN
};

/* ext_info bits */
#define OFONO_IMS_VOICE_CAPABLE 0x1
#define OFONO_IMS_SMS_CAPABLE 0x4

typedef void (*ofono_ims_register_cb_t)(const struct ofono_error *error,
						void *data);
typedef void (*ofono_ims_status_cb_t)(const struct ofono_error *error,
						int reg_info, int ext_info,
						void *data);

typedef void (*ofono_ims_wifi_calling_cb_t)(struct ofono_ims *ims,
						ofono_bool_t enabled);

struct ofono_ims_driver {
	const char *name;
	int (*probe)(struct ofono_ims *ims, void *data);
	void (*remove)(struct ofono_ims *ims);
	void (*ims_register)(struct ofono_ims *ims,
				ofono_ims_register_cb_t cb, void *data);
	void (*ims_unregister)(struct ofono_ims *ims,
				ofono_ims_register_cb_t cb, void *data);
	void (*registration_status)(struct ofono_ims *ims,
				ofono_ims_status_cb_t cb, void *data);
};

void ofono_ims_status_notify(struct ofono_ims *ims, int reg_info,
							int ext_info);
void ofono_ims_registration_technology_notify(struct ofono_ims *ims,
				enum ofono_ims_registration_technology technology);

int ofono_ims_driver_register(const struct ofono_ims_driver *d);
void ofono_ims_driver_unregister(const struct ofono_ims_driver *d);

struct ofono_ims *ofono_ims_create(struct ofono_modem *modem,
					const char *driver, void *data);

/* Install before registration on modems supporting Wi-Fi calling. */
void ofono_ims_set_wifi_calling_handler(struct ofono_ims *ims,
					ofono_ims_wifi_calling_cb_t handler);
void ofono_ims_register(struct ofono_ims *ims);
void ofono_ims_remove(struct ofono_ims *ims);

void ofono_ims_set_data(struct ofono_ims *ims, void *data);
void *ofono_ims_get_data(const struct ofono_ims *ims);

#ifdef __cplusplus
}
#endif

#endif
