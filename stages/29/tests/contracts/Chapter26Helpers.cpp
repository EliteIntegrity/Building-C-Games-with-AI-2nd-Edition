// The helpers for Chapter 26's tests, as Chapter26Helpers.h gives them.
#include "Chapter26Helpers.h"
#include <cstddef>      // std::size_t, for places in lists
#include <cstdlib>      // std::system, to run the runner
#include <filesystem>   // std::filesystem, for files and folders
#include <fstream>      // std::ifstream, to read a file
#include <iterator>     // std::istreambuf_iterator, to read a whole file
#include <regex>        // std::regex, to change every encounter's enemies
#include <sstream>      // std::istringstream, to read a text's lines
#include "content/Load.h"
#include "rules/Card.h"
#include "rules/Fight.h"
#include "DataHelpers.h"

using namespace rules;

namespace
{

// An effect of this kind and amount, aimed at this target
Effect effect(EffectKind kind, int amount, Target target, int times = 1)
{
    Effect made;
    made.kind = kind;
    made.amount = amount;
    made.target = target;
    made.times = times;
    return made;
}

// A card with this id, kind, cost and effects, of the common rarity, with
// its id as its name
CardDef card(const std::string& id, CardKind kind, int cost,
             std::vector<Effect> effects)
{
    CardDef made;
    made.id = id;
    made.name = id;
    made.kind = kind;
    made.cost = cost;
    made.effects = effects;
    return made;
}

// A move with this id, kind and effects, with its id as its name
MoveDef move(const std::string& id, MoveKind kind,
             std::vector<Effect> effects)
{
    return MoveDef{id, id, kind, effects};
}

// An enemy with this id, health, moves and pattern
EnemyDef enemy(const std::string& id, int health, std::vector<MoveDef> moves,
               std::vector<std::string> pattern)
{
    EnemyDef made;
    made.id = id;
    made.name = id;
    made.health = health;
    made.moves = moves;
    made.pattern = pattern;
    return made;
}

// The legal Choices of a run, as Run::allowed() lists them, or none, with
// the choice that was made, for a run that's over
std::vector<Choice> legalOf(const Run& run)
{
    const RunPhase phase = run.state().phase;
    if (phase == RunPhase::Won || phase == RunPhase::Lost)
    {
        return {};
    }
    return run.allowed();
}

// How a player picks a Choice from those allowed
enum class Player
{
    Bot,
    Random,
    First,
};

// The run from this seed, played by this player to its end, or until it's
// stopped, as docs/BOT.md says a batch stops one
Played playBy(Player player, std::uint32_t seed,
              const bot::Leanings& leanings)
{
    const content::Content& data = realData();
    const RunSetup setup =
        newRun(data.catalog, data.tuning.run, data.tuning.startingDeck,
               data.tuning.startingHealth, seed, data.fingerprint);
    REQUIRE(checkRunSetup(data.catalog, setup) == "");
    Run run(data.catalog, setup);
    Rng dice(seed);
    Played played;
    int turn = 0;
    int turnChoices = 0;
    for (;;)
    {
        const RunPhase phase = run.state().phase;
        if (phase == RunPhase::Won || phase == RunPhase::Lost)
        {
            break;
        }
        const std::vector<Choice> legal = legalOf(run);
        if (legal.empty())
        {
            played.stopped = true;
            break;
        }
        if (phase != RunPhase::Fight)
        {
            turn = 0;
        }
        else
        {
            const FightView view = run.fight()->view();
            turnChoices = view.turn == turn ? turnChoices + 1 : 1;
            turn = view.turn;
            if (view.turn > bot::MOST_TURNS ||
                turnChoices > bot::MOST_TURN_CHOICES)
            {
                played.stopped = true;
                break;
            }
        }
        if (phase == RunPhase::Reward)
        {
            played.rewards.push_back(Reward{run.view().offer, ""});
        }
        Choice choice = legal.front();
        if (player == Player::Random)
        {
            const int last = static_cast<int>(legal.size()) - 1;
            choice = legal[static_cast<std::size_t>(dice.range(0, last))];
        }
        else if (player == Player::Bot && phase == RunPhase::Fight)
        {
            choice = bot::chooseInFight(run.fight()->view(), legal,
                                        data.catalog);
        }
        else if (player == Player::Bot)
        {
            choice = bot::chooseInRun(run.view(), legal, data.catalog,
                                      leanings);
        }
        const std::size_t before = run.events().size();
        if (!run.apply(choice))
        {
            played.stopped = true;
            break;
        }
        for (std::size_t place = before; place < run.events().size();
             ++place)
        {
            const Event& event = run.events()[place];
            if (event.kind == EventKind::CardGained)
            {
                played.gained.push_back(event.id);
                if (phase == RunPhase::Reward)
                {
                    played.rewards.back().taken = event.id;
                }
            }
        }
    }
    played.phase = run.state().phase;
    played.level = run.view().level;
    played.hash = run.hash();
    played.record = run.record();
    return played;
}

}

Catalog chapter26Catalog()
{
    Catalog catalog;
    Effect nightBlow = effect(EffectKind::Damage, 9, Target::Chosen);
    nightBlow.condition = Condition::InDark;
    Effect grit = effect(EffectKind::ApplyStatus, 2, Target::Self);
    grit.status = Status::Might;
    Effect hook = effect(EffectKind::ApplyStatus, 6, Target::Chosen);
    hook.status = Status::Bleed;
    CardDef rig = card("rig", CardKind::Gear, 1, {});
    rig.triggers = {Trigger{Moment::TurnStart,
                            {effect(EffectKind::Guard, 1, Target::Self)}}};
    const std::vector<CardDef> cards = {
        card("jab", CardKind::Attack, 0,
             {effect(EffectKind::Damage, 2, Target::Chosen)}),
        card("swing", CardKind::Attack, 1,
             {effect(EffectKind::Damage, 5, Target::Chosen)}),
        card("swing_plus", CardKind::Attack, 1,
             {effect(EffectKind::Damage, 8, Target::Chosen)}),
        card("smash", CardKind::Attack, 2,
             {effect(EffectKind::Damage, 12, Target::Chosen)}),
        card("sweep", CardKind::Attack, 1,
             {effect(EffectKind::Damage, 4, Target::AllEnemies)}),
        card("toss", CardKind::Attack, 0,
             {effect(EffectKind::Damage, 3, Target::RandomEnemy)}),
        card("hook", CardKind::Skill, 1, {hook}),
        card("night_blow", CardKind::Attack, 1, {nightBlow}),
        card("ward", CardKind::Skill, 1,
             {effect(EffectKind::Guard, 4, Target::Self)}),
        card("ward_plus", CardKind::Skill, 1,
             {effect(EffectKind::Guard, 7, Target::Self)}),
        card("wall", CardKind::Skill, 2,
             {effect(EffectKind::Guard, 10, Target::Self)}),
        card("grit", CardKind::Skill, 1, {grit}),
        rig,
        card("wick", CardKind::Skill, 0,
             {effect(EffectKind::ChangeLight, 1, Target::Self),
              effect(EffectKind::Draw, 1, Target::Self)}),
        card("snuff", CardKind::Skill, 0,
             {effect(EffectKind::SetLight, 0, Target::Self)}),
    };
    for (CardDef made : cards)
    {
        if (made.id == "swing" || made.id == "ward")
        {
            made.mended = made.id + "_plus";
        }
        if (made.id == "swing_plus" || made.id == "ward_plus")
        {
            made.rarity = Rarity::Mended;
        }
        catalog.cards[made.id] = made;
    }

    const std::vector<EnemyDef> enemies = {
        enemy("rat", 10,
              {move("bite", MoveKind::Attack,
                    {effect(EffectKind::Damage, 4, Target::Hero)})},
              {"bite"}),
        enemy("ogre", 30,
              {move("crush", MoveKind::Attack,
                    {effect(EffectKind::Damage, 7, Target::Hero, 2)}),
               move("wait", MoveKind::Guard,
                    {effect(EffectKind::Guard, 5, Target::Self)})},
              {"crush", "wait"}),
        enemy("wisp", 5,
              {move("flicker", MoveKind::Trick,
                    {effect(EffectKind::ChangeLight, -1, Target::Self)})},
              {"flicker"}),
    };
    for (const EnemyDef& made : enemies)
    {
        catalog.enemies[made.id] = made;
    }

    DiscoveryDef fork;
    fork.id = "fork";
    fork.name = "Fork";
    fork.text = "A fork in the passage.";
    fork.options = {
        OptionDef{"Climb, lose 6 health and find 30 silver",
                  {Outcome{OutcomeKind::LoseHealth, 6},
                   Outcome{OutcomeKind::GainSilver, 30}}},
        OptionDef{"Rest, and heal 5", {Outcome{OutcomeKind::Heal, 5}}},
        OptionDef{"Take the hammer",
                  {Outcome{OutcomeKind::AddCard, 0, "smash"}}},
    };
    catalog.discoveries[fork.id] = fork;
    return catalog;
}

EnemyView seen(const std::string& id, int health, const Intention& intention,
               int guard)
{
    static const Catalog catalog = chapter26Catalog();
    EnemyView view;
    view.id = id;
    view.health = health;
    view.maxHealth = catalog.findEnemy(id)->health;
    view.guard = guard;
    view.intention = intention;
    return view;
}

Intention attack(int amount, int hits)
{
    return Intention{MoveKind::Attack, amount, hits};
}

FightView fightWith(const std::vector<std::string>& hand,
                    const std::vector<EnemyView>& enemies)
{
    FightView view;
    view.health = 40;
    view.maxHealth = 50;
    view.stamina = 3;
    view.light = 6;
    view.visibility = Visibility::Bright;
    view.turn = 1;
    view.enemies = enemies;
    for (std::size_t place = 0; place < hand.size(); ++place)
    {
        view.hand.push_back(Card{hand[place], static_cast<int>(place)});
    }
    return view;
}

FightView atLight(FightView view, int light)
{
    view.light = light;
    view.visibility = light >= BRIGHT_LIGHT ? Visibility::Bright
                      : light > 0           ? Visibility::Dim
                                            : Visibility::Dark;
    return view;
}

std::vector<Choice> legalIn(const FightView& view, const Catalog& catalog)
{
    std::vector<Choice> legal = {Choice::endTurn()};
    for (std::size_t place = 0; place < view.hand.size(); ++place)
    {
        const CardDef* def = catalog.findCard(view.hand[place].id);
        REQUIRE(def != nullptr);
        if (def->cost > view.stamina)
        {
            continue;
        }
        const int card = static_cast<int>(place);
        if (!needsTarget(*def))
        {
            legal.push_back(Choice::play(card, NO_TARGET));
            continue;
        }
        for (std::size_t enemy = 0; enemy < view.enemies.size(); ++enemy)
        {
            if (view.enemies[enemy].health > 0)
            {
                legal.push_back(Choice::play(card, static_cast<int>(enemy)));
            }
        }
    }
    return legal;
}

RunView runIn(RunPhase phase, const std::vector<std::string>& deck)
{
    RunView view;
    view.phase = phase;
    view.health = 40;
    view.maxHealth = 50;
    view.silver = 100;
    view.lamp = 6;
    view.deck = deck;
    view.level = 3;
    view.column = 2;
    view.sight = 3;
    return view;
}

Played playByBot(std::uint32_t seed, const bot::Leanings& leanings)
{
    return playBy(Player::Bot, seed, leanings);
}

Played playAtRandom(std::uint32_t seed)
{
    return playBy(Player::Random, seed, {});
}

Played playFirst(std::uint32_t seed)
{
    return playBy(Player::First, seed, {});
}

Checked runBatch(const std::string& words, const std::string& saidFile)
{
    // The line starts with a command of no quotes, so Windows' own command
    // prompt keeps every quote after it, as a POSIX shell does
    const std::string command = "cd . && \"" + std::string(RUNNER_PROGRAM) +
                                "\" batch " + words + " > \"" + saidFile +
                                "\" 2>&1";
    Checked checked;
    checked.code = std::system(command.c_str());
    checked.said = fileText(saidFile);
    return checked;
}

std::string fileText(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
}

bool fileThere(const std::string& path)
{
    return std::filesystem::is_regular_file(path);
}

std::vector<std::string> linesOf(const std::string& text)
{
    std::vector<std::string> lines;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        lines.push_back(line);
    }
    return lines;
}

std::string endlessData(const std::string& name)
{
    const std::string folder = freshFolder(name) + "/data";
    for (const char* file : {"cards.json", "enemies.json", "finds.json",
                             "discoveries.json"})
    {
        writeFile(folder, file, dataText(file));
    }
    std::string tuning = "{\n  \"startingHealth\": 999,\n"
                         "  \"startingDeck\": [";
    for (int copy = 0; copy < 10; ++copy)
    {
        tuning += copy == 0 ? "\"brace\"" : ", \"brace\"";
    }
    writeFile(folder, "tuning.json", tuning + "]\n}\n");
    const std::regex enemies("\"enemies\"\\s*:\\s*\\[[^\\]]*\\]");
    writeFile(folder, "encounters.json",
              std::regex_replace(dataText("encounters.json"), enemies,
                                 "\"enemies\": [\"pale_crawler\"]"));
    return folder;
}
