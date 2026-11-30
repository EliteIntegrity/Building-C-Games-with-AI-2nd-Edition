#pragma once
#include <string>    // std::string, for ids and names

namespace rules
{

// An enemy's definition. Chapter 7 gives it moves
struct EnemyDef
{
    std::string id;
    std::string name;
    int health = 1;
};

}
