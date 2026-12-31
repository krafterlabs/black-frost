#pragma once

#include "view/effects.h"
#include "view/models.h"

namespace rimerun
{

    Model TracerModel();
    Model HostileTracerModel();
    Model MissileModel(Model body);
    Model FlareModel();
    Model MarkerModel();
    Model LockModel(bool isLocked);
    Model SparkModel(Spark kind);

}  // namespace rimerun
