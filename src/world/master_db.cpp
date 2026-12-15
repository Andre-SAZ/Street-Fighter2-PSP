#include "world/master_db.h"

namespace sf2::world {

namespace {

using sf2::core::CharacterId;
using sf2::core::MoveId;

constexpr MasterDef kMasterTable[kTotalMasterSlots] = {
    // 0. RYU (Active)
    MasterDef{
        MasterId::Ryu, "RYU", "ETERNAL WANDERER", "JAPAN", true, CharacterId::Ryu,
        {MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Shoryuken}, {0, 2, 4},
        236, 240, 248, 220, 44, 48,
        "TRUE STRENGTH LIES IN MASTERING THE BASICS.",
        "SHOW ME YOUR FIGHTING SPIRIT! DO NOT HOLD BACK!",
        "FOCUS YOUR KI INTO YOUR PALMS AND STRIKE FORWARD!"
    },
    // 1. KEN (Active)
    MasterDef{
        MasterId::Ken, "KEN", "FIERY U.S. CHAMP", "U.S.A.", true, CharacterId::Ken,
        {MoveId::Shoryuken, MoveId::Tatsumaki, MoveId::Hadouken}, {1, 3, 5},
        226, 46, 52, 245, 205, 58,
        "HEY! READY TO TURN UP THE HEAT IN METRO CITY?",
        "COME ON! LET US SEE IF YOU CAN KEEP UP WITH ME!",
        "PUT EVERYTHING INTO ONE RISING DRAGON UPPERCUT!"
    },
    // 2. CHUN-LI (Active)
    MasterDef{
        MasterId::ChunLi, "CHUN-LI", "ICPO INVESTIGATOR", "CHINA", true, CharacterId::ChunLi,
        {MoveId::LightningLegs, MoveId::Kikoken, MoveId::None}, {0, 2, 0},
        48, 124, 232, 245, 214, 72,
        "SPEED AND FOOTWORK DECIDE THE FIGHT BEFORE POWER!",
        "READY FOR SPARRING? WATCH MY KICK COMBINATIONS!",
        "SHIFT YOUR WEIGHT LIGHTLY AND UNLEASH RAPID KICKS!"
    },
    // 3. GUILE (Active)
    MasterDef{
        MasterId::Guile, "GUILE", "AIR FORCE MAJOR", "U.S.A.", true, CharacterId::Guile,
        {MoveId::SonicBoom, MoveId::FlashKick, MoveId::None}, {1, 3, 0},
        72, 146, 74, 242, 208, 64,
        "STAY CALM, HOLD YOUR GROUND, AND WAIT FOR AN OPENING.",
        "STEP INTO THE RING, ROOKIE. SHOW ME YOUR DEFENSE!",
        "SLICE THE AIR WITH PRECISION — SONIC BOOM!"
    },
    // 4. E. HONDA (Active)
    MasterDef{
        MasterId::Honda, "E.HONDA", "GRAND SUMO RIKISHI", "JAPAN", true, CharacterId::Honda,
        {MoveId::SumoHeadbutt, MoveId::None, MoveId::None}, {1, 0, 0},
        68, 138, 214, 236, 62, 54,
        "GAHAHA! SUMO IS THE GREATEST MARTIAL ART ON EARTH!",
        "PLANT YOUR FEET! TRY TO PUSH ME BACK IF YOU CAN!",
        "LAUNCH FORWARD LIKE A CANNONBALL — SUMO HEADBUTT!"
    },
    // 5. BLANKA (Active)
    MasterDef{
        MasterId::Blanka, "BLANKA", "AMAZON BEAST", "BRAZIL", true, CharacterId::Blanka,
        {MoveId::RollingAttack, MoveId::None, MoveId::None}, {1, 0, 0},
        72, 198, 68, 238, 128, 36,
        "GROWL... THE CITY STREETS ARE LOUD, BUT GOOD FOR HUNTING!",
        "UWOOH! DO NOT BLINK OR MY CLAWS WILL CATCH YOU!",
        "CURL TIGHT AND SPIN STRAIGHT THROUGH THEIR GUARD!"
    },
    // 6. ZANGIEF (Active)
    MasterDef{
        MasterId::Zangief, "ZANGIEF", "RED CYCLONE", "U.S.S.R.", true, CharacterId::Zangief,
        {MoveId::SpinningPiledriver, MoveId::None, MoveId::None}, {2, 0, 0},
        208, 48, 44, 244, 196, 56,
        "MUSCLE POWER PROTECTS EVERYTHING! TRAIN YOUR BODY!",
        "COME CLOSER, LITTLE COMRADE! ESCAPE MY GRASP!",
        "GRAB TIGHT, LEAP TO THE SKY — SPINNING PILEDRIVER!"
    },
    // 7. DHALSIM (Active)
    MasterDef{
        MasterId::Dhalsim, "DHALSIM", "YOGA MASTER", "INDIA", true, CharacterId::Dhalsim,
        {MoveId::YogaFire, MoveId::None, MoveId::None}, {1, 0, 0},
        232, 164, 52, 224, 56, 48,
        "BREATHE DEEPLY. LET MEDITATION GUIDE YOUR FLAME.",
        "TEST YOUR REACH AND PATIENCE AGAINST MY YOGA!",
        "EXHALE INNER HEAT INTO A BURNING YOGA FIRE!"
    },
    // 8. BALROG (Active)
    MasterDef{
        MasterId::Balrog, "BALROG", "HEAVYWEIGHT BRAWLER", "U.S.A.", true, CharacterId::Balrog,
        {MoveId::DashStraight, MoveId::None, MoveId::None}, {2, 0, 0},
        52, 92, 188, 228, 48, 48,
        "OUTTA MY WAY UNLESS YOU GOT PRIZE MONEY ON THE LINE!",
        "ONE PUNCH IS ALL I NEED TO KNOCK YOU OUT COLD!",
        "STEP IN LOW AND CRUSH 'EM WITH A DASH STRAIGHT!"
    },
    // 9. VEGA (Active)
    MasterDef{
        MasterId::Vega, "VEGA", "SPANISH MATADOR", "SPAIN", true, CharacterId::Vega,
        {MoveId::FlyingBarcelona, MoveId::None, MoveId::None}, {2, 0, 0},
        178, 68, 162, 242, 212, 78,
        "TRUE BEAUTY IN COMBAT DEMANDS GRACE AND SPEED.",
        "TRY TO TOUCH ME BEFORE MY CLAW MARKS YOUR DEFEAT!",
        "SOAR ABOVE THEIR PATHETIC REACH — FLYING BARCELONA!"
    },
    // 10. SAGAT (Active)
    MasterDef{
        MasterId::Sagat, "SAGAT", "EMPEROR OF MUAY THAI", "THAILAND", true, CharacterId::Sagat,
        {MoveId::TigerShot, MoveId::Shoryuken, MoveId::None}, {2, 4, 0},
        224, 154, 48, 52, 82, 184,
        "ONLY THOSE WHO KNOW DEFEAT CAN SEEK TRUE VICTORY.",
        "STAND BEFORE THE EMPEROR! SURVIVE MY TIGER SHOT!",
        "STRIKE FASTER THAN ANY FIREBALL — TIGER SHOT!"
    },
    // 11. M. BISON (Active)
    MasterDef{
        MasterId::Bison, "M.BISON", "SHADALOO OVERLORD", "THAILAND", true, CharacterId::Bison,
        {MoveId::PsychoCrusher, MoveId::None, MoveId::None}, {3, 0, 0},
        188, 32, 46, 216, 224, 236,
        "YOU DARE SEEK THE ULTIMATE SECRET OF PSYCHO POWER?",
        "WITNESS MY MIGHT AND BOW BEFORE SHADALOO!",
        "ENGULF YOUR BODY IN DARK FLAME — PSYCHO CRUSHER!"
    },
    // 12. CAMMY (New Challenger — Placeholder / Locked)
    MasterDef{
        MasterId::Cammy, "CAMMY", "DELTA RED OPERATIVE", "ENGLAND", false, CharacterId::ChunLi,
        {MoveId::None, MoveId::None, MoveId::None}, {0, 0, 0},
        62, 168, 102, 224, 46, 56,
        "MISSION IN PROGRESS. RETURN WHEN NEW CHALLENGERS ARRIVE.",
        "", ""
    },
    // 13. FEI LONG (New Challenger — Placeholder / Locked)
    MasterDef{
        MasterId::FeiLong, "FEI LONG", "KUNG FU ACTION STAR", "HONG KONG", false, CharacterId::Ryu,
        {MoveId::None, MoveId::None, MoveId::None}, {0, 0, 0},
        46, 48, 56, 238, 182, 58,
        "FILMING ON SET. RETURN WHEN NEW CHALLENGERS ARRIVE.",
        "", ""
    },
    // 14. DEE JAY (New Challenger — Placeholder / Locked)
    MasterDef{
        MasterId::DeeJay, "DEE JAY", "SOUTHERN COMET", "JAMAICA", false, CharacterId::Guile,
        {MoveId::None, MoveId::None, MoveId::None}, {0, 0, 0},
        236, 132, 38, 245, 236, 78,
        "ON WORLD CONCERT TOUR. RETURN WHEN NEW CHALLENGERS ARRIVE.",
        "", ""
    },
    // 15. T. HAWK (New Challenger — Placeholder / Locked)
    MasterDef{
        MasterId::THawk, "T.HAWK", "THUNDERFOOT WARRIOR", "MEXICO", false, CharacterId::Zangief,
        {MoveId::None, MoveId::None, MoveId::None}, {0, 0, 0},
        86, 118, 176, 214, 72, 48,
        "GUARDING SACRED PLAINS. RETURN WHEN NEW CHALLENGERS ARRIVE.",
        "", ""
    },
    // 16. AKUMA (Hidden 17th Slot — Placeholder / Locked)
    MasterDef{
        MasterId::Akuma, "AKUMA", "MASTER OF THE FIST", "UNKNOWN", false, CharacterId::Ryu,
        {MoveId::None, MoveId::None, MoveId::None}, {0, 0, 0},
        48, 44, 58, 214, 32, 36,
        "ONLY THOSE WHO WALK THE SATSUI NO HADO MAY PASS...",
        "", ""
    },
};

}  // namespace

const MasterDef& get_master_def(MasterId id) {
    const uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= kTotalMasterSlots) {
        return kMasterTable[0];
    }
    return kMasterTable[idx];
}

const char* get_move_display_name(sf2::core::MoveId id) {
    switch (id) {
        case MoveId::None:               return "--- EMPTY ---";
        case MoveId::Hadouken:           return "HADOUKEN";
        case MoveId::Shoryuken:          return "SHORYUKEN";
        case MoveId::Tatsumaki:          return "TATSUMAKI";
        case MoveId::SonicBoom:          return "SONIC BOOM";
        case MoveId::FlashKick:          return "FLASH KICK";
        case MoveId::Kikoken:            return "KIKOKEN";
        case MoveId::LightningLegs:      return "LIGHTNING LEGS";
        case MoveId::SumoHeadbutt:       return "SUMO HEADBUTT";
        case MoveId::RollingAttack:      return "ROLLING ATTACK";
        case MoveId::SpinningPiledriver: return "PILEDRIVER";
        case MoveId::YogaFire:           return "YOGA FIRE";
        case MoveId::DashStraight:       return "DASH STRAIGHT";
        case MoveId::TigerShot:          return "TIGER SHOT";
        case MoveId::FlyingBarcelona:    return "BARCELONA CLAW";
        case MoveId::PsychoCrusher:      return "PSYCHO CRUSHER";
        default:                         return "BASIC TECH";
    }
}

}  // namespace sf2::world
