// The list of pictures, from Chapter 21: every picture the game draws,
// with its size and whether it has a background.
#pragma once
#include <array>         // std::array, for the list of pictures
#include <cstddef>       // std::size_t, for how many pictures there are
#include <string>        // std::string, for a picture's name
#include <string_view>   // std::string_view, for the names in the list

// From Chapter 21: every picture the game draws, as the art orders in the
// book's evidence for Chapter 21 painted them, each named as its file is.
// A picture's name is the path of its file among the game's pictures, in
// assets/pictures, without ".png", which is how the Canvas names it, so
// "enemies/pale_crawler" is assets/pictures/enemies/pale_crawler.png. Each
// has its size in pixels, which gives its shape, and whether it has a
// background, as the orders define them:
//
// - A transparent picture is a figure cut out of its background: its
//   corners are fully transparent, and the figure is opaque and stands on
//   the picture's bottom edge, so at least one pixel of its bottom row is
//   fully opaque.
// - A picture painted to its edges has a background, and no pixel in it is
//   transparent at all.
//
// The kinds of picture, and their sizes, are the orders':
//
// | Picture       | Name                  | Pixels      | Background  |
// |---------------|-----------------------|-------------|-------------|
// | The caver     | caver                 | 1024 x 1536 | transparent |
// | An enemy      | enemies/<enemy's id>  | 1024 x 1024 | transparent |
// | A card's      | cards/<card's id>     | 1024 x 768  | painted     |
// | A cave        | caves/<cave>          | 1536 x 864  | painted     |
// | The title's   | title                 | 1536 x 864  | painted     |
//
// The orders put the creatures in art/creatures; the game names them
// enemies, as the data does, so they're in enemies. The ids are the data's.
// A mended card shows its card's picture, so a mended card has none of its
// own, and cardPicture() says which it shows. The caves are upper, middle,
// deep and boss: one for each zone of the map, the flooded middle's being
// middle, and the boss's own, as cavePicture() says.
//
// Every picture is drawn through the Canvas, which draws it at its own
// shape, fitted inside the box it's given, as screen::draw::fittedBox()
// says, so a screen that wants a picture to fill a box gives it a box of
// the picture's shape, from its size here. A picture whose file is missing
// is drawn as a labeled box, as before the art arrived. This holds nothing
// from SDL, and names the rules' catalog and zones without including them,
// so the tests and the real canvas's harness may include it.

namespace rules
{
struct Catalog;
enum class Zone;
}

namespace screen
{

// Whether a picture has a background, as the art orders define it
enum class Background
{
    Transparent,   // a figure cut out, on fully transparent corners, that
                   // stands on the picture's bottom edge
    Painted,       // painted to its edges, with no transparent pixel
};

// One picture the game draws: its name, as the Canvas names it, its size in
// pixels, which is its file's, and whether it has a background
struct Picture
{
    std::string_view name;
    int width = 0;
    int height = 0;
    Background background = Background::Painted;
};

// The caver's picture, which stands in the left third of a fight
constexpr std::string_view CAVER_PICTURE = "caver";

// The title screen's picture, which fills the screen behind the title
constexpr std::string_view TITLE_PICTURE = "title";

// How many pictures the game draws: the caver, the title's, the four caves,
// one for each of the 73 cards that isn't a mended form, and one for each
// of the 24 enemies
constexpr std::size_t PICTURE_COUNT = 103;

// Every picture the game draws, each once, named as its file is, with its
// size and whether it has a background: the caver, the title's, the caves,
// the cards' and the enemies'. A card or an enemy that the data gains gains
// its picture here, with its file
inline constexpr std::array<Picture, PICTURE_COUNT> PICTURES = {{
    {"caver", 1024, 1536, Background::Transparent},

    // The title screen's, painted to its edges
    {"title", 1536, 864, Background::Painted},

    // The caves behind the fights, each painted to its edges
    {"caves/upper", 1536, 864, Background::Painted},
    {"caves/middle", 1536, 864, Background::Painted},
    {"caves/deep", 1536, 864, Background::Painted},
    {"caves/boss", 1536, 864, Background::Painted},

    // Every card's picture, painted to its edges, in cards.json's order
    {"cards/pick_swing", 1024, 768, Background::Painted},
    {"cards/brace", 1024, 768, Background::Painted},
    {"cards/trim_the_wick", 1024, 768, Background::Painted},
    {"cards/heavy_hammer", 1024, 768, Background::Painted},
    {"cards/thrown_rock", 1024, 768, Background::Painted},
    {"cards/chisel_strike", 1024, 768, Background::Painted},
    {"cards/blind_swing", 1024, 768, Background::Painted},
    {"cards/rockfall", 1024, 768, Background::Painted},
    {"cards/rope_line", 1024, 768, Background::Painted},
    {"cards/lamp_oil", 1024, 768, Background::Painted},
    {"cards/flare", 1024, 768, Background::Painted},
    {"cards/douse", 1024, 768, Background::Painted},
    {"cards/chalk_the_wall", 1024, 768, Background::Painted},
    {"cards/belay_rig", 1024, 768, Background::Painted},
    {"cards/night_eyes", 1024, 768, Background::Painted},
    {"cards/single_jack", 1024, 768, Background::Painted},
    {"cards/double_jack", 1024, 768, Background::Painted},
    {"cards/sledgehammer", 1024, 768, Background::Painted},
    {"cards/crowbar", 1024, 768, Background::Painted},
    {"cards/follow_through", 1024, 768, Background::Painted},
    {"cards/scree", 1024, 768, Background::Painted},
    {"cards/spit_and_grip", 1024, 768, Background::Painted},
    {"cards/blasting_charge", 1024, 768, Background::Painted},
    {"cards/shore_up", 1024, 768, Background::Painted},
    {"cards/sure_footing", 1024, 768, Background::Painted},
    {"cards/abseil", 1024, 768, Background::Painted},
    {"cards/boulder_wall", 1024, 768, Background::Painted},
    {"cards/catch_your_breath", 1024, 768, Background::Painted},
    {"cards/double_knot", 1024, 768, Background::Painted},
    {"cards/clove_hitch", 1024, 768, Background::Painted},
    {"cards/hold_fast", 1024, 768, Background::Painted},
    {"cards/take_cover", 1024, 768, Background::Painted},
    {"cards/aimed_blow", 1024, 768, Background::Painted},
    {"cards/by_lamplight", 1024, 768, Background::Painted},
    {"cards/lantern_swing", 1024, 768, Background::Painted},
    {"cards/polish_the_glass", 1024, 768, Background::Painted},
    {"cards/turn_up_the_wick", 1024, 768, Background::Painted},
    {"cards/burn_the_oil", 1024, 768, Background::Painted},
    {"cards/magnesium_flash", 1024, 768, Background::Painted},
    {"cards/light_the_way", 1024, 768, Background::Painted},
    {"cards/limelight", 1024, 768, Background::Painted},
    {"cards/knife_in_the_dark", 1024, 768, Background::Painted},
    {"cards/strike_unseen", 1024, 768, Background::Painted},
    {"cards/feel_the_way", 1024, 768, Background::Painted},
    {"cards/hide_in_the_dark", 1024, 768, Background::Painted},
    {"cards/eyes_adjust", 1024, 768, Background::Painted},
    {"cards/night_work", 1024, 768, Background::Painted},
    {"cards/lights_out", 1024, 768, Background::Painted},
    {"cards/snuff_the_wick", 1024, 768, Background::Painted},
    {"cards/close_the_shutter", 1024, 768, Background::Painted},
    {"cards/embrace_the_dark", 1024, 768, Background::Painted},
    {"cards/point_chisel", 1024, 768, Background::Painted},
    {"cards/barbed_hook", 1024, 768, Background::Painted},
    {"cards/splinter", 1024, 768, Background::Painted},
    {"cards/handful_of_hooks", 1024, 768, Background::Painted},
    {"cards/hook_and_line", 1024, 768, Background::Painted},
    {"cards/stone_saw", 1024, 768, Background::Painted},
    {"cards/feather_and_wedge", 1024, 768, Background::Painted},
    {"cards/chip_away", 1024, 768, Background::Painted},
    {"cards/unseen_hooks", 1024, 768, Background::Painted},
    {"cards/gaff_hook", 1024, 768, Background::Painted},
    {"cards/open_the_seam", 1024, 768, Background::Painted},
    {"cards/carbide_lamp", 1024, 768, Background::Painted},
    {"cards/hobnail_boots", 1024, 768, Background::Painted},
    {"cards/whetstone", 1024, 768, Background::Painted},
    {"cards/polished_mirror", 1024, 768, Background::Painted},
    {"cards/smoked_goggles", 1024, 768, Background::Painted},
    {"cards/ear_trumpet", 1024, 768, Background::Painted},
    {"cards/rock_sack", 1024, 768, Background::Painted},
    {"cards/trotline", 1024, 768, Background::Painted},
    {"cards/padded_harness", 1024, 768, Background::Painted},
    {"cards/leather_apron", 1024, 768, Background::Painted},
    {"cards/tin_whistle", 1024, 768, Background::Painted},

    // Every enemy, cut out, in enemies.json's order
    {"enemies/pale_crawler", 1024, 1024, Background::Transparent},
    {"enemies/drip_bat", 1024, 1024, Background::Transparent},
    {"enemies/tunnel_worm", 1024, 1024, Background::Transparent},
    {"enemies/swarm_mother", 1024, 1024, Background::Transparent},
    {"enemies/wick_moth", 1024, 1024, Background::Transparent},
    {"enemies/rock_mimic", 1024, 1024, Background::Transparent},
    {"enemies/cave_spider", 1024, 1024, Background::Transparent},
    {"enemies/cave_cricket", 1024, 1024, Background::Transparent},
    {"enemies/dust_beetle", 1024, 1024, Background::Transparent},
    {"enemies/glowworm_swarm", 1024, 1024, Background::Transparent},
    {"enemies/gas_pocket", 1024, 1024, Background::Transparent},
    {"enemies/silt_crab", 1024, 1024, Background::Transparent},
    {"enemies/pale_leech", 1024, 1024, Background::Transparent},
    {"enemies/blind_eel", 1024, 1024, Background::Transparent},
    {"enemies/lost_prospector", 1024, 1024, Background::Transparent},
    {"enemies/stone_eater", 1024, 1024, Background::Transparent},
    {"enemies/pale_listener", 1024, 1024, Background::Transparent},
    {"enemies/cave_shade", 1024, 1024, Background::Transparent},
    {"enemies/lamp_thief", 1024, 1024, Background::Transparent},
    {"enemies/deep_warden", 1024, 1024, Background::Transparent},
    {"enemies/moth_queen", 1024, 1024, Background::Transparent},
    {"enemies/pale_twin", 1024, 1024, Background::Transparent},
    {"enemies/unlit", 1024, 1024, Background::Transparent},
    {"enemies/last_lamplighter", 1024, 1024, Background::Transparent},
}};

// The picture in PICTURES with this name, matched whole and exactly, or
// nullptr for a name it doesn't have, such as "cards/pick_swing_mended" or
// "cards/pick_swing.png"
const Picture* findPicture(std::string_view name);

// The name of the picture that the card with this id shows: "cards/" and
// its id, as "cards/pick_swing"; or for a mended card, the picture of the
// card whose mended form it is, since a mended card has none of its own, so
// "pick_swing_mended" shows "cards/pick_swing". When two cards name the
// same mended form, it shows the one whose id comes first, as the
// catalog's cards are ordered. A card the catalog doesn't have, or a
// mended card that no card names, shows "cards/" and its own id, which
// PICTURES doesn't have, so it's drawn as a labeled box
std::string cardPicture(const rules::Catalog& catalog,
                        const std::string& cardId);

// The name of the picture of the enemy with this id: "enemies/" and its id,
// as "enemies/pale_crawler"
std::string enemyPicture(const std::string& enemyId);

// The name of the cave's picture behind a fight in this zone: "caves/upper"
// in the upper caves, "caves/middle" in the flooded middle and
// "caves/deep" in the deep; or, for the boss's fight, "caves/boss",
// whatever its zone
std::string cavePicture(rules::Zone zone, bool boss);

}
