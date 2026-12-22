#include <string.h>
#include "editor.h"
#include "term.h"

void ed_load(Editor *e, const char *text)
{
	const char *p = text;
	const char *nl, *next;
	int len, i;

	memset(e, 0, sizeof(*e));
	while (*p && e->n < MAX_LINES) {
		nl = strchr(p, '\n');
		len = nl ? (int)(nl - p) : (int)strlen(p);
		next = nl ? nl + 1 : p + len;
		if (len > 0 && p[len - 1] == '\r')
			len--;
		if (len > MAX_LINE_LEN)
			len = MAX_LINE_LEN;
		for (i = 0; i < len; i++)
			e->line[e->n][i] = (p[i] >= 32 && p[i] < 127) ? p[i] : ' ';
		e->n++;
		p = next;
	}
	if (e->n == 0)
		e->n = 1;
}

//out will need MAX_LINES * (MAX_LINE_LEN + 1) + 1 byte
void ed_text(Editor *e, char *out)
{
	int i;

	out[0] = 0;
	for (i = 0; i < e->n; i++) {
		strcat(out, e->line[i]);
		if (i < e->n - 1)
			strcat(out, "\n");
	}
}

static void del_line(Editor *e, int y)
{
	int i;

	for (i = y; i < e->n - 1; i++)
		strcpy(e->line[i], e->line[i + 1]);
	e->line[e->n - 1][0] = 0;
	if (e->n > 1)
		e->n--;
}

void ed_key(Editor *e, int k)
{
	char *l = e->line[e->cy];
	char *other;
	int len = (int)strlen(l);
	int olen, i;

	switch (k) {
	case KEY_LEFT:
		if (e->cx > 0) {
			e->cx--;
		} else if (e->cy > 0) {
			e->cy--;
			e->cx = (int)strlen(e->line[e->cy]);
		}
		break;
	case KEY_RIGHT:
		if (e->cx < len) {
			e->cx++;
		} else if (e->cy < e->n - 1) {
			e->cy++;
			e->cx = 0;
		}
		break;
	case KEY_UP:
		if (e->cy > 0)
			e->cy--;
		break;
	case KEY_DOWN:
		if (e->cy < e->n - 1)
			e->cy++;
		break;
	case KEY_HOME:
	case 1:
		e->cx = 0;
		break;
	case KEY_END:
	case 5:
		e->cx = len;
		break;
	case 13:
	case 10:
		if (e->n >= MAX_LINES)
			break;
		for (i = e->n; i > e->cy + 1; i--)
			strcpy(e->line[i], e->line[i - 1]);
		strcpy(e->line[e->cy + 1], l + e->cx);
		l[e->cx] = 0;
		e->n++;
		e->cy++;
		e->cx = 0;
		break;
	case 127:
	case 8:
		if (e->cx > 0) {
			memmove(l + e->cx - 1, l + e->cx, len - e->cx + 1);
			e->cx--;
		} else if (e->cy > 0) {
			other = e->line[e->cy - 1];
			olen = (int)strlen(other);
			if (olen + len > MAX_LINE_LEN)
				break;
			strcat(other, l);
			del_line(e, e->cy);
			e->cy--;
			e->cx = olen;
		}
		break;
	case KEY_DEL:
		if (e->cx < len) {
			memmove(l + e->cx, l + e->cx + 1, len - e->cx);
		} else if (e->cy < e->n - 1) {
			other = e->line[e->cy + 1];
			if (len + (int)strlen(other) > MAX_LINE_LEN)
				break;
			strcat(l, other);
			del_line(e, e->cy + 1);
		}
		break;
	case 11:
		del_line(e, e->cy);
		if (e->cy >= e->n)
			e->cy = e->n - 1;
		e->cx = 0;
		break;
	default:
		if (k >= 32 && k < 127 && len < MAX_LINE_LEN) {
			memmove(l + e->cx + 1, l + e->cx, len - e->cx + 1);
			l[e->cx] = k;
			e->cx++;
		}
	}

	len = (int)strlen(e->line[e->cy]);
	if (e->cx > len)
		e->cx = len;
}