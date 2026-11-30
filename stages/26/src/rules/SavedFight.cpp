// How a saved fight writes itself as text and reads itself back, as
// SavedFight.h says.
#include "SavedFight.h"
#include <cstddef>   // std::size_t, for places in the text
#include <vector>    // std::vector, for a line's words

namespace rules
{

namespace
{

// One line of a save's text: its words, split where there are spaces or
// tabs, with the "\r" that ends a line on Windows counted as a space, and
// where the next line starts
struct Line
{
    std::vector<std::string> words;
    std::size_t next = 0;
};

// The line that starts here, or the first after it that has any words, so
// blank lines are passed over. Its words are empty at the end of the text
Line lineFrom(const std::string& text, std::size_t at)
{
    Line line;
    while (at < text.size() && line.words.empty())
    {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos)
        {
            end = text.size();
        }
        std::string word;
        for (std::size_t place = at; place <= end; ++place)
        {
            const char letter = place < end ? text[place] : ' ';
            if (letter == ' ' || letter == '\t' || letter == '\r')
            {
                if (!word.empty())
                {
                    line.words.push_back(word);
                    word.clear();
                }
            }
            else
            {
                word += letter;
            }
        }
        at = end + 1;
    }

    // The last line may have no "\n" after it
    line.next = at < text.size() ? at : text.size();
    return line;
}

// How a fight began, from the three lines a save starts with: "foe", then
// "deck", then "finds", which start where this does. Nothing if they
// aren't those, and otherwise where the record's text starts
std::optional<FightStart> startFrom(const std::string& text, std::size_t& at)
{
    const Line foe = lineFrom(text, at);
    const Line deck = lineFrom(text, foe.next);
    const Line finds = lineFrom(text, deck.next);
    if (foe.words.size() != 2 || foe.words[0] != "foe" ||
        deck.words.size() != 2 || deck.words[0] != "deck" ||
        finds.words.empty() || finds.words[0] != "finds")
    {
        return std::nullopt;
    }
    const std::optional<Foe> named = foeNamed(foe.words[1]);
    const std::optional<Deck> brought = deckNamed(deck.words[1]);
    if (!named.has_value() || !brought.has_value())
    {
        return std::nullopt;
    }

    FightStart start;
    start.foe = *named;
    start.deck = *brought;
    start.finds.assign(finds.words.begin() + 1, finds.words.end());
    at = finds.next;
    return start;
}

}

std::string SavedFight::toText() const
{
    std::string text;
    if (start.has_value())
    {
        text += "foe " + foeName(start->foe) + "\n";
        text += "deck " + deckName(start->deck) + "\n";
        text += "finds";
        for (const std::string& find : start->finds)
        {
            text += " " + find;
        }
        text += "\n";
    }
    return text + record.toText();
}

std::optional<SavedFight> SavedFight::fromText(const std::string& text)
{
    // A save that says how its fight began starts with "foe". One that
    // doesn't is a record's text alone
    SavedFight saved;
    std::size_t recordAt = 0;
    const Line first = lineFrom(text, 0);
    if (!first.words.empty() && first.words[0] == "foe")
    {
        saved.start = startFrom(text, recordAt);
        if (!saved.start.has_value())
        {
            return std::nullopt;
        }
    }

    const std::optional<Record> record =
        Record::fromText(text.substr(recordAt));
    if (!record.has_value())
    {
        return std::nullopt;
    }
    saved.record = *record;
    return saved;
}

}
