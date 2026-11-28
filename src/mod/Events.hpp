#pragma once

#include "core/SoundsCore.hpp"

#include <string>

class ItemStackBase;
class Packet;

namespace sounds::mod {

std::string itemId(ItemStackBase const& item);
void queueEvent(UiEvent event, std::string item = {});
void observePacket(Packet const& packet);

} // namespace sounds::mod
