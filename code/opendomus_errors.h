// OpenDomus error numbers for E,<number> and Err<number> - MIT License
#ifndef OPENDOMUS_ERRORS_H
#define OPENDOMUS_ERRORS_H

enum OdError {
    OD_OK = 0, // Internal only, never sent as an error.
    OD_UNKNOWN_COMMAND = 1,
    OD_UNSUPPORTED = 2,
    OD_INVALID_TAG = 10,
    OD_MISSING_TAG = 11,
    OD_INVALID_PARAMETER = 12,
    OD_STORAGE_FAILURE = 13,
    OD_NO_RESULT = 20,
    OD_BUSY = 21,
    OD_LINE_LOW = 22,
    OD_NO_RESPONSE = 23,
    OD_VALUE_HIGH = 24,
    OD_VALUE_LOW = 25,
    OD_TIMEOUT = 26,
    OD_SENSOR_CHECKSUM = 27,
    OD_DRIVER_FAILURE = 28,
    OD_SENSOR_TYPE = 29,
    OD_INVALID_DATA = 30,
    OD_SENSOR_CONFIG = 31,
    OD_SUPPLY_FAILURE = 32,
    OD_CALIBRATION = 33,
    OD_SENSOR_FAILURE = 34,
    OD_STALE_DATA = 35
};

#endif
