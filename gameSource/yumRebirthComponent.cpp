#include "yumRebirthComponent.h"
#include "yummyLife.h"

#include "minorGems/game/Font.h"
#include "minorGems/game/game.h"

#include "minorGems/util/stringUtils.h"
#include "minorGems/util/SettingsManager.h"

#include "CheckboxButton.h"

#include <string>
#include <unordered_map>

using Options = yumRebirthComponent::Options;

extern Font *smallFont;

static bool enabled = false;
static Options currentOptions = 0;

static struct {
    Options option;
    const char *label;
} optionInfo[] = {
    { yumRebirthComponent::BIOME_ARCTIC,      "ARCTIC"      },
    { yumRebirthComponent::BIOME_LANGUAGE,    "LANGUAGE"    },
    { yumRebirthComponent::BIOME_JUNGLE,      "JUNGLE"      },
    { yumRebirthComponent::BIOME_DESERT,      "DESERT"      },
    { yumRebirthComponent::GENDER_FEMALE,     "FEMALE"      },
    { yumRebirthComponent::GENDER_MALE,       "MALE"        },
    { yumRebirthComponent::REGION_MAIN,       "MAIN AREA"   },
    { yumRebirthComponent::REGION_DONKEYTOWN, "DONKEY TOWN" }
};

std::unordered_map<Options, const char*> optionLabelMapping = [] {
    std::unordered_map<Options, const char*> labels;
    for (auto &info : optionInfo) {
        labels[info.option] = info.label;
    }
    return labels;
}();

std::unordered_map<std::string, Options> configNameMapping = [] {
    std::unordered_map<std::string, Options> map;
    for (auto &info : optionInfo) {
        // remove whitespace since we can't parse that in the config file
        std::string label;
        for (const char *c = info.label; *c; c++) {
            if (*c != ' ') {
                label.push_back(*c);
            }
        }
        map[label] = info.option;
    }
    return map;
}();

yumRebirthComponent::yumRebirthComponent(Font *font, double x, double y,
                                         double offX, double offY, Layout layout)
    : PageComponent(x, y), mFont(font), mLayout(layout),
      mEnabledCheckbox(0, 0, 4.0) {

    addComponent(&mEnabledCheckbox);
    mEnabledCheckbox.addActionListener(this);
    mEnabledCheckbox.setMouseOverTip(
        translateWithDefault("enableAutoDieTip", "CHOOSE WHICH BIRTHS TO KEEP"));
    mEnabledCheckbox.setMouseOverTipB(
        translateWithDefault("disableAutoDieTip", "KEEP EVERY LIFE WITHOUT CLEARING YOUR CHOICES"));

    // now talking in relative coordinates for future rendering
    x = offX; y = offY;
    auto addOption = [&](Options option) {
        CheckboxButton *checkbox = new CheckboxButton(x, y, 4.0);
        addComponent(checkbox);
        checkbox->addActionListener(this);
        mOptionCheckboxes.push_back(OptionCheckbox{option, checkbox});
        y -= layout == Sidebar ? 60 : 35;
    };

    addOption(BIOME_ARCTIC);
    addOption(BIOME_LANGUAGE);
    addOption(BIOME_JUNGLE);
    addOption(BIOME_DESERT);
    
    x = offX + (layout == Sidebar ? 168 : 240); y = offY;
    addOption(GENDER_FEMALE);
    addOption(GENDER_MALE);

    y -= 15;
    addOption(REGION_MAIN);
    addOption(REGION_DONKEYTOWN);
    syncCheckboxes();
}

yumRebirthComponent::~yumRebirthComponent() {
    for (auto optbox : mOptionCheckboxes) {
        delete optbox.checkbox;
    }
}

bool yumRebirthComponent::isEnabled() {
    return enabled;
}

void yumRebirthComponent::onMakeActive() {
    syncCheckboxes();
}

// Child controls draw before their parent and may receive another click before
// the next frame. Sync immediately when the page opens or the selection changes.
void yumRebirthComponent::syncCheckboxes() {
    mEnabledCheckbox.setToggled(enabled);
    for (auto optbox : mOptionCheckboxes) {
        bool on = currentOptions & optbox.option;
        optbox.checkbox->setToggled(on);
        optbox.checkbox->setVisible(enabled);
    }
}

void yumRebirthComponent::draw() {
    setDrawColor(1, 1, 1, 1.0);

    if (enabled) {
        Font *optionFont = mLayout == Sidebar ? smallFont : mFont;
        for (auto optbox : mOptionCheckboxes) {
            doublePair pos = optbox.checkbox->getCenter();
            if (mLayout == Sidebar) {
                const char *group = nullptr;
                if (optbox.option == BIOME_ARCTIC) group = translateWithDefault("birthBiome", "BIOME");
                if (optbox.option == GENDER_FEMALE) group = translateWithDefault("birthSex", "SEX");
                if (optbox.option == REGION_MAIN) group = translateWithDefault("birthRegion", "REGION");
                if (group) {
                    setDrawColor(1, 0.75, 0.2, 1);
                    optionFont->drawString(group, {pos.x - 16, pos.y + 34}, alignLeft);
                    setDrawColor(1, 1, 1, 1);
                }
            }
            pos.x += 24;
            optionFont->drawString(optionLabelMapping[optbox.option], pos, alignLeft);
        }
    }

    doublePair pos = mEnabledCheckbox.getCenter();
    pos.x += 24;
    const char *label = enabled && mLayout == Standard ? "AUTO /DIE UNLESS:" : "AUTO /DIE";
    mFont->drawString(label, pos, alignLeft);
}

void yumRebirthComponent::setOption(Options option, bool on) {
    // single choice options
    if (option & GENDER_ALL) {
        currentOptions &= ~GENDER_ALL;
    } else if (option & REGION_ALL) {
        currentOptions &= ~REGION_ALL;
    }

    if (on) {
        currentOptions |= option;
    } else {
        currentOptions &= ~option;
    }

    // all biomes = no preference
    if ((currentOptions & BIOME_ALL) == BIOME_ALL) {
        currentOptions &= ~BIOME_ALL;
    }
}

void yumRebirthComponent::actionPerformed(GUIComponent *inTarget) {
    if (inTarget == &mEnabledCheckbox) {
        enabled = mEnabledCheckbox.getToggled();
        syncCheckboxes();
        return;
    }

    for (auto optbox : mOptionCheckboxes) {
        if (inTarget == optbox.checkbox) {
            bool on = optbox.checkbox->getToggled();
            setOption(optbox.option, on);
            syncCheckboxes();
            return;
        }
    }
}

bool yumRebirthComponent::evaluateLife(char race, bool isFemale, bool isDonkeyTown) {
    if (!enabled) {
        return true;
    }

    Options biome;
    switch (race) {
        case 'A': biome = BIOME_DESERT; break;
        case 'C': biome = BIOME_JUNGLE; break;
        case 'D': biome = BIOME_LANGUAGE; break;
        case 'F': biome = BIOME_ARCTIC; break;
        default:  biome = BIOME_ALL; break;
    }

    if ((currentOptions & BIOME_ALL) != 0 && (biome & currentOptions) == 0) {
        return false;
    }

    Options gender = isFemale ? GENDER_FEMALE : GENDER_MALE;
    if ((currentOptions & GENDER_ALL) != 0 && (gender & currentOptions) == 0) {
        return false;
    }

    Options region = isDonkeyTown ? REGION_DONKEYTOWN : REGION_MAIN;
    if ((currentOptions & REGION_ALL) != 0 && (region & currentOptions) == 0) {
        return false;
    }

    return true;
}

void yumRebirthComponent::registerDefaults(std::vector<std::string> &options) {
    std::vector<std::string> filteredOptions;
    for (auto &option : options) {
        auto it = configNameMapping.find(option);
        if (it != configNameMapping.end()) {
            setOption(it->second, true);
            filteredOptions.push_back(option);
        }
    }
    options = filteredOptions;
    enabled = (currentOptions != 0);
}
