// -*- mode: c++; -*-
#include "model/pcs_file.hh"
#include "dae/handler.hh"

namespace pof::model {

int
model_t::LoadFromDAE(std::string filename, AsyncProgress *progress,
                       bool mirror_x, bool mirror_y, bool mirror_z)
{
    pof::dae::handler_t dae_handler(filename, this, progress, mirror_x, mirror_y,
                           mirror_z);
    return dae_handler.populate();
}

int
model_t::SaveToDAE(std::string filename, AsyncProgress *progress, int helpers,
                     int props_as_helpers)
{
    pof::dae::saver_t dae_handler(filename, this, helpers, props_as_helpers, progress);
    return dae_handler.save();
}
} // namespace pof::model
