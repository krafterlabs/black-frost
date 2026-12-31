#pragma once

#include "view/models.h"

namespace rimerun
{

    Model TracerModel();
    Model HostileTracerModel();
    Model MissileModel(Model body);
    Model FlareModel();
    Model BlastModel();
    Model MarkerModel();
    Model LockModel(bool isLocked);

}  // namespace rimerun
