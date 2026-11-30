// The Field Journal's screen, from Chapter 28: each enemy the caver has
// met, a page each, with its painting and the moves seen, and from the look
// survey, a list of them at the side, as docs/JOURNAL.md says.
#pragma once
#include <vector>    // std::vector, for the pages and the buttons
#include "ButtonScreen.h"
#include "rules/Catalog.h"
#include "screen/Audible.h"
#include "screen/Pressable.h"
#include "screen/draw/Canvas.h"
#include "words/Journal.h"

namespace screen::run
{

// What the journal says when it has met nothing yet
constexpr const char* NOTHING_MET =
    "Nothing met yet. Each creature you meet in a fight is written here, "
    "and each of its moves once you've seen it made in the light.";

// The journal's buttons, by their labels: Back, to the title, and the
// pages before and after this one, which can be clicked while there's one
constexpr const char* JOURNAL_BACK = "Back";
constexpr const char* JOURNAL_PREVIOUS = "Previous";
constexpr const char* JOURNAL_NEXT = "Next";

// From the look survey: what the foot of the list of the enemies met says
// when more are met than it holds, so it shows a part of them: where the
// rest are, which Previous and Next turn the list to
constexpr const char* JOURNAL_MORE_AFTER = "More after these";
constexpr const char* JOURNAL_MORE_BEFORE = "More before these";
constexpr const char* JOURNAL_MORE_BOTH = "More before and after";

// From Chapter 28: the Field Journal, which the title's FIELD_JOURNAL
// button opens, as docs/JOURNAL.md says. It shows one entry a page, in the
// journal's order, from the first: the enemy's name, as the catalog has it,
// its painting, as screen::enemyPicture() names it, and each move the
// journal has seen of it, in its order, as its name, a colon and a space,
// and words::moveWords(), wrapped to fit. It shows nothing of an enemy not
// met, or a move not seen. With nothing met, it shows NOTHING_MET,
// wrapped, from the look survey at a size a phone can read. Under
// it are its buttons, on every page: JOURNAL_PREVIOUS and JOURNAL_NEXT,
// which turn the page while there's one that way, and are greyed out where
// there isn't, and JOURNAL_BACK, which asks Title, as Escape does. From the
// look survey, the screen has a list down the left of each enemy it has a
// page for, by name, in the journal's order, with the page shown marked,
// and a click on another name opens its page. When more are met than the
// list holds, it shows the part that holds the page shown, a part at a
// time from the first, so Previous and Next turn it as they turn the page,
// and its last row says where the rest are. It plays UiClick at each click
// on a button or a name, and it's pointed at as every screen is, as
// Pointed says, the name the pointer is on lit too. Its public parts are
// what Chapter 28's tests hold it to
class JournalScreen : public Audible, public Pressable
{
public:
    // Shows the enemies of this catalog, which must outlive it
    explicit JournalScreen(const rules::Catalog& catalog);

    // Opens at the first page, with no press under way, as the title opens
    // the journal
    void reset();

    // Begins a press at this point, in game units
    void press(draw::Point point, const words::Journal& journal);

    // The pointer is at this point now, in game units, so the button it's on
    // is lit
    void point(draw::Point point);

    // Ends a press at this point, and returns what its click asks: Title,
    // for JOURNAL_BACK, or Nothing, having turned the page for the others
    Asked release(draw::Point point, const words::Journal& journal);

    // The pointer has left, as Pointed says
    void leave() override;

    // Calls off the press under way, as Pressable says
    void cancelPress() override;

    // What Escape asks: Title
    Asked escape();

    // Draws the page shown now, with its buttons
    void draw(draw::Canvas& canvas, const words::Journal& journal) const;

    // The place of the entry shown now, in the journal's order, from 0
    int page() const;

private:
    // The entries it shows, in the journal's order: those whose enemy the
    // catalog has, as one it no longer has is kept but never shown
    std::vector<const words::JournalEntry*> pages(
        const words::Journal& journal) const;

    // The place among these many pages of the one shown: page_, kept in
    // range, or 0 for none
    int shownPage(int count) const;

    // Its buttons, in the order release() counts them: JOURNAL_PREVIOUS,
    // JOURNAL_NEXT and JOURNAL_BACK, the first two clickable while there's
    // a page that way among these, and then a name for each page in the
    // part of the list shown, from the top, each clickable but the page
    // shown's
    std::vector<Button> buttons(
        const std::vector<const words::JournalEntry*>& shown) const;

    // Draws the list of these pages' enemies: the part of it shown, with
    // the page shown marked, the name pressed or pointed at lit, and the
    // note that says where the rest are, if there are more
    void drawList(draw::Canvas& canvas,
                  const std::vector<const words::JournalEntry*>& shown) const;

    // Draws the entry on its page: the enemy's painting, its name, and the
    // moves seen of it that the catalog has, each with its words
    void drawEntry(draw::Canvas& canvas,
                   const words::JournalEntry& entry) const;

    const rules::Catalog& catalog_;
    int page_ = 0;      // the place of the page shown among pages()
    Presser presser_;   // the press under way, and where the pointer is
};

}
