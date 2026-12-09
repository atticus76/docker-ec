#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include "lib.h"

using namespace rx;

// An argument is either "quoted text" (used literally) or a bare word (a variable name).
struct Arg
{
    std::string text;
    bool quoted;
};

using Handler = std::function<void(const std::vector<Arg> &args)>;

namespace
{
    std::string lower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c)
                       { return std::tolower(c); }); // lambda's! hooray!
        return s;
    }

    // Splits a line into space-separated arguments, keeping quoted text together.
    std::vector<Arg> tokenize(const std::string &line)
    {
        std::vector<Arg> args;
        size_t i = 0;
        while (i < line.size())
        {
            if (line[i] == ' ')
            {
                i++;
                continue;
            }
            if (line[i] == '"')
            {
                std::string text;
                i++; // skip opening quote
                while (i < line.size() && line[i] != '"')
                {
                    if (line[i] == '\\' && i + 1 < line.size())
                        i++; // take the next character literally
                    text += line[i++];
                }
                if (i == line.size())
                    throw std::invalid_argument("unterminated quote");
                i++; // skip closing quote
                args.push_back({text, true});
            }
            else
            {
                size_t end = line.find_first_of(" \"", i);
                if (end == std::string::npos)
                    end = line.size();
                args.push_back({line.substr(i, end - i), false});
                i = end;
            }
        }
        return args;
    }

    void requireCount(const std::vector<Arg> &args, size_t n, const std::string &usage)
    {
        if (args.size() != n)
            throw std::invalid_argument("usage: " + usage);
    }
}

int main()
{
    // Variables hold the regex's source text, not a parsed tree: it can be
    // parsed either simplified or literal on demand, and nothing needs deleting.
    std::map<std::string, std::string> vars;
    bool running = true;

    // Quoted args are used as-is; bare words are looked up as variables.
    auto value = [&](const Arg &arg) -> std::string
    {
        if (arg.quoted)
            return arg.text;
        auto it = vars.find(arg.text);
        if (it == vars.end())
            throw std::invalid_argument("undefined variable: " + arg.text + " (quote literal text)");
        return it->second;
    };

    // unique_ptr deletes the tree even if a command throws partway through.
    auto parse = [&](const Arg &arg, bool simp)
    {
        return std::unique_ptr<Regex>(regex(value(arg), simp));
    };

    std::map<std::string, Handler> commands = {
        {"q", [&](const std::vector<Arg> &)
         { running = false; }},

        {"var", [&](const std::vector<Arg> &args)
         {
             requireCount(args, 2, "var <name> <exp>");
             if (args[0].quoted)
                 throw std::invalid_argument("variable names are not quoted");
             std::string src = value(args[1]);
             delete regex(src, false); // throws now if the regex is malformed
             vars[args[0].text] = src;
         }},

        {"print", [&](const std::vector<Arg> &args)
         {
             requireCount(args, 1, "print <exp>");
             std::cout << *parse(args[0], false) << "\n";
         }},

        {"simplify", [&](const std::vector<Arg> &args)
         {
             requireCount(args, 1, "simplify <exp>");
             std::cout << *parse(args[0], true) << "\n";
         }},

        {"matches", [&](const std::vector<Arg> &args)
         {
             requireCount(args, 2, "matches <exp> <str>");
             std::cout << (matches(parse(args[0], true).get(), value(args[1])) ? "true" : "false") << "\n";
         }},

        {"contains", [&](const std::vector<Arg> &args)
         {
             requireCount(args, 2, "contains <exp> <str>");
             std::cout << (contains(parse(args[0], true).get(), value(args[1])) ? "true" : "false") << "\n";
         }},

        {"vars", [&](const std::vector<Arg> &)
         {
             for (const auto &[name, src] : vars)
                 std::cout << name << " = \"" << src << "\"\n";
         }},

        {"help", [&](const std::vector<Arg> &)
         {
             std::cout << "commands" << std::endl;
             std::cout << "-----------------------------------------------------------------------" << std::endl;
             std::cout << " var <name> <exp>          store a regex under a name" << std::endl;
             std::cout << " print <exp>               print the regex as written" << std::endl;
             std::cout << " simplify <exp>            print the simplified regex" << std::endl;
             std::cout << " matches <exp> <str>       does the regex match the whole string?" << std::endl;
             std::cout << " contains <exp> <str>      does the regex match some substring?" << std::endl;
             std::cout << " vars                      list stored variables" << std::endl;
             std::cout << " help                      list commands" << std::endl;
             std::cout << " q                         quit" << std::endl;
             std::cout << "<exp> and <str> are either \"quoted text\" or a variable name." << std::endl;
             std::cout << "Inside quotes, \\\" is a literal quote and \\\\ a literal backslash." << std::endl;
             std::cout << "Examples:  var x \"a | b\"    matches x \"b\"    contains \"ab"
                          "xx ab yy\""
                       << std::endl;
         }}};

    std::string input;
    while (running)
    {
        std::cout << ">> " << std::flush;
        if (!std::getline(std::cin, input))
            break; // EOF (Ctrl-D or end of piped input)

        try
        {
            std::vector<Arg> args = tokenize(input);
            if (args.empty())
                continue;

            std::string cmd = lower(args[0].text);
            args.erase(args.begin());

            auto it = commands.find(cmd);
            if (it == commands.end())
            {
                std::cout << "unknown command: " << cmd << " (try help)\n";
                continue;
            }
            it->second(args);
        }
        catch (const std::exception &e)
        {
            std::cout << "error: " << e.what() << "\n";
        }
    }
    return 0;
}
