#include <bit>
#include <string>
#include <vector>

#include "lang.h"

static const char *o2nFooter()
{
    static const std::string footer = std::string("\uE0E1  ") + o2n_text(UI_Back) +
                                      "     \uE0E0  " + o2n_text(UI_Confirm);
    return footer.c_str();
}

#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include "live.h"
#include "storage.h"

namespace o2n::cheats {

namespace {

using tsl::elm::CategoryHeader;
using tsl::elm::List;
using tsl::elm::ListItem;
using tsl::elm::OverlayFrame;
using tsl::elm::Element;

unsigned showGeneration = 0;

class StatusRow final : public ListItem {
public:
    explicit StatusRow(const char *value) : ListItem(o2n_text(UI_Status), value) {}

    Element *requestFocus(Element *, tsl::FocusDirection) override { return nullptr; }
};

class InfoRow final : public ListItem {
public:
    InfoRow(const std::string &label, const char *value) : ListItem(label, value) {}

    Element *requestFocus(Element *, tsl::FocusDirection) override { return nullptr; }
};

std::string statusText(O2nCheatsResult result, int recovery, bool removed)
{
    if (recovery) {
        return o2n_text(UI_Recovery);
    }
    if (removed && result == O2N_CHEATS_OK) {
        return o2n_text(UI_Removed);
    }
    if (result == O2N_CHEATS_CONFLICT) {
        const O2nCheatsDetail *detail = o2n_cheats_last_detail();
        if (detail->kind == O2N_CHEATS_DETAIL_ENTRY_CONFLICT && detail->entry[0]) {
            return std::string(o2n_text(UI_ConflictItem)) + ": " + detail->entry;
        }
        if (detail->kind == O2N_CHEATS_DETAIL_STARTUP_CONFLICT) {
            return o2n_text(UI_ConflictStartup);
        }
        if (detail->kind == O2N_CHEATS_DETAIL_STALE_BLOCK) {
            return o2n_text(UI_ConflictStale);
        }
    }
    return o2n_cheats_error_text(result);
}

// Commit the visual state only after the page accepts the change.
class Toggle final : public tsl::elm::ToggleListItem {
public:
    explicit Toggle(const O2nCheatEntry &entry)
        : ToggleListItem(entry.name, false, entry.levels[1].label, entry.levels[0].label) {}

    bool onClick(u64 keys) override { return ListItem::onClick(keys); }
};

struct CheatRow {
    ListItem *item = nullptr;
    Toggle *toggle = nullptr;

    ListItem *create(const O2nCheatEntry &entry)
    {
        if (entry.count == 2) {
            toggle = new Toggle(entry);
            item = toggle;
        } else {
            item = new ListItem(entry.name);
        }
        return item;
    }

    void show(const O2nCheatEntry &entry, unsigned level) const
    {
        if (level >= entry.count) {
            item->setValue(o2n_text(UI_Unknown), true);
        } else if (toggle) {
            toggle->setState(level == 1);
        } else {
            item->setValue(entry.levels[level].label);
        }
    }
};

class GamePage : public tsl::Gui {
protected:
    explicit GamePage(const std::string &folder) : folder(folder)
    {
        opened = o2n_cheats_open(O2N_CHEATS_SD, folder.c_str(), &profile);
    }

    ~GamePage() override
    {
        o2n_cheats_free_profile(&profile);
    }

    Element *frame(const char *subtitle, List *list) const
    {
        auto *result = new OverlayFrame(opened == O2N_CHEATS_OK ? profile.name : "O2NX-Cheats",
                                        subtitle);
        result->setContent(list);
        return result;
    }

    std::string folder;
    O2nCheatProfile profile{};
    O2nCheatsResult opened;
};

class DiskPage final : public GamePage {
public:
    explicit DiskPage(const std::string &folder) : GamePage(folder) {}

    Element *createUI() override
    {
        auto *list = new List();
        std::string text = statusText(opened, 0, false);
        if (opened == O2N_CHEATS_OK) {
            int different = 0;
            O2nCheatsResult loaded = o2n_cheats_load_sd(O2N_CHEATS_SD, folder.c_str(), &profile,
                                                       selection, &different);
            if (loaded != O2N_CHEATS_OK) {
                text = statusText(loaded, 0, false);
            } else {
                text = different ? o2n_text(UI_Different) : o2n_text(UI_Idle);
            }
        }
        status = new StatusRow(text.c_str());
        list->addItem(status);
        if (opened == O2N_CHEATS_OK) {
            auto *save = new ListItem(o2n_text(UI_Save));
            save->setClickListener([this](u64 keys) { return apply(keys, false); });
            list->addItem(save);
            for (unsigned i = 0; i < profile.count; ++i) {
                auto &entry = profile.entries[i];
                bool hasPatch = std::any_of(entry.levels + 1, entry.levels + entry.count,
                                            [](const auto &level) { return level.body != nullptr; });
                if (!hasPatch) {
                    continue;
                }
                auto *item = rows[i].create(entry);
                rows[i].show(entry, selection[i]);
                item->setClickListener([this, i](u64 keys) {
                    if (!(keys & HidNpadButton_A)) {
                        return false;
                    }
                    const auto &entry = profile.entries[i];
                    unsigned next = selection[i];
                    do {
                        next = (next + 1) % entry.count;
                    } while (next && !entry.levels[next].body);
                    selection[i] = static_cast<unsigned char>(next);
                    rows[i].show(entry, next);
                    dirty = true;
                    warnExit = false;
                    status->setValue(o2n_text(UI_Dirty));
                    return true;
                });
                list->addItem(item);
            }
            auto *remove = new ListItem(o2n_text(UI_Remove));
            remove->setClickListener([this](u64 keys) { return apply(keys, true); });
            list->addItem(remove);
        }
        return frame(o2n_text(UI_Boot), list);
    }

    bool handleInput(u64 keysDown, u64 keysHeld, const HidTouchState &,
                     HidAnalogStickState, HidAnalogStickState) override
    {
        (void)keysHeld;
        if (opened == O2N_CHEATS_OK && (keysDown & HidNpadButton_Plus)) {
            return apply(HidNpadButton_A, false);
        }
        if ((keysDown & HidNpadButton_B) && dirty && !warnExit) {
            warnExit = true;
            status->setValue(o2n_text(UI_UnsavedBack));
            return true;
        }
        return false;
    }

private:
    bool apply(u64 keys, bool remove)
    {
        if (!(keys & HidNpadButton_A)) {
            return false;
        }
        int recovery = 0;
        O2nCheatsResult result = o2n_cheats_save_sd(O2N_CHEATS_SD, folder.c_str(), &profile,
                                                   remove ? nullptr : selection, &recovery);
        if (result == O2N_CHEATS_OK) {
            dirty = false;
            warnExit = false;
        }
        if (remove && result == O2N_CHEATS_OK) {
            std::memset(selection, 0, sizeof(selection));
            for (unsigned i = 0; i < profile.count; ++i) {
                if (rows[i].item) {
                    rows[i].show(profile.entries[i], 0);
                }
            }
        }
        status->setValue(statusText(result, recovery, remove));
        return true;
    }

    O2nCheatSelection selection{};
    CheatRow rows[O2N_CHEATS_ENTRIES]{};
    ListItem *status = nullptr;
    bool dirty = false;
    bool warnExit = false;
};

class LivePage final : public GamePage {
public:
    explicit LivePage(const std::string &folder) : GamePage(folder) {}

    ~LivePage() override
    {
        o2n_cheats_live_reset(&live);
        o2n_cheats_live_close();
    }

    Element *createUI() override
    {
        auto *list = new List();
        status = new StatusRow(opened == O2N_CHEATS_OK ? o2n_text(UI_Disk) :
                               o2n_cheats_error_text(opened));
        list->addItem(status);
        if (opened != O2N_CHEATS_OK) {
            return frame("O2NX-Cheats", list);
        }
        auto *disk = new ListItem(o2n_text(UI_Boot));
        disk->setClickListener([this](u64 keys) {
            if (!(keys & HidNpadButton_A)) {
                return false;
            }
            o2n_cheats_live_reset(&live);
            o2n_cheats_live_close();
            nextPoll = {};
            tsl::changeTo<DiskPage>(folder);
            return true;
        });
        list->addItem(disk);
        hasSlots = std::any_of(profile.entries, profile.entries + profile.count,
                               [](const auto &entry) { return entry.slot >= 0; });
        if (hasSlots) {
            status->setValue(o2n_text(UI_Scanning));
            auto *saveLive = new ListItem(o2n_text(UI_SaveLive));
            saveLive->setClickListener([this](u64 keys) { return saveLiveToBoot(keys); });
            list->addItem(saveLive);
            auto *rescan = new ListItem(o2n_text(UI_Rescan));
            rescan->setClickListener([this](u64 keys) {
                if (!(keys & HidNpadButton_A)) {
                    return false;
                }
                o2n_cheats_live_reset(&live);
                nextPoll = {};
                state = O2N_LIVE_UNAVAILABLE;
                return true;
            });
            list->addItem(rescan);
            list->addItem(new CategoryHeader(o2n_text(UI_Toggles)));
        }
        for (unsigned i = 0; i < profile.count; ++i) {
            auto &entry = profile.entries[i];
            if (entry.slot < 0) {
                continue;
            }
            auto *item = rows[i].create(entry);
            item->setValue("—", true);
            item->setClickListener([this, i](u64 keys) { return changeLevel(i, keys); });
            list->addItem(item);
        }
        return frame(o2n_text(UI_Settings), list);
    }

    void update() override
    {
        if (!hasSlots) {
            return;
        }
        if (generation != showGeneration) {
            generation = showGeneration;
            o2n_cheats_live_reset(&live);
            nextPoll = {};
        }
        auto now = std::chrono::steady_clock::now();
        if (now < nextPoll) {
            return;
        }
        state = o2n_cheats_live_step(&live, &profile);
        if (state != O2N_LIVE_SCANNING) {
            nextPoll = now + std::chrono::milliseconds(600);
        }
        status->setValue(state == O2N_LIVE_READY ? o2n_text(UI_Ready) :
                         state == O2N_LIVE_SCANNING ? o2n_text(UI_Scanning) :
                         o2n_text(UI_Offline));
        for (unsigned i = 0; i < profile.count; ++i) {
            if (rows[i].item) {
                if (state == O2N_LIVE_READY) {
                    rows[i].show(profile.entries[i], currentLevel(i));
                } else {
                    rows[i].item->setValue("—", true);
                }
            }
        }
    }

private:
    unsigned currentLevel(unsigned i) const
    {
        const auto &entry = profile.entries[i];
        unsigned level = 0;
        while (level < entry.count && entry.levels[level].slot_value != live.values[entry.slot]) {
            ++level;
        }
        return level;
    }

    bool changeLevel(unsigned i, u64 keys)
    {
        if (!(keys & HidNpadButton_A) || state != O2N_LIVE_READY) {
            return false;
        }
        const auto &entry = profile.entries[i];
        unsigned current = currentLevel(i);
        unsigned next = current == entry.count ? 0 : (current + 1) % entry.count;
        if (o2n_cheats_live_write(&live, &profile, i, next)) {
            rows[i].show(entry, next);
        } else {
            status->setValue(o2n_text(UI_WriteFailed));
            state = O2N_LIVE_UNAVAILABLE;
        }
        nextPoll = std::chrono::steady_clock::now() + std::chrono::milliseconds(600);
        return true;
    }

    bool saveLiveToBoot(u64 keys)
    {
        if (!(keys & HidNpadButton_A) || state != O2N_LIVE_READY) {
            return false;
        }
        O2nCheatSelection selection{};
        int different = 0;
        if (o2n_cheats_load_sd(O2N_CHEATS_SD, folder.c_str(), &profile,
                               selection, &different) != O2N_CHEATS_OK) {
            std::memset(selection, 0, sizeof(selection));
        }
        for (unsigned i = 0; i < profile.count; ++i) {
            const auto &entry = profile.entries[i];
            if (entry.slot < 0) {
                continue;
            }
            unsigned level = currentLevel(i);
            if (level < entry.count && (level == 0 || entry.levels[level].body != nullptr)) {
                selection[i] = static_cast<unsigned char>(level);
            }
        }
        int recovery = 0;
        O2nCheatsResult result = o2n_cheats_save_sd(O2N_CHEATS_SD, folder.c_str(), &profile,
                                                   selection, &recovery);
        status->setValue(statusText(result, recovery, false));
        nextPoll = std::chrono::steady_clock::now() + std::chrono::milliseconds(2000);
        return true;
    }

    O2nCheatLive live{};
    O2nCheatLiveState state = O2N_LIVE_UNAVAILABLE;
    CheatRow rows[O2N_CHEATS_ENTRIES]{};
    ListItem *status = nullptr;
    std::chrono::steady_clock::time_point nextPoll{};
    unsigned generation = 0;
    bool hasSlots = false;
};

class GamesPage final : public tsl::Gui {
public:
    Element *createUI() override
    {
        auto *frame = new OverlayFrame("O2NX-Cheats", o2n_text(UI_Games));
        auto *list = new List();
        auto catalog = std::make_unique<O2nCheatCatalog>();
        O2nCheatsResult result = o2n_cheats_discover(O2N_CHEATS_SD, catalog.get());
        if (result != O2N_CHEATS_OK) {
            list->addItem(new CategoryHeader(o2n_cheats_error_text(result)));
        } else if (!catalog->count) {
            list->addItem(new CategoryHeader(o2n_text(UI_Empty)));
        }
        if (catalog->skipped) {
            list->addItem(new CategoryHeader(o2n_text(UI_Skipped), false));
            for (unsigned i = 0; i < catalog->skipped_listed; ++i) {
                list->addItem(new InfoRow(catalog->skipped_folders[i], o2n_text(UI_Invalid)));
            }
        }
        for (unsigned i = 0; i < catalog->count; ++i) {
            const auto &game = catalog->games[i];
            std::string badge = std::to_string(game.count);
            if (game.has_live) {
                badge += " · ";
                badge += o2n_text(UI_LiveTag);
            }
            auto *item = new ListItem(game.name, badge);
            item->setClickListener([folder = std::string(game.folder),
                                    hasLive = game.has_live != 0](u64 keys) {
                if (!(keys & HidNpadButton_A)) {
                    return false;
                }
                if (hasLive) {
                    tsl::changeTo<LivePage>(folder);
                } else {
                    tsl::changeTo<DiskPage>(folder);
                }
                return true;
            });
            list->addItem(item);
        }
        frame->setContent(list);
        return frame;
    }
};

} // namespace

class Overlay final : public tsl::Overlay {
public:
    void initServices() override
    {
        mounted = R_SUCCEEDED(fsdevMountSdmc());
        if (mounted && R_SUCCEEDED(setInitialize())) {
            u64 code;
            SetLanguage language;
            if (R_SUCCEEDED(setGetSystemLanguage(&code)) &&
                R_SUCCEEDED(setMakeLanguage(code, &language)) &&
                (language == SetLanguage_ZHCN || language == SetLanguage_ZHHANS ||
                 language == SetLanguage_ZHTW || language == SetLanguage_ZHHANT)) {
                if (!o2n_lang_load("sdmc:/switch/.overlays/lang/O2NX-Cheats/zh-Hans.ini")) {
                    o2n_lang_load("sdmc:/switch/.overlays/lang/O2N-Cheats/zh-Hans.ini");
                }
            }
            setExit();
        }
    }

    void exitServices() override
    {
        o2n_cheats_live_close();
        if (mounted) {
            fsdevUnmountDevice("sdmc");
        }
    }

    void onShow() override { ++showGeneration; }
    void onHide() override { o2n_cheats_live_close(); }

    std::unique_ptr<tsl::Gui> loadInitialGui() override
    {
        return std::make_unique<GamesPage>();
    }

private:
    bool mounted = false;
};

} // namespace o2n::cheats

int main(int argc, char **argv)
{
    return tsl::loop<o2n::cheats::Overlay>(argc, argv);
}
