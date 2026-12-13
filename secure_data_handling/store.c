#include <stdlib.h>
#include <string.h>
#include "store.h"

/**
 * store_init - initialises an empty store
 * @st: store to initialise; must not hold sessions, they would leak
 */
void store_init(store_t *st)
{
	if (st)
		st->head = NULL;
}

/**
 * node_create - creates a list node
 * @s: session the node holds
 *
 * Return: the new node, or NULL on failure
 */
static node_t *node_create(session_t *s)
{
	node_t *n = (node_t *)malloc(sizeof(*n));
	if (!n)
		return NULL;
	n->sess = s;
	n->next = NULL;
	return n;
}

/**
 * store_add - adds a session to the store, taking ownership of it
 * @st: store to add to
 * @s: session to add; destroyed if it cannot be stored, so the
 *     caller must not use or free it after this call fails
 *
 * A session that is already in the store stays there untouched.
 *
 * Return: 1 on success, 0 on failure
 */
int store_add(store_t *st, session_t *s)
{
	node_t *n, *cur;

	if (!st || !s || !s->id)
	{
		session_destroy(s);
		return 0;
	}

	cur = st->head;
	while (cur) {
		if (cur->sess == s)
			return 0;
		if (cur->sess && cur->sess->id && strcmp(cur->sess->id, s->id) == 0)
		{
			session_destroy(s);
			return 0;
		}
		cur = cur->next;
	}

	n = node_create(s);
	if (!n) {
		session_destroy(s);
		return 0;
	}

	n->next = st->head;
	st->head = n;
	return 1;
}

/**
 * store_get - finds a session by id
 * @st: store to search
 * @id: id to look for
 *
 * Return: the session, still owned by the store, or NULL if not found
 */
session_t *store_get(store_t *st, const char *id)
{
	node_t *cur;

	if (!st || !id)
		return NULL;

	cur = st->head;
	while (cur) {
		if (cur->sess && cur->sess->id && strcmp(cur->sess->id, id) == 0)
			return cur->sess;
		cur = cur->next;
	}
	return NULL;
}

/**
 * store_delete - removes a session from the store
 * @st: store to remove from
 * @id: id of the session
 * @out: if not NULL, receives the session and the caller must destroy it;
 *       if NULL, the session is destroyed here
 *
 * Return: 1 if deleted, 0 if not found (*out is then set to NULL)
 */
int store_delete(store_t *st, const char *id, session_t **out)
{
	node_t *cur, *prev;

	if (out)
		*out = NULL;

	if (!st || !id)
		return 0;

	prev = NULL;
	cur = st->head;

	while (cur) {
		if (cur->sess && cur->sess->id && strcmp(cur->sess->id, id) == 0) {
			if (prev)
				prev->next = cur->next;
			else
				st->head = cur->next;

			if (out)
				*out = cur->sess;
			else
				session_destroy(cur->sess);
			free(cur);
			return 1;
		}
		prev = cur;
		cur = cur->next;
	}

	return 0;
}

/**
 * store_destroy - frees every node and session and empties the store
 * @st: store to empty, may be NULL; safe to call again or to reuse
 */
void store_destroy(store_t *st)
{
	node_t *cur, *next;

	if (!st)
		return;

	cur = st->head;
	while (cur) {
		next = cur->next;

		session_destroy(cur->sess);

		free(cur);

		cur = next;
	}
	st->head = NULL;
}
