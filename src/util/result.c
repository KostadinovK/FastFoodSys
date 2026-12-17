#include "util/result.h"

const char *ffs_result_str(FfsResult r) {
    switch (r) {
    case FFS_OK:               return "OK";
    case FFS_ERR_IO:           return "DISK ERROR";
    case FFS_ERR_CORRUPT:      return "DATA FILE DAMAGED";
    case FFS_ERR_NOT_FOUND:    return "NOT FOUND";
    case FFS_ERR_FULL:         return "LIMIT REACHED";
    case FFS_ERR_INVALID:      return "INVALID INPUT";
    case FFS_ERR_STATE:        return "NOT ALLOWED";
    case FFS_ERR_INSUFFICIENT: return "NOT ENOUGH CASH";
    case FFS_ERR_LOCKED:       return "ALREADY IN USE";
    }
    return "UNKNOWN ERROR";
}
