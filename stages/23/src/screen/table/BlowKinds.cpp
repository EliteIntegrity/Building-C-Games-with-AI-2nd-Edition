// From playtest 4: which kind of blow each card and each enemy's move
// strikes, by its id, as Blows.h says.
#include <cstddef>       // std::size_t, for how long a list is
#include <string_view>   // std::string_view, for the ids in the lists
#include "Blows.h"

namespace screen::table
{

namespace
{

// A card's or a move's id, and the kind of blow it strikes
struct Striker
{
    std::string_view id;
    BlowKind kind;
};

// What a mended card's id ends with, after its card's
constexpr std::string_view MENDED = "_mended";

// The caver's attacks, by their cards' ids
constexpr Striker CARDS[] = {
    {"pick_swing", BlowKind::Swing},
    {"blind_swing", BlowKind::Swing},
    {"lantern_swing", BlowKind::Swing},
    {"follow_through", BlowKind::Swing},
    {"crowbar", BlowKind::Swing},
    {"by_lamplight", BlowKind::Swing},
    {"heavy_hammer", BlowKind::Hammer},
    {"single_jack", BlowKind::Hammer},
    {"double_jack", BlowKind::Hammer},
    {"sledgehammer", BlowKind::Hammer},
    {"aimed_blow", BlowKind::Hammer},
    {"thrown_rock", BlowKind::Thrown},
    {"scree", BlowKind::Thrown},
    {"rockfall", BlowKind::Thrown},
    {"splinter", BlowKind::Thrown},
    {"chisel_strike", BlowKind::Stab},
    {"point_chisel", BlowKind::Stab},
    {"chip_away", BlowKind::Stab},
    {"knife_in_the_dark", BlowKind::Stab},
    {"strike_unseen", BlowKind::Stab},
    {"barbed_hook", BlowKind::Stab},
    {"gaff_hook", BlowKind::Stab},
    {"stone_saw", BlowKind::Claw},
    {"blasting_charge", BlowKind::Blast},
    {"lights_out", BlowKind::Blast},
};

// The enemies' moves that strike their own kind of blow, as
// "enemy/move"
constexpr Striker OWN_MOVES[] = {
    {"silt_crab/snap", BlowKind::Claw},
    {"silt_crab/pinch", BlowKind::Claw},
};

// Every other enemy's moves, by the moves' ids
constexpr Striker MOVES[] = {
    {"bite", BlowKind::Bite},
    {"fang", BlowKind::Bite},
    {"nip", BlowKind::Bite},
    {"nibble", BlowKind::Bite},
    {"snap", BlowKind::Bite},
    {"latch", BlowKind::Bite},
    {"grind", BlowKind::Bite},
    {"engulf", BlowKind::Bite},
    {"devour", BlowKind::Bite},
    {"claw", BlowKind::Claw},
    {"slash", BlowKind::Claw},
    {"grab", BlowKind::Claw},
    {"reach", BlowKind::Claw},
    {"grasp", BlowKind::Claw},
    {"pinch", BlowKind::Claw},
    {"swoop", BlowKind::Swoop},
    {"wingbeat", BlowKind::Swoop},
    {"dust", BlowKind::Swoop},
    {"crush", BlowKind::Hammer},
    {"slam", BlowKind::Hammer},
    {"kick", BlowKind::Hammer},
    {"pick", BlowKind::Swing},
    {"cleave", BlowKind::Swing},
    {"lash", BlowKind::Lash},
    {"thrash", BlowKind::Lash},
    {"sting", BlowKind::Stab},
    {"brand", BlowKind::Stab},
    {"spit", BlowKind::Thrown},
    {"sparks", BlowKind::Thrown},
    {"burst", BlowKind::Blast},
    {"shriek", BlowKind::Cry},
    {"glare", BlowKind::Cry},
};

// The kind of blow the list gives this id, or the one given
template <std::size_t N>
BlowKind find(const Striker (&list)[N], std::string_view id,
              BlowKind otherwise)
{
    for (const Striker& striker : list)
    {
        if (striker.id == id)
        {
            return striker.kind;
        }
    }
    return otherwise;
}

}

BlowKind cardBlow(const std::string& card)
{
    std::string_view id = card;
    if (id.size() > MENDED.size() && id.ends_with(MENDED))
    {
        id.remove_suffix(MENDED.size());
    }
    return find(CARDS, id, BlowKind::Swing);
}

BlowKind moveBlow(const std::string& enemy, const std::string& move)
{
    const std::string own = enemy + "/" + move;
    return find(OWN_MOVES, own, find(MOVES, move, BlowKind::Claw));
}

}
