#pragma once
#include "regex.h"
namespace rx
{

    Regex *regex(std::string s, bool simp);
    bool matches(Regex *r, std::string s);
    bool contains(Regex *r, std::string s);
}