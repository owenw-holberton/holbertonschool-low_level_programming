#include <stdlib.h>
#include <string.h>
#include "session.h"

/**
 * session_create - creates a session that owns copies of its fields
 * @id: session id, copied
 * @uid: user id
 * @data: data buffer, copied
 * @data_len: number of bytes in data
 *
 * Return: the new session, or NULL on failure
 */
session_t *session_create(const char *id, unsigned int uid, const unsigned char *data, size_t data_len)
{
	session_t *s;
	size_t id_size;

	if (!id || (!data && data_len > 0))
		return NULL;

	s = (session_t *)malloc(sizeof(*s));
	if (!s)
		return NULL;

	id_size = strlen(id) + 1;
	s->id = (char *)malloc(id_size);
	if (!s->id) {
		free(s);
		return NULL;
	}
	memcpy(s->id, id, id_size);

	s->uid = uid;
	s->data = NULL;
	s->data_len = 0;

	if (data_len > 0) {
		s->data = (unsigned char *)malloc(data_len);
		if (!s->data) {
			session_destroy(s);
			return NULL;
		}
		memcpy(s->data, data, data_len);
		s->data_len = data_len;
	}

	return s;
}

/**
 * session_set_data - replaces the data buffer of a session
 * @s: session to update
 * @data: new data, copied
 * @data_len: number of bytes in data
 *
 * Return: 1 on success, 0 on failure (the old data is kept)
 */
int session_set_data(session_t *s, const unsigned char *data, size_t data_len)
{
	unsigned char *tmp;

	if (!s || (!data && data_len > 0))
		return 0;

	if (data_len == 0) {
		free(s->data);
		s->data = NULL;
		s->data_len = 0;
		return 1;
	}

	/* copy before freeing: data may point into the old buffer */
	tmp = (unsigned char *)malloc(data_len);
	if (!tmp)
		return 0;
	memcpy(tmp, data, data_len);

	free(s->data);
	s->data = tmp;
	s->data_len = data_len;
	return 1;
}

/**
 * session_destroy - frees a session and everything it owns
 * @s: session to free, may be NULL
 */
void session_destroy(session_t *s)
{
	if (!s)
		return;

	free(s->id);

	free(s->data);
	free(s);
}
