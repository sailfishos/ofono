/*
 * Voice call bearer notification and offline dial tests.
 * Copyright (C) 2026 Jolla Mobile Ltd
 * SPDX-License-Identifier: GPL-2.0-only
 */
#include "../src/voicecall.c"

static unsigned int bearer_signals;
static gboolean modem_online;

DBusConnection *ofono_dbus_get_connection(void)
{
	return NULL;
}

const char *__ofono_atom_get_path(struct ofono_atom *atom)
{
	return "/modem";
}

int ofono_dbus_signal_property_changed(DBusConnection *conn, const char *path,
					const char *interface, const char *name,
					int type, const void *value)
{
	g_assert_cmpstr(path, ==, "/modem/voicecall01");
	g_assert_cmpstr(interface, ==, OFONO_VOICECALL_INTERFACE);
	g_assert_cmpstr(name, ==, "Bearer");
	g_assert_cmpint(type, ==, DBUS_TYPE_STRING);
	g_assert_cmpstr(*(const char *const *) value, ==, "iwlan");
	bearer_signals++;
	return TRUE;
}

struct ofono_modem *__ofono_atom_get_modem(struct ofono_atom *atom)
{
	return NULL;
}

ofono_bool_t ofono_modem_get_online(struct ofono_modem *modem)
{
	return modem_online;
}

static void test_filtered_bearer(void)
{
	struct ofono_call call = { .id = 2, .status = CALL_STATUS_INCOMING };
	struct ofono_voicecall vc = { 0 };
	struct voicecall pending = { .vc = &vc, .call = &call };
	GSList filtered = { .data = &pending };

	vc.incoming_filter_list = &filtered;
	bearer_signals = 0;
	ofono_voicecall_bearer_notify(&vc, call.id, OFONO_VOICECALL_BEARER_IWLAN);
	g_assert_cmpint(pending.bearer, ==, OFONO_VOICECALL_BEARER_IWLAN);
	g_assert_cmpuint(bearer_signals, ==, 0);
}

static void test_active_bearer(void)
{
	struct ofono_call call = { .id = 1, .status = CALL_STATUS_ACTIVE };
	struct ofono_voicecall vc = { 0 };
	struct voicecall active = { .vc = &vc, .call = &call,
					.bearer = OFONO_VOICECALL_BEARER_CELLULAR };
	GSList calls = { .data = &active };

	vc.call_list = &calls;
	bearer_signals = 0;
	ofono_voicecall_bearer_notify(&vc, 0, OFONO_VOICECALL_BEARER_IWLAN);
	g_assert_cmpint(active.bearer, ==, OFONO_VOICECALL_BEARER_CELLULAR);
	g_assert_cmpuint(bearer_signals, ==, 0);

	ofono_voicecall_bearer_notify(&vc, call.id, OFONO_VOICECALL_BEARER_IWLAN);
	g_assert_cmpint(active.bearer, ==, OFONO_VOICECALL_BEARER_IWLAN);
	g_assert_cmpuint(bearer_signals, ==, 1);

	ofono_voicecall_bearer_notify(&vc, call.id, OFONO_VOICECALL_BEARER_IWLAN);
	g_assert_cmpuint(bearer_signals, ==, 1);
}

static ofono_bool_t allow_offline_dial(struct ofono_voicecall *vc)
{
	return TRUE;
}

static void dial_failed(const struct ofono_error *error, void *data)
{
	g_assert_cmpint(error->type, ==, OFONO_ERROR_TYPE_ERRNO);
	*(int *) data = error->error;
}

static void test_offline_dial(void)
{
	struct ofono_voicecall vc = { 0 };
	int err = 0;
	struct dial_filter_req req = { .vc = &vc, .cb = dial_failed,
							.data = &err };

	modem_online = FALSE;
	g_assert_false(voicecall_can_dial(&vc));

	ofono_voicecall_set_offline_dial_check(&vc, allow_offline_dial);
	g_assert_true(voicecall_can_dial(&vc));

	/* The dial filter may complete after offline dialling is lost. */
	ofono_voicecall_set_offline_dial_check(&vc, NULL);
	dial_filter_cb(OFONO_VOICECALL_FILTER_DIAL_CONTINUE, &req);
	g_assert_cmpint(err, ==, ENETDOWN);
	dial_filter_cb(OFONO_VOICECALL_FILTER_DIAL_BLOCK, &req);
	g_assert_cmpint(err, ==, EACCES);

	modem_online = TRUE;
	g_assert_true(voicecall_can_dial(&vc));
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/voicecall/bearer/filtered", test_filtered_bearer);
	g_test_add_func("/voicecall/bearer/active", test_active_bearer);
	g_test_add_func("/voicecall/dial/offline", test_offline_dial);
	return g_test_run();
}
