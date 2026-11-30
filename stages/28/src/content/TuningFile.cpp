// The reader of tuning.json, as docs/DATA.md gives it: the caver's health
// and starting deck, from Chapter 16 the run's numbers, and from Chapter 27
// the finds a run starts with
#include <array>     // std::array, for the run's numbers and the weights
#include <cstddef>   // std::size_t, for how many weights an object has
#include "Fields.h"
#include "Read.h"
#include "rules/Map.h"
#include "rules/Tuning.h"

namespace content
{

namespace
{

// One of the run's numbers: its field in tuning.json, the least and the
// most it may be, and where rules::RunTuning keeps it
struct RunNumber
{
    const char* field;
    int least;
    int most;
    int rules::RunTuning::*member;
};

// The run's numbers, as docs/DATA.md lists them
constexpr std::array<RunNumber, 15> RUN_NUMBERS = {{
    {"lamp", 0, rules::MAX_LIGHT, &rules::RunTuning::lamp},
    {"restHeal", 1, MOST_NUMBER, &rules::RunTuning::restHeal},
    {"trim", 1, rules::MAX_LIGHT, &rules::RunTuning::trim},
    {"rewardCards", 1, 5, &rules::RunTuning::rewardCards},
    {"traderCards", 0, 10, &rules::RunTuning::traderCards},
    {"traderFinds", 0, 5, &rules::RunTuning::traderFinds},
    {"mapSight", 0, rules::LEVELS, &rules::RunTuning::mapSight},
    {"startingSilver", 0, MOST_NUMBER, &rules::RunTuning::startingSilver},
    {"fightSilver", 0, MOST_NUMBER, &rules::RunTuning::fightSilver},
    {"hardFightSilver", 0, MOST_NUMBER, &rules::RunTuning::hardFightSilver},
    {"commonPrice", 0, MOST_NUMBER, &rules::RunTuning::commonPrice},
    {"uncommonPrice", 0, MOST_NUMBER, &rules::RunTuning::uncommonPrice},
    {"rarePrice", 0, MOST_NUMBER, &rules::RunTuning::rarePrice},
    {"findPrice", 0, MOST_NUMBER, &rules::RunTuning::findPrice},
    {"leavePrice", 0, MOST_NUMBER, &rules::RunTuning::leavePrice},
}};

// One weight in an object of weights: its field, and where the weights keep
// it
template <typename Weights>
struct Weight
{
    const char* field;
    int Weights::*member;
};

// The place weights, as rules::PlaceWeights has them
constexpr std::array<Weight<rules::PlaceWeights>, 6> PLACE_WEIGHTS = {{
    {"fight", &rules::PlaceWeights::fight},
    {"hardFight", &rules::PlaceWeights::hardFight},
    {"discovery", &rules::PlaceWeights::discovery},
    {"trader", &rules::PlaceWeights::trader},
    {"camp", &rules::PlaceWeights::camp},
    {"cache", &rules::PlaceWeights::cache},
}};

// The rarity weights, as rules::RarityWeights has them
constexpr std::array<Weight<rules::RarityWeights>, 3> RARITY_WEIGHTS = {{
    {"common", &rules::RarityWeights::common},
    {"uncommon", &rules::RarityWeights::uncommon},
    {"rare", &rules::RarityWeights::rare},
}};

// Every field tuning.json may have: its first two, the run's numbers, the
// two objects of weights, and from Chapter 27 the starting finds
std::vector<const char*> tuningFields()
{
    std::vector<const char*> fields = {"startingHealth", "startingDeck"};
    for (const RunNumber& number : RUN_NUMBERS)
    {
        fields.push_back(number.field);
    }
    fields.push_back("places");
    fields.push_back("rarities");
    fields.push_back("startingFinds");
    return fields;
}

// From Chapter 27: reads the starting finds, if tuning.json gives them, as
// a list of finds' ids, each checked against the ids written in finds.json's
// list, unless it isn't a list, when findIds is nullptr. Left out, they're
// none, as RunTuning has them
void readStartingFinds(ObjectReader& tuning,
                       const std::set<std::string>* findIds,
                       rules::RunTuning& run)
{
    const nlohmann::json* finds =
        tuning.optionalList("startingFinds", "a list of find ids");
    if (finds != nullptr)
    {
        run.startingFinds = tuning.ids("startingFinds", *finds, findIds,
                                       "a find in finds.json");
    }
}

// Reads the run's numbers that tuning.json gives. Each one it leaves out is
// as RunTuning has it
void readRunNumbers(ObjectReader& tuning, rules::RunTuning& run)
{
    for (const RunNumber& number : RUN_NUMBERS)
    {
        if (tuning.find(number.field) != nullptr)
        {
            run.*number.member =
                tuning.number(number.field, number.least, number.most)
                    .value_or(run.*number.member);
        }
    }
}

// Reads the object of weights in this field, places or rarities, if
// tuning.json has it, noting what's wrong with it after its where, as in
// "places: ". Owner names its weights, as in "the place weights", and each
// weight it leaves out is as it is in weights
template <typename Weights, std::size_t Count>
void readWeights(ObjectReader& tuning, const char* field,
                 const std::array<Weight<Weights>, Count>& fields,
                 const std::string& owner, Weights& weights,
                 std::vector<std::string>& notes)
{
    const nlohmann::json* value = tuning.find(field);
    if (value == nullptr)
    {
        return;
    }
    if (!value->is_object())
    {
        tuning.wrong(field, "an object", *value);
        return;
    }
    ObjectReader object(*value, std::string(field) + ": ", notes);
    std::vector<const char*> names;
    for (const Weight<Weights>& weight : fields)
    {
        names.push_back(weight.field);
    }
    object.onlyFields(names, owner);
    for (const Weight<Weights>& weight : fields)
    {
        if (object.find(weight.field) != nullptr)
        {
            weights.*weight.member =
                object.number(weight.field, 0, MOST_NUMBER)
                    .value_or(weights.*weight.member);
        }
    }
}

}

Tuning readTuning(const Parsed& file, const KnownIds& known,
                  std::vector<Problem>& problems)
{
    std::vector<std::string> notes;
    ObjectReader tuning(file.value, "", notes);
    tuning.onlyFields(tuningFields(), "tuning.json");

    Tuning read;
    read.startingHealth =
        tuning.number("startingHealth", 1, MOST_NUMBER).value_or(0);

    // The deck names each card once for each copy. Without a list of
    // cards, its ids can't be judged
    const nlohmann::json* deck =
        tuning.list("startingDeck", "a list of card ids",
                    "\"startingDeck\" must have at least one card");
    if (deck != nullptr)
    {
        read.startingDeck = tuning.ids("startingDeck", *deck, known.cards,
                                       "a card in cards.json");
    }

    // From Chapter 16, the run's numbers, each of which may be left out
    readRunNumbers(tuning, read.run);
    readWeights(tuning, "places", PLACE_WEIGHTS, "the place weights",
                read.run.places, notes);
    readWeights(tuning, "rarities", RARITY_WEIGHTS, "the rarity weights",
                read.run.rarities, notes);
    readStartingFinds(tuning, known.finds, read.run);

    // tuning.json has no entries, so its problems name none, and a field
    // named twice in its weights is its own problem too
    addProblems(file, "tuning.json", 0, notes, problems);
    return read;
}

}
