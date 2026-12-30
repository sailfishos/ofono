/*
 * IMS registration and SMS eligibility tests.
 * Copyright (C) 2026 Jolla Mobile Ltd
 * SPDX-License-Identifier: GPL-2.0-only
 */
#include "../src/ims.c"

static struct ofono_ims ims;
static gboolean registered;
static unsigned int changes;

struct ofono_atom *__ofono_modem_find_atom(struct ofono_modem *modem,
						enum ofono_atom_type type)
{
	g_assert_cmpint(type, ==, OFONO_ATOM_TYPE_IMS);
	return registered ? ims.atom : NULL;
}

void *__ofono_atom_get_data(struct ofono_atom *atom)
{
	return &ims;
}

gboolean __ofono_atom_get_registered(struct ofono_atom *atom)
{
	return registered;
}

struct ofono_modem *__ofono_atom_get_modem(struct ofono_atom *atom)
{
	return NULL;
}

const char *__ofono_atom_get_path(struct ofono_atom *atom)
{
	return "/modem";
}

DBusConnection *ofono_dbus_get_connection(void)
{
	return NULL;
}

int ofono_dbus_signal_property_changed(DBusConnection *conn, const char *path,
					const char *interface, const char *name,
					int type, const void *value)
{
	g_assert_cmpstr(interface, ==, OFONO_IMS_INTERFACE);
	g_assert_cmpstr(name, ==, "RegistrationTechnology");
	g_assert_cmpint(type, ==, DBUS_TYPE_STRING);
	g_assert_cmpstr(*(const char *const *) value, ==, "iwlan");
	changes++;
	return TRUE;
}

void __ofono_sms_ims_changed(struct ofono_modem *modem)
{
	g_assert_true(__ofono_ims_sms_available(modem));
}

static void test_technology(void)
{
	ims.atom = (struct ofono_atom *) &ims;
	ims.reg_info = 1;
	ims.ext_info = OFONO_IMS_SMS_CAPABLE;
	ofono_ims_registration_technology_notify(&ims,
				OFONO_IMS_REGISTRATION_TECHNOLOGY_CELLULAR);
	g_assert_cmpuint(changes, ==, 0);
	g_assert_cmpint(ims.registration_technology, ==,
				OFONO_IMS_REGISTRATION_TECHNOLOGY_CELLULAR);

	registered = TRUE;
	g_assert_false(__ofono_ims_sms_available(NULL));
	ofono_ims_registration_technology_notify(&ims,
				OFONO_IMS_REGISTRATION_TECHNOLOGY_IWLAN);
	ofono_ims_registration_technology_notify(&ims,
				OFONO_IMS_REGISTRATION_TECHNOLOGY_IWLAN);
	g_assert_cmpuint(changes, ==, 1);
	g_assert_true(__ofono_ims_sms_available(NULL));

	ims.ext_info = -1;
	g_assert_false(__ofono_ims_sms_available(NULL));
	ims.ext_info = OFONO_IMS_VOICE_CAPABLE;
	g_assert_false(__ofono_ims_sms_available(NULL));
	ims.ext_info = OFONO_IMS_SMS_CAPABLE;
	ims.reg_info = 0;
	g_assert_false(__ofono_ims_sms_available(NULL));
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/ims/technology", test_technology);
	return g_test_run();
}
