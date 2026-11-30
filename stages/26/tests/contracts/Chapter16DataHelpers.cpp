// The helpers for Chapter 16's tests of the data files, as
// Chapter16DataHelpers.h gives them.
#include "Chapter16DataHelpers.h"
#include <optional>   // std::optional, for the files a load is handed none of

namespace
{

// A word or an id as JSON text, in double quotes
std::string quoted(const std::string& word)
{
    return "\"" + word + "\"";
}

}

std::string realText(const std::string& file)
{
    return readText(std::string(DATA_DIR) + "/" + file);
}

std::string objectsText(const std::vector<Fields>& objects)
{
    std::vector<std::string> list;
    for (const Fields& object : objects)
    {
        list.push_back(objectText(object));
    }
    return listText(list);
}

Fields encounterOf(const std::string& id, const std::string& zone,
                   const std::string& kind,
                   const std::vector<std::string>& enemies)
{
    std::vector<std::string> ids;
    for (const std::string& enemy : enemies)
    {
        ids.push_back(quoted(enemy));
    }
    return {{"id", quoted(id)},
            {"zone", quoted(zone)},
            {"kind", quoted(kind)},
            {"enemies", listText(ids)}};
}

Fields testEncounter()
{
    return encounterOf("test_encounter", "upper", "fight", {"pale_crawler"});
}

std::vector<Fields> goodEncounters()
{
    return {
        encounterOf("upper_crawler", "upper", "fight", {"pale_crawler"}),
        encounterOf("upper_bats", "upper", "hard_fight",
                    {"drip_bat", "drip_bat"}),
        encounterOf("flooded_worm", "flooded", "fight", {"tunnel_worm"}),
        encounterOf("flooded_mother", "flooded", "hard_fight",
                    {"swarm_mother"}),
        encounterOf("deep_worms", "deep", "fight",
                    {"tunnel_worm", "tunnel_worm"}),
        encounterOf("deep_mother", "deep", "hard_fight",
                    {"swarm_mother", "drip_bat"}),
        encounterOf("the_mother", "deep", "boss", {"swarm_mother"})};
}

std::string goodEncountersText()
{
    return objectsText(goodEncounters());
}

std::string goodEncountersWithout(const std::string& id)
{
    std::vector<Fields> kept;
    for (const Fields& encounter : goodEncounters())
    {
        if (encounter.front().second != quoted(id))
        {
            kept.push_back(encounter);
        }
    }
    return objectsText(kept);
}

content::Content loadWithEncounters(const std::string& encounters)
{
    return content::loadText(dataText("cards.json"), dataText("enemies.json"),
                             dataText("tuning.json"), dataText("finds.json"),
                             encounters);
}

content::Content loadWithEncounter(const Fields& encounter)
{
    return loadWithEncounters(
        withFirst(goodEncountersText(), objectText(encounter)));
}

Fields outcomeOf(const std::string& word, const Fields& rest)
{
    Fields outcome = {{"do", quoted(word)}};
    outcome.insert(outcome.end(), rest.begin(), rest.end());
    return outcome;
}

Fields optionWith(const std::string& text, const std::vector<Fields>& outcomes)
{
    return {{"text", quoted(text)}, {"outcomes", objectsText(outcomes)}};
}

Fields testOption()
{
    return optionWith("Take 10 silver",
                      {outcomeOf("gain_silver", {{"amount", "10"}})});
}

Fields walkAway()
{
    return {{"text", R"("Walk on")"}};
}

Fields testDiscovery()
{
    return testDiscoveryWith({testOption(), walkAway()});
}

Fields testDiscoveryWith(const std::vector<Fields>& options)
{
    return {{"id", R"("test_discovery")"},
            {"name", R"("Test Discovery")"},
            {"text", R"("A test scene")"},
            {"options", objectsText(options)}};
}

std::vector<Fields> goodDiscoveries()
{
    const Fields search =
        optionWith("Search the pack", {outcomeOf("gain_find")});
    const Fields silver = optionWith(
        "Take their 25 silver", {outcomeOf("gain_silver", {{"amount", "25"}})});
    return {{{"id", R"("old_camp")"},
             {"name", R"("The Old Camp")"},
             {"text", R"("Cold ashes, and a pack the first expedition left")"},
             {"options", objectsText({search, silver})}}};
}

std::string goodDiscoveriesText()
{
    return objectsText(goodDiscoveries());
}

content::Content loadWithDiscoveries(const std::string& discoveries)
{
    return content::loadText(dataText("cards.json"), dataText("enemies.json"),
                             dataText("tuning.json"), dataText("finds.json"),
                             std::nullopt, discoveries);
}

content::Content loadWithDiscovery(const Fields& discovery)
{
    return loadWithDiscoveries(
        withFirst(goodDiscoveriesText(), objectText(discovery)));
}
