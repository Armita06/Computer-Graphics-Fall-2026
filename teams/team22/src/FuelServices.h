#pragma once

#include <citylab/Context.h>

namespace team22 {
void buildStaffFacilities(citylab::Context& ctx, float pumpX, float pumpZ);
void drawRefueling(float pumpX, float pumpZ, float reach);
void buildTankerBay(citylab::Context& ctx);
}
