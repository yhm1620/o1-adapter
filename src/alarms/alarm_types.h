#include "alarms.h"

static alarm_t alarm_internal_connection_loss = {
    .alarm = "internalConnectionLoss",
    .severity = ALARM_SEVERITY_MAJOR,
    .type = ALARM_TYPE_COMMUNICATIONS_ALARM,
    .object_instance = 0,
    .state = ALARM_STATE_CLEARED,
    .timeout = 0,
};

static alarm_t alarm_load_downlink_exceeded_warning = {
    .alarm = "loadDownlinkExceededWarning",
    .severity = ALARM_SEVERITY_WARNING,
    .type = ALARM_TYPE_EQUIPMENT_ALARM,
    .object_instance = 0,
    .state = ALARM_STATE_CLEARED,
    .timeout = 0,
};

static alarm_t alarm_wrong_data = {
    .alarm = "wrongDataSent",
    .severity = ALARM_SEVERITY_MAJOR,
    .type = ALARM_TYPE_PROCESSING_ERROR_ALARM,
    .object_instance = 0,
    .state = ALARM_STATE_CLEARED,
    .timeout = 0,
};

static alarm_t alarm_wrong_configuration = {
    .alarm = "wrongConfiguration",
    .severity = ALARM_SEVERITY_MAJOR,
    .type = ALARM_TYPE_PROCESSING_ERROR_ALARM,
    .object_instance = 0,
    .state = ALARM_STATE_CLEARED,
    .timeout = 0,
};

static alarm_t alarm_pm_not_supported = {
    .alarm = "pmNotSupported",
    .severity = ALARM_SEVERITY_MINOR,
    .type = ALARM_TYPE_PROCESSING_ERROR_ALARM,
    .object_instance = 0,
    .state = ALARM_STATE_CLEARED,
    .timeout = 0,
};

static const alarm_t *alarms[] = {
    &alarm_internal_connection_loss,
    &alarm_load_downlink_exceeded_warning,
    &alarm_wrong_data,
    &alarm_wrong_configuration,
    &alarm_pm_not_supported,
    0
};