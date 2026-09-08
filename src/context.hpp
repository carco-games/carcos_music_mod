#pragma once

#include "mods/service.hpp"
#include "mods/svc/log.h"
#include <string>

IMPORT_SERVICE(LogService, svc_log);

extern "C" {
    extern ModContext* mod_ctx;
}