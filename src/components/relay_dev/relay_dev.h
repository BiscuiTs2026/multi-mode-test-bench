/*
 * relay_dev.h - command interface for the PB5 relay.
 */
#ifndef RELAY_DEV_H
#define RELAY_DEV_H

void relay_dev_init(void);

/* Programmatic control for the M1 alarm. Returns 0 on success, -1 when the
 * relay model is not ready. */
int relay_dev_set(int on);
int relay_dev_is_on(void);

/* Handles lines starting with "RELAY"; returns NULL for anything else.
 * The returned string is a complete reply including CRLF. */
const char *relay_dev_cmd(const char *line);

#endif /* RELAY_DEV_H */
