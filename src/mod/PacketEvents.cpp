#include "mod/Events.hpp"

#include "mod/LLCompat.h"

#include <ll/api/service/TargetedBedrock.h>
#include <mc/client/game/ClientInstance.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/network/packet/CommandRequestPacket.h>
#include <mc/network/packet/InventoryTransactionPacket.h>
#include <mc/network/packet/ItemStackRequestPacket.h>
#include <mc/network/packet/TextPacket.h>
// Every alternative of the request variant has to be complete for std::visit.
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/BeaconPaymentActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/ConsumeActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftCreativeActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftDiscPressActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftLoomActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftNonImplementedActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftRecipeActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftRecipeAutoActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftRecipeOptionalActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftRepairAndDisenchantActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CraftResultsActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/CreateActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/DestroyActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/DropActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/LabTableCombineActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/MineBlockActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/PlaceActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/SlotInfoData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/SwapActionData.h>
#include <mc/network/packet/cerealize/types/item_stack_request_cereal/TakeActionData.h>
#include <mc/world/actor/player/Inventory.h>
#include <mc/world/containers/managers/models/ContainerManagerModel.h>
#include <mc/world/inventory/transaction/InventoryAction.h>
#include <mc/world/item/ItemStack.h>

#include <type_traits>

using llcompat::raw;

namespace sounds::mod {
namespace {

using Container = ContainerEnumName;
namespace Action = ItemStackRequestCereal;

std::string readSlot(Action::SlotInfoData const& slot, Action::SlotInfoData const& expectedStack) {
    auto const client = ll::service::getClientInstance();
    auto* const player = client ? client->getLocalPlayer() : nullptr;
    if (!player) return {};

    auto const& container = raw(slot.mFullContainerName);
    int const index = slot.mSlot;
    ItemStack const* item = nullptr;
    switch (container.mName) {
    case Container::HotbarContainer:
    case Container::InventoryContainer:
    case Container::CombinedHotbarAndInventoryContainer: {
        auto const& inventory = player->getInventory();
        if (index < inventory.getContainerSize()) item = &inventory.getItem(index);
        break;
    }
    case Container::OffhandContainer:
        item = &player->getOffhandSlot();
        break;
    default:
        if (auto const& manager = player->mContainerManager) {
            item = &manager->getFullContainerSlot(index, container);
        }
        break;
    }
    // The client may have moved the stack before sending the request.
    if (item && raw(item->mNetIdVariant) == raw(expectedStack.mNetIdVariant)) return itemId(*item);
    return {};
}

std::string readSlot(Action::SlotInfoData const& slot) {
    return readSlot(slot, slot);
}

std::string readTransferredItem(Action::SlotInfoData const& source, Action::SlotInfoData const& destination) {
    auto item = readSlot(source);
    if (item.empty()) item = readSlot(destination, source);
    return item;
}

// Pick-up and place sounds come from watching the cursor slot every frame (ModMain.cpp), which
// covers every container screen. Requests only add offhand swaps, which never touch the cursor.
void observeTransfer(Action::SlotInfoData const& source, Action::SlotInfoData const& destination, bool swap) {
    auto const from = raw(source.mFullContainerName).mName;
    auto const to = raw(destination.mFullContainerName).mName;
    if (swap && (from == Container::OffhandContainer || to == Container::OffhandContainer)) {
        queueEvent(UiEvent::OffhandSwap, readTransferredItem(source, destination));
    }
}

void observeStackRequests(ItemStackRequestPacket const& packet) {
    for (auto const& request : raw(packet.mRequests)) {
        for (auto const& action : raw(request.mActions)) {
            std::visit([](auto const& data) {
                using T = std::remove_cvref_t<decltype(data)>;
                if constexpr (std::is_same_v<T, Action::TakeActionData> || std::is_same_v<T, Action::PlaceActionData>) {
                    observeTransfer(raw(data.mSource), raw(data.mDestination), false);
                } else if constexpr (std::is_same_v<T, Action::SwapActionData>) {
                    observeTransfer(raw(data.mSource), raw(data.mDestination), true);
                } else if constexpr (std::is_same_v<T, Action::DropActionData>) {
                    queueEvent(UiEvent::ItemDrop, readSlot(raw(data.mSource)));
                }
            }, action);
        }
    }
}

void observeLegacyDrop(InventoryTransactionPacket const& packet) {
    auto const* transaction = packet.mTransaction.get();
    auto const* normal = std::get_if<NormalTransactionData>(&raw(packet.mVariantTransaction));
    InventoryTransaction const* inventory = nullptr;
    if (transaction) {
        if (transaction->mType != ComplexInventoryTransaction::Type::NormalTransaction) return;
        inventory = &raw(transaction->mTransaction);
    } else if (normal) {
        inventory = &raw(normal->mTransaction);
    }
    if (!inventory) return;

    constexpr uint dropItemSlot = 0;
    for (auto const& [source, actions] : raw(inventory->mActions)) {
        if (source.mType != InventorySourceType::WorldInteraction) continue;
        for (auto const& action : actions) {
            if (action.mSlot == dropItemSlot) {
                queueEvent(UiEvent::ItemDrop, itemId(raw(action.mToItem)));
            }
        }
    }
}

} // namespace

std::string itemId(ItemStackBase const& item) {
    return item.isNull() ? std::string{} : item.getTypeName();
}

void observePacket(Packet const& packet) {
    switch (packet.getId()) {
    case MinecraftPacketIds::Text: {
        auto const& text = static_cast<TextPacket const&>(packet);
        if (std::visit([](auto const& body) {
                return body.mType == TextPacketType::Chat && !raw(body.mMessage).empty();
            }, raw(text.mBody))) {
            queueEvent(UiEvent::MessageSent);
        }
        break;
    }
    case MinecraftPacketIds::CommandRequest:
        if (!raw(static_cast<CommandRequestPacket const&>(packet).mCommand).empty()) {
            queueEvent(UiEvent::MessageSent);
        }
        break;
    case MinecraftPacketIds::ItemStackRequest:
        observeStackRequests(static_cast<ItemStackRequestPacket const&>(packet));
        break;
    case MinecraftPacketIds::InventoryTransaction:
        observeLegacyDrop(static_cast<InventoryTransactionPacket const&>(packet));
        break;
    default:
        break;
    }
}

} // namespace sounds::mod
