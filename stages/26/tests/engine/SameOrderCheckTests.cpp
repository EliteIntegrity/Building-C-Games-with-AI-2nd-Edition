// Our own tests of the same-order check, tests/CheckSameOrder.cmake, from
// Part 4's review, beside the contract's in contracts/Chapter25OrderTests.cpp:
// a name written across lines, as code may break it, and a container keyed
// by a pointer through an alias, are found on the line they start on.
#include <string>      // std::string, for trees, files and what's said
#include "doctest/doctest.h"
#include "../contracts/Chapter25Helpers.h"

namespace
{

// A tree with a file of the rules that breaks no rule, and then this text
// as its file of this name, so the check has something clean to read too
std::string treeWith(const std::string& name, const std::string& file,
                     const std::string& text)
{
    const std::string tree = freshFolder("order_review_" + name);
    writeFile(tree, "src/rules/Clean.cpp", "int clean() { return 1; }\n");
    writeFile(tree, file, text);
    return tree;
}

// Whether the check failed, saying it found this name at this line of the
// file, as it says each finding
bool foundAt(const Checked& checked, const std::string& file, int line,
             const std::string& name)
{
    return failed(checked) &&
           saidLine(checked, file + ":" + std::to_string(line) + " has " +
                                 name);
}

}

TEST_CASE("The same-order check finds a name from the standard library "
          "broken across lines, on the line it starts on")
{
    const std::string file = "src/rules/Broken.cpp";
    const std::string tree =
        treeWith("broken", file,
                 "// A sort written over two lines\n"
                 "void f(V& v)\n"
                 "{\n"
                 "    std::\n"
                 "        sort(v.begin(), v.end());\n"
                 "    std ::\n"
                 "    ranges :: shuffle(v, g);\n"
                 "}\n");
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(foundAt(checked, file, 4, "std::sort"));
    CHECK(foundAt(checked, file, 6, "std::ranges::shuffle"));
}

TEST_CASE("The same-order check finds a container keyed by a pointer whose "
          "< is on the next line, and using namespace std over two")
{
    const std::string file = "src/content/Keyed.cpp";
    const std::string tree =
        treeWith("next_line", file,
                 "// A map whose key is on the line after its name\n"
                 "std::map\n"
                 "    <const Card*, int> counts;\n"
                 "using namespace\n"
                 "    std;\n");
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(foundAt(checked, file, 2, "std::map keyed by a pointer"));
    CHECK(foundAt(checked, file, 4, "using namespace std"));
}

TEST_CASE("The same-order check finds a container keyed by a pointer "
          "through an alias, a using or a typedef, in any file it reads")
{
    // The aliases are in one file and the containers in another, as a
    // header and its code would have them, and one alias names another
    const std::string file = "src/rules/Aliased.cpp";
    const std::string tree =
        treeWith("aliases", file,
                 "// Containers keyed by aliases of pointers\n"
                 "std::map<CardPtr, int> counts;\n"
                 "std::set<rules::EnemyPtr> hit;\n"
                 "std::multiset<const Held> held;\n"
                 "std::map<Count, CardPtr> fine;\n");
    writeFile(tree, "src/runner/Aliases.h",
              "// Aliases, as a header might have them\n"
              "using CardPtr = const Card*;\n"
              "typedef Enemy *EnemyPtr;\n"
              "using Held = std::shared_ptr<Find>;\n"
              "using Count = int;\n");
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(foundAt(checked, file, 2, "std::map keyed by a pointer"));
    CHECK(foundAt(checked, file, 3, "std::set keyed by a pointer"));
    CHECK(foundAt(checked, file, 4, "std::multiset keyed by a pointer"));
    CHECK(checked.said.find(file + ":5 ") == std::string::npos);
}

TEST_CASE("The same-order check still lets be an alias of a value, and a "
          "name that only looks like one across lines")
{
    const std::string tree =
        treeWith("values", "src/rules/Values.cpp",
                 "// Nothing here is a problem\n"
                 "using Id = std::string;\n"
                 "typedef int Level;\n"
                 "std::map<Id, int> byId;\n"
                 "std::set<\n"
                 "    Level> levels;\n"
                 "mystd::\n"
                 "    sort(v);\n"
                 "std::stable_sort(v.begin(),\n"
                 "                 v.end());\n");
    const Checked checked = checkOrder(tree);
    CAPTURE(checked.said);
    CHECK(passedSaying(checked, "The same-order check passed"));
}
