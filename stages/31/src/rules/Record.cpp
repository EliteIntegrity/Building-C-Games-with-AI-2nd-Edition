// How a record writes itself as text and reads itself back, as Record.h
// says.
#include "Record.h"
#include <cstddef>   // std::size_t, for places in the text
#include <cstdint>   // std::int64_t, for numbers as they're read
#include <limits>    // std::numeric_limits, for what each number may be

namespace rules
{

namespace
{

// The least and the most that a record's numbers may be: an int for the
// version, a choice's places and the health a SetHealth sets, and 32 bits
// for the seed
constexpr std::int64_t LEAST_INT = std::numeric_limits<int>::min();
constexpr std::int64_t MOST_INT = std::numeric_limits<int>::max();
constexpr std::int64_t MOST_SEED = std::numeric_limits<std::uint32_t>::max();

// A number on a line, and the place after it, unless the place is
// NO_TARGET, as "play 3 0", "play 1", "health 5 0" and "health 20" have them
std::string numberAndPlace(int number, int place)
{
    std::string text = std::to_string(number);
    if (place != NO_TARGET)
    {
        text += " " + std::to_string(place);
    }
    return text;
}

// A choice as its line in a record says it, without the "\n"
std::string choiceText(const Choice& choice)
{
    const std::string card = std::to_string(choice.card);
    switch (choice.kind)
    {
    case ChoiceKind::EndTurn:
        return "end";
    case ChoiceKind::Play:
        return "play " + numberAndPlace(choice.card, choice.target);
    case ChoiceKind::GiveCard:
        return "give " + choice.id;
    case ChoiceKind::SetHealth:
        return "health " + numberAndPlace(choice.amount, choice.target);
    case ChoiceKind::Path:
        return "path " + std::to_string(choice.target);
    case ChoiceKind::TakeCard:
        return "take " + card;
    case ChoiceKind::SkipCards:
        return "skip";
    case ChoiceKind::Rest:
        return "camp rest";
    case ChoiceKind::Mend:
        return "camp mend " + card;
    case ChoiceKind::Trim:
        return "camp trim";
    case ChoiceKind::BuyCard:
        return "buy card " + card;
    case ChoiceKind::BuyFind:
        return "buy find " + card;
    case ChoiceKind::LeaveCard:
        return "leave " + card;
    case ChoiceKind::MoveOn:
        return "move on";
    case ChoiceKind::Option:
        return "option " + numberAndPlace(choice.target, choice.card);
    case ChoiceKind::PackCard:
        return "pack " + card;
    }
    return "choice " + std::to_string(static_cast<int>(choice.kind));
}

// A fingerprint as 16 hexadecimal digits, in lower case, as a record
// writes it on its "data" line
std::string hexText(std::uint64_t number)
{
    const char* const digits = "0123456789abcdef";
    std::string text(16, '0');
    for (int at = 15; at >= 0; --at)
    {
        text[static_cast<std::size_t>(at)] = digits[number & 0xF];
        number >>= 4;
    }
    return text;
}

// The fingerprint a "data" line's word holds, if it's exactly 16
// hexadecimal digits, in either case. Otherwise nothing
std::optional<std::uint64_t> hexIn(const std::string& word)
{
    if (word.size() != 16)
    {
        return std::nullopt;
    }
    std::uint64_t number = 0;
    for (const char digit : word)
    {
        int value = 0;
        if (digit >= '0' && digit <= '9')
        {
            value = digit - '0';
        }
        else if (digit >= 'a' && digit <= 'f')
        {
            value = digit - 'a' + 10;
        }
        else if (digit >= 'A' && digit <= 'F')
        {
            value = digit - 'A' + 10;
        }
        else
        {
            return std::nullopt;
        }
        number = (number << 4) | static_cast<std::uint64_t>(value);
    }
    return number;
}

// The words of each line of a text, split where there are spaces or tabs.
// The "\r" that ends a line on Windows counts as a space, and lines with no
// words, such as a blank one an editor adds at the end, are left out
std::vector<std::vector<std::string>> linesOf(const std::string& text)
{
    std::vector<std::vector<std::string>> lines;
    std::vector<std::string> words;
    std::string word;
    for (const char letter : text + "\n")
    {
        if (letter == ' ' || letter == '\t' || letter == '\r' ||
            letter == '\n')
        {
            if (!word.empty())
            {
                words.push_back(word);
                word.clear();
            }
            if (letter == '\n' && !words.empty())
            {
                lines.push_back(words);
                words.clear();
            }
        }
        else
        {
            word += letter;
        }
    }
    return lines;
}

// The whole number a word holds, if it's only digits, perhaps after a
// minus sign, and it's from least to most. Otherwise nothing
std::optional<std::int64_t> numberIn(const std::string& word,
                                     std::int64_t least, std::int64_t most)
{
    // Every number in a record fits in 32 bits, so reading stops past this,
    // before the number can grow too big to hold
    constexpr std::int64_t TOO_BIG = std::int64_t{1} << 40;

    const bool negative = !word.empty() && word[0] == '-';
    const std::size_t first = negative ? 1 : 0;
    if (first == word.size())
    {
        return std::nullopt;
    }
    std::int64_t number = 0;
    for (std::size_t at = first; at < word.size(); ++at)
    {
        const char digit = word[at];
        if (digit < '0' || digit > '9' || number > TOO_BIG)
        {
            return std::nullopt;
        }
        number = number * 10 + (digit - '0');
    }
    if (negative)
    {
        number = -number;
    }
    if (number < least || number > most)
    {
        return std::nullopt;
    }
    return number;
}

// The number on a line that's this name and then the number, as in
// "seed 42", if it's from least to most. Otherwise nothing
std::optional<std::int64_t> valueOf(const std::vector<std::string>& words,
                                    const std::string& name,
                                    std::int64_t least, std::int64_t most)
{
    if (words.size() != 2 || words[0] != name)
    {
        return std::nullopt;
    }
    return numberIn(words[1], least, most);
}

// The place a line's word holds, as a whole number an int can hold, or
// nothing if it doesn't hold one
std::optional<int> placeIn(const std::string& word)
{
    const std::optional<std::int64_t> number =
        numberIn(word, LEAST_INT, MOST_INT);
    if (!number.has_value())
    {
        return std::nullopt;
    }
    return static_cast<int>(*number);
}

// The run's choice that a line's words make, from Chapter 16, as
// choiceText() writes it, or nothing if they make none
std::optional<Choice> runChoiceIn(const std::vector<std::string>& words)
{
    const std::size_t count = words.size();
    const std::string& first = words[0];
    const std::string second = count > 1 ? words[1] : "";
    const std::optional<int> last = placeIn(words[count - 1]);
    if (count == 1 && first == "skip")
    {
        return Choice::skipCards();
    }
    if (count == 2 && first == "camp" && second == "rest")
    {
        return Choice::rest();
    }
    if (count == 2 && first == "camp" && second == "trim")
    {
        return Choice::trim();
    }
    if (count == 2 && first == "move" && second == "on")
    {
        return Choice::moveOn();
    }
    if (count == 2 && last.has_value())
    {
        if (first == "path")
        {
            return Choice::path(*last);
        }
        if (first == "take")
        {
            return Choice::takeCard(*last);
        }
        if (first == "pack")
        {
            return Choice::packCard(*last);
        }
        if (first == "leave")
        {
            return Choice::leaveCard(*last);
        }
        if (first == "option")
        {
            return Choice::option(*last);
        }
    }
    if (count == 3 && last.has_value())
    {
        if (first == "camp" && second == "mend")
        {
            return Choice::mend(*last);
        }
        if (first == "buy" && second == "card")
        {
            return Choice::buyCard(*last);
        }
        if (first == "buy" && second == "find")
        {
            return Choice::buyFind(*last);
        }
        const std::optional<int> option = placeIn(second);
        if (first == "option" && option.has_value())
        {
            return Choice::option(*option, *last);
        }
    }
    return std::nullopt;
}

// The choice that a line's words make, as choiceText() writes it, or
// nothing if they make none
std::optional<Choice> choiceIn(const std::vector<std::string>& words)
{
    if (words.size() == 1 && words[0] == "end")
    {
        return Choice::endTurn();
    }
    const std::optional<Choice> run = runChoiceIn(words);
    if (run.has_value())
    {
        return run;
    }

    // A "give" line has one word after it, the card's id, whatever it is
    if (words.size() == 2 && words[0] == "give")
    {
        return Choice::giveCard(words[1]);
    }

    // A "play" line has the card's place and perhaps the enemy's, and a
    // "health" line the health and perhaps the enemy's place
    const bool play = !words.empty() && words[0] == "play";
    const bool health = !words.empty() && words[0] == "health";
    if ((!play && !health) || words.size() < 2 || words.size() > 3)
    {
        return std::nullopt;
    }
    const std::optional<std::int64_t> number =
        numberIn(words[1], LEAST_INT, MOST_INT);
    std::optional<std::int64_t> target = NO_TARGET;
    if (words.size() == 3)
    {
        target = numberIn(words[2], LEAST_INT, MOST_INT);
    }
    if (!number.has_value() || !target.has_value())
    {
        return std::nullopt;
    }
    const int first = static_cast<int>(*number);
    const int place = static_cast<int>(*target);
    return play ? Choice::play(first, place) : Choice::setHealth(first, place);
}

}

std::string Record::toText() const
{
    // From Part 5's review, a fight's record has its "data" line too, if it
    // has a fingerprint
    std::string text = run ? "run\n" : "";
    text += "version " + std::to_string(version) + "\n";
    if (run || fingerprint != 0)
    {
        text += "data " + hexText(fingerprint) + "\n";
    }
    text += "seed " + std::to_string(seed) + "\n";
    for (const Choice& choice : choices)
    {
        text += choiceText(choice) + "\n";
    }
    return text;
}

std::optional<Record> Record::fromText(const std::string& text)
{
    // The version comes first and the seed second, then the choices. From
    // Chapter 16, a run's record starts with "run", and has its "data" line
    // between them, and from Part 5's review, a fight's record may have one
    // there too
    const std::vector<std::vector<std::string>> lines = linesOf(text);
    const bool run = !lines.empty() && lines[0].size() == 1 &&
                     lines[0][0] == "run";
    const bool data = !run && lines.size() > 1 && !lines[1].empty() &&
                      lines[1][0] == "data";
    const std::size_t head = run ? 4 : (data ? 3 : 2);
    if (lines.size() < head)
    {
        return std::nullopt;
    }
    const std::size_t first = run ? 1 : 0;
    const std::optional<std::int64_t> version =
        valueOf(lines[first], "version", LEAST_INT, MOST_INT);
    const std::optional<std::int64_t> seed =
        valueOf(lines[head - 1], "seed", 0, MOST_SEED);
    if (!version.has_value() || !seed.has_value())
    {
        return std::nullopt;
    }

    Record record;
    record.version = static_cast<int>(*version);
    record.seed = static_cast<std::uint32_t>(*seed);
    record.run = run;
    if (run || data)
    {
        const std::vector<std::string>& line = lines[head - 2];
        const std::optional<std::uint64_t> fingerprint =
            line.size() == 2 && line[0] == "data" ? hexIn(line[1])
                                                  : std::nullopt;
        if (!fingerprint.has_value())
        {
            return std::nullopt;
        }
        record.fingerprint = *fingerprint;
    }
    for (std::size_t line = head; line < lines.size(); ++line)
    {
        const std::optional<Choice> choice = choiceIn(lines[line]);
        if (!choice.has_value())
        {
            return std::nullopt;
        }
        record.choices.push_back(*choice);
    }
    return record;
}

bool replay(Fight& fight, const Record& record)
{
    if (record.version != RULES_VERSION || record.seed != fight.seed() ||
        record.run || !fight.choices().empty())
    {
        return false;
    }
    for (const Choice& choice : record.choices)
    {
        if (!fight.apply(choice))
        {
            return false;
        }
    }
    return true;
}

}
