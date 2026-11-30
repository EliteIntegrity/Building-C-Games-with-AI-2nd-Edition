// Chapter 25's cases of the same-order check, the rule check that CTest runs
// in every preset as same_order, as docs/SAME.md says under "The Traps":
// tests/CheckSameOrder.cmake run on small trees of its own, each planted
// with what two standard libraries may order differently, or with what it
// must let be: in a comment or a string, outside the parts that decide a
// game, or one of the names it allows
#include <cstddef>       // std::size_t, for places in the lists
#include <string>        // std::string, for trees, files and lines
#include <utility>       // std::pair, for a planted line and its name
#include <vector>        // std::vector, for what's planted
#include "doctest/doctest.h"
#include "Chapter25Helpers.h"

namespace
{

// A file of code with this line as its third, after a first comment and a
// blank line, so the check must count the lines it reads, comments among
// them
std::string onThirdLine(const std::string& line)
{
    return "// What a file of the rules might hold\n\n" + line +
           "\n\nint answer();\n";
}

// What the check must find on a line, as it says it, for a file and a name
std::string finding(const std::string& file, int line,
                    const std::string& name)
{
    return file + ":" + std::to_string(line) + " has " + name;
}

// A tree with a file of the rules that breaks no rule, as every tree but
// the one with no files needs, so the check has something to read
std::string treeNamed(const std::string& name)
{
    const std::string tree = freshFolder("order_" + name);
    writeFile(tree, "src/rules/Clean.cpp",
              onThirdLine("int clean() { return 1; }"));
    return tree;
}

// Every name the check must find, each as code would write it on a line of
// its own, with the name as the check says it
const std::vector<std::pair<std::string, std::string>> FOUND = {
    {"std::unordered_map<int, int> seen;", "std::unordered_map"},
    {"std::unordered_set<int> seen;", "std::unordered_set"},
    {"std::unordered_multimap<int, int> seen;", "std::unordered_multimap"},
    {"std::unordered_multiset<int> seen;", "std::unordered_multiset"},
    {"#include <unordered_map>", "<unordered_map>"},
    {"#include <unordered_set>", "<unordered_set>"},
    {"void f(V& v, G& g) { std::shuffle(v.begin(), v.end(), g); }",
     "std::shuffle"},
    {"void f(V& v) { std::random_shuffle(v.begin(), v.end()); }",
     "std::random_shuffle"},
    {"void f(V& v, G& g) { std::ranges::shuffle(v, g); }",
     "std::ranges::shuffle"},
    {"auto f(V& v, O o, G& g) { return std::sample(v.begin(), v.end(), o, "
     "2, g); }",
     "std::sample"},
    {"std::uniform_int_distribution<int> dice(1, 6);",
     "std::uniform_int_distribution"},
    {"std::bernoulli_distribution coin(0.5);", "std::bernoulli_distribution"},
    {"std::discrete_distribution<int> pick({1, 2});",
     "std::discrete_distribution"},
    {"auto f(G& g) { return std::generate_canonical<double, 10>(g); }",
     "std::generate_canonical"},
    {"int f() { return std::rand(); }", "std::rand"},
    {"void f() { std::srand(7); }", "std::srand"},
    {"std::random_device device;", "std::random_device"},
    {"void f(V& v) { std::sort(v.begin(), v.end()); }", "std::sort"},
    {"void f(V& v) { std::ranges::sort(v); }", "std::ranges::sort"},
    {"void f(V& v) { std::partial_sort(v.begin(), v.begin() + 1, v.end()); }",
     "std::partial_sort"},
    {"void f(V& v, V& w) { std::partial_sort_copy(v.begin(), v.end(), "
     "w.begin(), w.end()); }",
     "std::partial_sort_copy"},
    {"void f(V& v) { std::nth_element(v.begin(), v.begin(), v.end()); }",
     "std::nth_element"},
    {"void f(V& v, P p) { std::partition(v.begin(), v.end(), p); }",
     "std::partition"},
    {"void f(V& v, P p) { std::ranges::partition(v, p); }",
     "std::ranges::partition"},
    {"std::priority_queue<int> next;", "std::priority_queue"},
    {"void f(V& v) { std::make_heap(v.begin(), v.end()); }",
     "std::make_heap"},
    {"void f(V& v) { std::push_heap(v.begin(), v.end()); }",
     "std::push_heap"},
    {"void f(V& v) { std::pop_heap(v.begin(), v.end()); }", "std::pop_heap"},
    {"void f(V& v) { std::sort_heap(v.begin(), v.end()); }",
     "std::sort_heap"},
    {"std::size_t f(int n) { return std::hash<int>{}(n); }", "std::hash"},
    {"std::map<const Card*, int> counts;",
     "std::map keyed by a pointer"},
    {"std::set<Enemy*> hit;", "std::set keyed by a pointer"},
    {"std::multimap<const Find *, int> woken;",
     "std::multimap keyed by a pointer"},
    {"std::multiset<int*> marks;", "std::multiset keyed by a pointer"},
    {"using namespace std;", "using namespace std"},
    {"using std::sort;", "using std::sort"},
    {"using std::unordered_map;", "using std::unordered_map"},
};

}

TEST_CASE("The same-order check passes a tree with nothing it looks for, and "
          "says so")
{
    const std::string tree = treeNamed("clean");
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(passedSaying(checked, "The same-order check passed"));
}

TEST_CASE("The same-order check finds everything two standard libraries may "
          "order differently, each on its line, in a file of its own")
{
    const std::string tree = treeNamed("found");
    for (std::size_t place = 0; place < FOUND.size(); ++place)
    {
        const std::string file =
            "src/rules/Planted" + std::to_string(place) + ".cpp";
        writeFile(tree, file, onThirdLine(FOUND[place].first));
    }
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    for (std::size_t place = 0; place < FOUND.size(); ++place)
    {
        const std::string file =
            "src/rules/Planted" + std::to_string(place) + ".cpp";
        CAPTURE(FOUND[place].first);
        CHECK(saidLine(checked, finding(file, 3, FOUND[place].second)));
    }
}

TEST_CASE("The same-order check finds each name alone, and two on one line, "
          "in every part that decides a game, at any depth, in any C++ file")
{
    // Each tree has one planted file, so a check that found only the first
    // of many, or read only src/rules, fails one of them
    const std::vector<std::pair<std::string, std::string>> places = {
        {"src/rules/deep/er/Sorted.h", "std::sort"},
        {"src/content/Loaded.cpp", "std::unordered_map"},
        {"src/runner/Batch.cpp", "std::shuffle"},
        {"src/bot/Picks.cpp", "std::uniform_int_distribution"},
        {"src/rules/Inline.inl", "std::hash"},
        {"src/rules/Old.hpp", "std::random_device"},
        {"src/rules/More.cc", "std::nth_element"},
        {"src/rules/Other.cxx", "std::priority_queue"},
        {"src/rules/Part.ipp", "std::srand"},
        {"src/rules/Plain.c", "std::rand"},
    };
    for (std::size_t place = 0; place < places.size(); ++place)
    {
        const auto& [file, name] = places[place];
        CAPTURE(file);
        const std::string tree = treeNamed("one_" + std::to_string(place));
        writeFile(tree, file, onThirdLine("auto x = " + name + "<int>;"));
        const Checked checked = checkOrder(tree);
        CAPTURE(checked.said);
        CHECK(failed(checked));
        CHECK(saidLine(checked, finding(file, 3, name)));
    }

    const std::string tree = treeNamed("two_on_a_line");
    writeFile(tree, "src/rules/Two.cpp",
              onThirdLine("void f(V& v) { std::sort(v.begin(), v.end()); "
                          "std::hash<int> h; }"));
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    CHECK(saidLine(checked, finding("src/rules/Two.cpp", 3, "std::sort")));
    CHECK(saidLine(checked, finding("src/rules/Two.cpp", 3, "std::hash")));
}

TEST_CASE("The same-order check lets be what it allows, what's in a comment "
          "or a string, and the parts that decide no game")
{
    const std::string tree = treeNamed("allowed");

    // What the standard fixes the order of, and our own generator's
    writeFile(tree, "src/rules/Allowed.cpp",
              "// The names it allows\n"
              "#include <map>\n"
              "#include <random>\n"
              "std::map<std::string, const Card*> byId;\n"
              "std::map<int, std::vector<const Card*>> byCost;\n"
              "std::set<int> levels;\n"
              "std::multimap<std::string, int> moves;\n"
              "std::mt19937 engine(7);\n"
              "void f(V& v, P p, O o) {\n"
              "    std::stable_sort(v.begin(), v.end());\n"
              "    std::ranges::stable_sort(v);\n"
              "    std::stable_partition(v.begin(), v.end(), p);\n"
              "    std::partition_copy(v.begin(), v.end(), o, o, p);\n"
              "    std::partition_point(v.begin(), v.end(), p);\n"
              "    std::is_sorted(v.begin(), v.end());\n"
              "    rng.shuffle(v);\n"
              "    sorted(v);\n"
              "    std::ranges::max(v);\n"
              "}\n");

    // Every name it finds, in comments and strings
    std::string hidden = "// Nothing here is code\n";
    for (const auto& [line, name] : FOUND)
    {
        hidden += "// " + line + "\n";
        hidden += "/* " + line + " */\n";
        hidden += "const char* text = \"" + name + "\";\n";
    }
    writeFile(tree, "src/rules/Hidden.cpp", hidden);

    // and in the parts that meet a game only through its View
    for (const std::string file :
         {"src/screen/Shown.cpp", "src/screen/draw/Fonts.cpp",
          "src/screen/table/Cards.cpp", "src/sound/Mixer.cpp",
          "src/platform/Assets.cpp", "src/game/Main.cpp",
          "tests/contracts/Helpers.cpp"})
    {
        writeFile(tree, file,
                  onThirdLine("std::unordered_map<int, int> m; "
                              "void f(V& v) { std::sort(v.begin(), v.end()); "
                              "std::uniform_int_distribution<int> d; }"));
    }
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(passedSaying(checked, "The same-order check passed"));
}

TEST_CASE("The same-order check fails a tree with no C++ files in the "
          "rules, rather than pass it unread")
{
    const std::string tree = freshFolder("order_no_rules");
    writeFile(tree, "src/rules/README.md", "# Nothing to read\n");
    writeFile(tree, "src/content/Loaded.cpp", onThirdLine("int x;"));
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(failed(checked));
}
