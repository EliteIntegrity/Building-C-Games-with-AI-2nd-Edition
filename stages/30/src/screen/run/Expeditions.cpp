// How the expedition log is made, kept to its newest 50, and written
// and read as text, as Expeditions.h says.
#include "Expeditions.h"
#include <cstddef>   // std::size_t, for how many the log keeps
#include <sstream>   // std::istringstream, to read the log's lines
#include <string>    // std::stoul, for a seed read back

// From Chapter 30, the expedition log: each finished expedition as its
// run's View said as it ended, the newest 50 kept, and the log as
// expeditions.txt keeps it, a line for each thing it says

namespace screen::run
{

namespace
{

// The most the log keeps, as a count of its expeditions
constexpr auto MOST = static_cast<std::size_t>(MOST_EXPEDITIONS);

// The seed this word says, if it's a whole number that fits one, and
// nothing else
bool seedOf(const std::string& word, std::uint32_t& seed)
{
    if (word.empty() || word.size() > 10 ||
        word.find_first_not_of("0123456789") != std::string::npos)
    {
        return false;
    }
    const unsigned long long value = std::stoull(word);
    if (value > 0xFFFFFFFFull)
    {
        return false;
    }
    seed = static_cast<std::uint32_t>(value);
    return true;
}

// The level this word says, if it's a whole number of a few digits
bool levelOf(const std::string& word, int& level)
{
    if (word.empty() || word.size() > 4 ||
        word.find_first_not_of("0123456789") != std::string::npos)
    {
        return false;
    }
    level = std::stoi(word);
    return true;
}

// Reads one line of an expedition, after its "expedition" line, into it,
// passing by a line it doesn't know
void readLine(const std::string& line, Expedition& expedition)
{
    std::istringstream words(line);
    std::string name;
    std::string value;
    std::string more;
    words >> name >> value;
    const bool hasMore = static_cast<bool>(words >> more);
    if (name == "version" && !value.empty() && !hasMore)
    {
        expedition.version = value;
    }
    else if (name == "ended" && (value == "won" || value == "lost") &&
             !hasMore)
    {
        expedition.won = value == "won";
    }
    else if (name == "level" && !hasMore)
    {
        levelOf(value, expedition.level);
    }
    else if (name == "card" && !value.empty() && !hasMore)
    {
        expedition.deck.push_back(value);
    }
    else if (name == "find" && !value.empty() &&
             (!hasMore || more == "broken"))
    {
        rules::Find find;
        find.id = value;
        find.broken = hasMore;
        expedition.finds.push_back(find);
    }
}

}

Expedition expeditionOf(const rules::Run& run, const std::string& version)
{
    const rules::RunView view = run.view();
    if (view.phase != rules::RunPhase::Won &&
        view.phase != rules::RunPhase::Lost)
    {
        return Expedition{};
    }
    Expedition expedition;
    expedition.seed = run.seed();
    expedition.version = version;
    expedition.won = view.phase == rules::RunPhase::Won;
    expedition.level = view.level;
    expedition.deck = view.deck;
    expedition.finds = view.finds;
    return expedition;
}

std::vector<Expedition> withExpedition(const std::vector<Expedition>& log,
                                       const Expedition& expedition)
{
    std::vector<Expedition> kept = {expedition};
    for (const Expedition& older : log)
    {
        if (kept.size() >= MOST)
        {
            break;
        }
        kept.push_back(older);
    }
    return kept;
}

std::string expeditionText(const Expedition& expedition)
{
    std::string text = "expedition " + std::to_string(expedition.seed) +
                       "\nversion " + expedition.version + "\nended " +
                       (expedition.won ? "won" : "lost") + "\nlevel " +
                       std::to_string(expedition.level) + "\n";
    for (const std::string& card : expedition.deck)
    {
        text += "card " + card + "\n";
    }
    for (const rules::Find& find : expedition.finds)
    {
        text += "find " + find.id + (find.broken ? " broken" : "") + "\n";
    }
    return text;
}

std::string expeditionsText(const std::vector<Expedition>& log)
{
    std::string text;
    for (const Expedition& expedition : log)
    {
        text += expeditionText(expedition);
    }
    return text;
}

std::vector<Expedition> expeditionsFrom(const std::string& text)
{
    std::vector<Expedition> log;
    bool reading = false;   // whether a line is the newest expedition's
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        std::istringstream words(line);
        std::string name;
        std::string value;
        std::string more;
        words >> name >> value;
        std::uint32_t seed = 0;
        if (name == "expedition")
        {
            // One whose seed can't be read is passed by, lines and all
            reading = !(words >> more) && seedOf(value, seed);
            if (reading && log.size() >= MOST)
            {
                break;
            }
            if (reading)
            {
                Expedition started;
                started.seed = seed;
                log.push_back(started);
            }
        }
        else if (reading)
        {
            readLine(line, log.back());
        }
    }
    return log;
}

}
