#ifndef FFS_LOG_H
#define FFS_LOG_H

/* Sets the log file. Until this is called, or after log_set_path(""), nothing is logged.
 * A path too long to store also turns logging off. */
void log_set_path(const char *path);

/* Appends "yyyy-mm-dd hh:mm:ss message\n" to the log file. Takes printf arguments, without
 * a trailing newline. Does nothing if the file cannot be written: a logging problem must
 * never stop the till. */
void log_error(const char *fmt, ...);

#endif
