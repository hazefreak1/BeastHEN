/* Copyright (C) 2026 MaxHEN / LightningMods */
#pragma once

#include "onpress.hpp"

#include <string>

namespace max::shellui::themes {

std::string current_profile_id();
void generate_manager_xml(std::string &xml);
OnPressResult apply_profile(OnPressContext &ctx);

} // namespace max::shellui::themes
