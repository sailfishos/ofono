/*
 * SMS transmit queue tests.
 * Copyright (C) 2026 Jolla Mobile Ltd
 * SPDX-License-Identifier: GPL-2.0-only
 */
#include "../src/sms.c"

static gboolean iwlan;
static guint submissions;
static guint next_source;

struct ofono_modem *__ofono_atom_get_modem(struct ofono_atom *atom)
{
	return NULL;
}

gboolean __ofono_ims_sms_available(struct ofono_modem *modem)
{
	return iwlan;
}

void ofono_dbg(const struct ofono_debug_desc *desc, const char *format, ...) {}

/* The test messages have no history, delivery reports or D-Bus objects. */
void __ofono_history_sms_send_status(struct ofono_modem *modem,
		const struct ofono_uuid *uuid, time_t when,
		enum ofono_history_sms_status status) { g_assert_not_reached(); }
void message_dbus_unregister(struct message *m) { g_assert_not_reached(); }
void message_set_state(struct message *m, enum message_state state)
{ g_assert_not_reached(); }
void message_emit_removed(struct message *m, const char *interface)
{ g_assert_not_reached(); }
const char *ofono_uuid_to_str(const struct ofono_uuid *uuid)
{ g_assert_not_reached(); }
void sms_tx_backup_free(const char *imsi, unsigned long id,
		unsigned long flags, const char *uuid) { g_assert_not_reached(); }
void sms_tx_backup_remove(const char *imsi, unsigned long id,
		unsigned long flags, const char *uuid, guint8 seq)
{ g_assert_not_reached(); }
void status_report_assembly_add_fragment(struct status_report_assembly *assembly,
		const unsigned char *msgid, const struct sms_address *to,
		unsigned char mr, time_t expiration, unsigned char total_mrs)
{ g_assert_not_reached(); }

static void submit(struct ofono_sms *sms, const unsigned char *pdu,
		int len, int tpdu_len, int more, ofono_sms_submit_cb_t cb,
		void *data)
{
	submissions++;
}

static struct tx_queue_entry *enqueue(struct ofono_sms *sms)
{
	struct tx_queue_entry *entry = g_new0(struct tx_queue_entry, 1);

	entry->pdus = g_new0(struct pending_pdu, 1);
	entry->num_pdus = 1;
	g_queue_push_tail(sms->txq, entry);
	return entry;
}

static void enqueue_next(gboolean ok, void *data)
{
	struct ofono_sms *sms = data;

	g_assert_true(ok);
	g_assert_true(g_queue_is_empty(sms->txq));
	enqueue(sms);
	sms_wake_tx_queue(sms);
	next_source = sms->tx_source;
	g_assert_cmpuint(next_source, !=, 0);
}

static void test_queue(void)
{
	static const struct ofono_sms_driver driver = { .submit = submit };
	struct ofono_sms sms = { .driver = &driver, .txq = g_queue_new() };
	struct tx_queue_entry *entry = enqueue(&sms);
	struct ofono_error ok = { .type = OFONO_ERROR_TYPE_NO_ERROR };

	entry->cb = enqueue_next;
	entry->data = &sms;
	sms_wake_tx_queue(&sms);
	g_assert_cmpuint(sms.tx_source, ==, 0);

	/* Registration can disappear before the queued send runs. */
	iwlan = TRUE;
	sms_wake_tx_queue(&sms);
	g_assert_cmpuint(sms.tx_source, !=, 0);
	iwlan = FALSE;
	g_main_context_iteration(NULL, FALSE);
	g_assert_cmpuint(submissions, ==, 0);

	iwlan = TRUE;
	sms_wake_tx_queue(&sms);
	sms_wake_tx_queue(&sms);
	g_main_context_iteration(NULL, FALSE);
	g_assert_cmpuint(submissions, ==, 1);

	/* Completion must leave the callback's scheduled send alone. */
	tx_finished(&ok, 0, &sms);
	g_assert_cmpuint(sms.tx_source, ==, next_source);
	g_main_context_iteration(NULL, FALSE);
	g_assert_cmpuint(submissions, ==, 2);
	tx_finished(&ok, 0, &sms);
	g_assert_true(g_queue_is_empty(sms.txq));
	g_assert_cmpuint(sms.tx_source, ==, 0);
	g_queue_free(sms.txq);
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/sms/queue/iwlan", test_queue);
	return g_test_run();
}
