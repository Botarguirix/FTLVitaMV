// Event database: <event>, <eventList>, <textList>, <ship> encounters and sector descriptions
// from the game's event XML. Format notes: docs/formats/events.md.
// Events are stored in one pool; inline events (inside <choice>, <destroyed>, ...) get anonymous
// entries. References by name are resolved at load time (EventRef = pool index or list index).
#pragma once
#include <stdint.h>

#include <string>

#include "core/str.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace core { class Pak; struct XmlNode; class Rng; }

namespace data {

class TextDb;

// Reference to an event or an event list. kind None = no event.
struct EventRef {
    enum Kind : uint8_t { None, Event, List, Named } kind = None;
    int index = -1;
    core::Str name;  // unresolved name (Named) until link()
};

// Text: literal, text id, or random pick from a textList.
struct TextRef {
    core::Str literal, id, list;
    core::Str planet;  // <text planet=LIST>: backdrop planet image list (NONE = no planet)
    bool empty() const { return literal.empty() && id.empty() && list.empty(); }
};

struct ItemMod {
    core::Str type;  // fuel / missiles / drones / scrap
    int min = 0, max = 0;
};

struct EventDamage {
    int amount = 0;           // hull damage (negative = repair)
    core::Str system;       // "" / random / room / <system name>
    core::Str effect;       // fire / breach / random
};

struct EventStatus {
    core::Str type, target, system;  // limit/divide/loss/clear, player/enemy
    int amount = 0;
};

struct ChoiceDef {
    TextRef text;
    EventRef event;
    core::Str req;  // system / race / blueprint / list name
    int lvl = 0, maxLvl = 0;
    bool hasLvl = false, hasMaxLvl = false;  // mod variables tell lvl="0" from no lvl
    int maxGroup = -1;  // max_group: of the choices sharing a group only the first valid one shows
    bool hidden = false, blue = true;
};

// Hyperspace <variable> / <metaVariable>: a number the mod's events set and its choices test.
struct VarOp {
    core::Str name;
    core::Str from;  // op "mul": the variable to multiply by
    char op = 's';   // s = set, a = add, m = multiply by `from`, r = set to a value in [val, max]
    int val = 0, max = 0;
};

// One entry of a Hyperspace <loadEventList>: an event and the condition to take it.
struct LoadOption {
    EventRef ref;
    core::Str req;
    int lvl = 0, maxLvl = 0;
    bool hasLvl = false, hasMaxLvl = false;
};

struct EventAlias {
    core::Str from, to;
    bool jumpClear = false;  // forgotten on the next jump
};

// <triggeredEvent>: an event that happens after some game seconds or some jumps.
struct TimerDef {
    core::Str name, event;
    int minTime = 0, maxTime = 0, jumps = 0, loops = 0;
    bool thisFight = false, clearOnJump = false;
    bool visible = false;  // has a <triggeredEventBox>: the player sees the countdown
    TextRef label;         // its <tooltip>
};

struct EventDef {
    std::vector<VarOp> vars;
    std::vector<TimerDef> timers;
    std::vector<core::Str> clearTimers;  // <clearTriggeredEvent name=>
    uint8_t recall = 0;                  // <recallBoarders>: 1 the player's crew, 2 the enemy's, 3 both
    // Hyperspace event commands.
    std::vector<std::pair<core::Str, core::Str>> transforms;  // <transformRace class=from>to
    std::vector<EventAlias> aliases;                          // <eventAlias name=from>to
    std::vector<core::Str> queued;                            // <queueEvent>: shown after this one
    bool instantEscape = false;                               // the enemy ship leaves at once
    // Hyperspace <loadEvent> / <loadEventList>: the story goes on at another event.
    std::vector<LoadOption> loads;
    bool loadFirst = false;  // the first entry whose condition holds, else a random one of those
    core::Str storeId;  // <store>ID</store>: a Hyperspace custom store
    core::Str name;
    TextRef text;
    bool unique = false;
    core::Str shipLoad;      // <ship load=...>
    bool hasShip = false;      // a <ship> tag is present (without load: changes hostility of the current ship)
    bool shipHostile = false;
    std::vector<ChoiceDef> choices;
    std::vector<ItemMod> items;
    bool itemsSteal = false;     // <item_modify steal="true">: takes what you have, never refused
    core::Str rewardLevel, rewardType;  // <autoReward level>type</autoReward> (level LOW / MED / HIGH / RANDOM)
    std::vector<EventDamage> damage;
    int crewAmount = 0;          // <crewMember amount=> (-1 with class traitor: one of yours turns hostile)
    core::Str crewClass;
    core::Str crewNameId;      // <crewMember id=name_X>: a named crew member (text id)
    int crewSkills = 0;          // all_skills="N": every skill at level N
    int crewSkill[6] = {-1, -1, -1, -1, -1, -1};  // pilot= engines= shields= weapons= repair= combat= (-1 unset)
    core::Str weapon, drone, augment;  // given items (may be "RANDOM" or a list name)
    core::Str removeItem;      // <remove name=>: weapon / drone / augment taken away
    bool removeCrew = false;
    core::Str removeCrewClass;  // <removeCrew class=>: that race if aboard
    bool removeCrewClone = false;  // <clone>true</clone>: a clone bay brings them back
    TextRef removeCrewCloneText;  // shown when the clone bay does
    int boardersMin = 0, boardersMax = 0;
    core::Str boardersClass;
    core::Str environment;     // nebula / asteroid / sun / pulsar / storm / PDS
    core::Str envTarget;       // PDS target (player/enemy/all)
    bool store = false, repair = false, distress = false, revealMap = false, secretSector = false;
    int modifyPursuit = 0;
    std::vector<EventStatus> status;
    core::Str quest;           // <quest event=...>
    core::Str unlockShip;
    core::Str upgradeSystem; int upgradeAmount = 0;
    core::Str imgBack, imgPlanet;  // <img back=LIST planet=LIST> backdrop image lists ("" = default)
};

// One <imageList> entry: image path under img/ and the size to draw it at (original 1280x720 space).
struct ListImage {
    core::Str path;  // e.g. "img/stars/planet_red.png"
    int w = 0, h = 0;
};

struct ShipEventDef {
    core::Str name, autoBlueprint;  // blueprint name or blueprintList
    EventRef destroyed, deadCrew, surrender, escape, gotaway;
    float surrenderChance = 0, escapeChance = 0;
    int surrenderMin = 0, surrenderMax = 0, escapeMin = 0, escapeMax = 0;
    float escapeTimer = 0;  // >0: escapes after this many seconds regardless
    bool hasSurrender = false, hasEscape = false;
};

struct SectorEventCount {
    core::Str name;
    int min = 0, max = 0;
};

struct SectorDesc {
    core::Str name, nameId, shortId;
    int minSector = 0;
    bool unique = false;
    core::Str startEvent;
    std::vector<SectorEventCount> events;
    std::vector<core::Str> tracks;  // <trackList> music track names (data/sounds.xml <music>)
};

class EventDb {
public:
    bool load(const core::Pak& pak);
    bool isVariable(const char* name) const { return varNames_.count(core::Str::find(name)) != 0; }
    const std::vector<VarOp>& variableDefaults() const { return varDefaults_; }
    // Parse one document (tests / mods). Call link() after the last one.
    void addDocument(const core::XmlNode* root);
    void link();

    EventRef find(const char* name) const;  // event or list by name
    // Picks a concrete event: lists choose a random entry (recursively).
    int resolve(const EventRef& r, core::Rng& rng) const;  // pool index or -1
    const EventDef& event(int i) const { return pool_[size_t(i)]; }
    int eventCount() const { return int(pool_.size()); }
    const ShipEventDef* ship(const char* name) const;
    const SectorDesc* sector(const char* name) const;
    const std::vector<core::Str>* sectorType(const char* name) const;
    // <imageList> by name (BACKGROUND, PLANET, BG_DARK, ...); the iPad variants are skipped.
    const std::vector<ListImage>* imageList(const char* name) const;
    // Text: literal, id lookup or random textList entry.
    std::string text(const TextRef& t, const TextDb& db, core::Rng& rng) const;

private:
    int parseEvent(const core::XmlNode* n);  // returns pool index
    TextRef parseText(const core::XmlNode* n) const;
    EventRef parseRef(const core::XmlNode* n);  // <event load=> or inline <event>
    void linkRef(EventRef& r) const;

    std::vector<EventDef> pool_;
    std::vector<VarOp> varDefaults_;
    std::unordered_set<const char*, core::PtrHash> varNames_;
    VarOp parseVar(const core::XmlNode* n);
    std::unordered_map<const char*, int, core::PtrHash> byName_;                    // event name -> pool
    std::unordered_map<const char*, std::vector<EventRef>, core::PtrHash> lists_;   // eventList name -> entries
    std::unordered_map<const char*, std::vector<TextRef>, core::PtrHash> textLists_;
    std::unordered_map<const char*, ShipEventDef, core::PtrHash> ships_;
    std::unordered_map<const char*, SectorDesc, core::PtrHash> sectors_;
    std::unordered_map<const char*, std::vector<core::Str>, core::PtrHash> sectorTypes_;
    std::unordered_map<const char*, std::vector<ListImage>, core::PtrHash> imageLists_;
};

}  // namespace data
