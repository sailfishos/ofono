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
	if (!strcmp(name, WIFI_CALLING_PROP)) {
		g_assert_cmpint(type, ==, DBUS_TYPE_BOOLEAN);
		return TRUE;
	}
	if (!strcmp(name, REGISTRATION_PROP))
		return TRUE;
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

void ofono_dbg(const struct ofono_debug_desc *desc, const char *format, ...)
{
}

void storage_sync(const char *imsi, const char *store, GKeyFile *keyfile)
{
	g_assert_cmpstr(store, ==, SETTINGS_STORE);
}

ofono_bool_t ofono_dbus_access_method_allowed(const char *sender,
		enum ofono_dbus_access_intf intf, int method, const char *arg)
{
	g_assert_cmpint(intf, ==, OFONO_DBUS_ACCESS_INTF_IMS);
	g_assert_cmpint(method, ==, OFONO_DBUS_ACCESS_IMS_SET_PROPERTY);
	return TRUE;
}

DBusMessage *ofono_dbus_error_invalid_args(DBusMessage *msg)
{
	return dbus_message_new_error(msg, DBUS_ERROR_INVALID_ARGS, NULL);
}

DBusMessage *ofono_dbus_error_not_implemented(DBusMessage *msg)
{
	return dbus_message_new_error(msg, DBUS_ERROR_NOT_SUPPORTED, NULL);
}

DBusMessage *ofono_dbus_error_access_denied(DBusMessage *msg)
{
	return dbus_message_new_error(msg, DBUS_ERROR_ACCESS_DENIED, NULL);
}

DBusMessage *ofono_dbus_error_not_allowed(DBusMessage *msg)
{
	return dbus_message_new_error(msg, DBUS_ERROR_FAILED, NULL);
}

static void set_property(struct ofono_ims *obj, const char *name,
				const char *type, const void *value, int expected)
{
	DBusMessage *msg = dbus_message_new_method_call(NULL, "/modem",
					OFONO_IMS_INTERFACE, "SetProperty");
	DBusMessage *reply;
	DBusMessageIter iter, var;

	dbus_message_set_serial(msg, 1);
	dbus_message_iter_init_append(msg, &iter);
	dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &name);
	dbus_message_iter_open_container(&iter, DBUS_TYPE_VARIANT, type, &var);
	dbus_message_iter_append_basic(&var, *type, value);
	dbus_message_iter_close_container(&iter, &var);
	reply = ims_set_property(NULL, msg, obj);
	g_assert_cmpint(dbus_message_get_type(reply), ==, expected);
	dbus_message_unref(reply);
	dbus_message_unref(msg);
}

static void wifi_changed(struct ofono_ims *obj, ofono_bool_t enabled)
{
	*(gboolean *) obj->driver_data = enabled;
}

static void test_wifi_calling(void)
{
	gboolean active = TRUE;
	GKeyFile *sim = g_key_file_new();
	struct ofono_ims obj = { .settings = sim, .driver_data = &active,
					.reg_strategy = IMS_REG_AUTO };
	dbus_bool_t on = TRUE, off = FALSE;
	const char *disable = "disabled", *enable = "auto";

	set_property(&obj, WIFI_CALLING_PROP, "b", &on, DBUS_MESSAGE_TYPE_ERROR);
	ofono_ims_set_wifi_calling_handler(&obj, wifi_changed);
	ims_apply_settings(&obj);
	g_assert_false(active);
	set_property(&obj, WIFI_CALLING_PROP, "s", &enable, DBUS_MESSAGE_TYPE_ERROR);
	set_property(&obj, WIFI_CALLING_PROP, "b", &on, DBUS_MESSAGE_TYPE_METHOD_RETURN);
	g_assert_true(active);
	set_property(&obj, REGISTRATION_PROP, "s", &disable,
						DBUS_MESSAGE_TYPE_METHOD_RETURN);
	g_assert_false(active);
	g_assert_true(obj.wifi_calling);

	/* Removing a SIM must clear its preference, not erase it. */
	obj.settings = NULL;
	ims_apply_settings(&obj);
	g_assert_false(obj.wifi_calling);
	set_property(&obj, WIFI_CALLING_PROP, "b", &on, DBUS_MESSAGE_TYPE_ERROR);
	obj.settings = g_key_file_new();
	ims_apply_settings(&obj);
	g_assert_false(active);
	g_assert_cmpint(obj.reg_strategy, ==, IMS_REG_AUTO);
	g_key_file_unref(obj.settings);
	obj.settings = sim;
	ims_apply_settings(&obj);
	g_assert_false(active);
	g_assert_true(obj.wifi_calling);
	set_property(&obj, REGISTRATION_PROP, "s", &enable,
						DBUS_MESSAGE_TYPE_METHOD_RETURN);
	g_assert_true(active);
	set_property(&obj, WIFI_CALLING_PROP, "b", &off,
						DBUS_MESSAGE_TYPE_METHOD_RETURN);
	g_assert_false(active);
	g_assert_cmpint(obj.reg_strategy, ==, IMS_REG_AUTO);
	ims_apply_settings(&obj);
	g_assert_false(active);
	g_key_file_unref(sim);
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/ims/technology", test_technology);
	g_test_add_func("/ims/wifi-calling", test_wifi_calling);
	return g_test_run();
}
