#ifndef FFS_RESULT_H
#define FFS_RESULT_H

/* Returned by every function that can fail. */
typedef enum {
    FFS_OK = 0, FFS_ERR_IO, FFS_ERR_CORRUPT, FFS_ERR_NOT_FOUND, FFS_ERR_FULL,
    FFS_ERR_INVALID, FFS_ERR_STATE, FFS_ERR_INSUFFICIENT, FFS_ERR_LOCKED
} FfsResult;

/* Short upper-case text for the screen, e.g. "DISK ERROR". Never NULL. */
const char *ffs_result_str(FfsResult r);

#endif
