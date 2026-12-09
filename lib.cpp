#include "lib.h"

namespace rx
{
    namespace
    {
        Regex *D(std::string_view s, bool simp);
        Regex *S(std::string_view s, bool simp);
        Regex *K(std::string_view s, bool simp);
        Regex *atom(std::string_view s, bool simp);
        size_t paren(std::string_view s, size_t open)
        {
            int depth = 0;
            for (size_t i = open; i < s.length(); i++)
            {
                if (s[i] == '(')
                    depth++;
                else if (s[i] == ')')
                    depth--;
                if (depth == 0)
                    return i;
            }
            throw std::invalid_argument("unbalanced parentheses");
        }

        Regex *D(std::string_view s, bool simp)
        {
            size_t c = 0;
            while (c < s.length())
            {
                if (s[c] == '|')
                    if (simp)
                        return Disj::make(D(s.substr(0, c), simp), D(s.substr(c + 1), simp));
                    else
                        return new Disj(D(s.substr(0, c), simp), D(s.substr(c + 1), simp));
                else if (s[c] == '(')
                    c = paren(s, c);
                c++;
            }
            return S(s, simp);
        }

        Regex *S(std::string_view s, bool simp)
        {
            if (s == "")
                return K(s, simp);

            size_t end = (s[0] == '(') ? paren(s, 0) + 1 : 1;
            while (end < s.size() && (s[end] == '*' || s[end] == '+' || s[end] == '?'))
                end++;
            if (end == s.size())
                return K(s, simp);
            if (simp)
                return Seq::make(K(s.substr(0, end), simp), S(s.substr(end), simp));
            else
                return new Seq(K(s.substr(0, end), simp), S(s.substr(end), simp));
        }

        Regex *K(std::string_view s, bool simp)
        {
            if (s == "")
                return atom(s, simp);
            char op = s[s.length() - 1];
            if (op != '*' && op != '+' && op != '?')
                return atom(s, simp);
            Regex *r = K(s.substr(0, s.length() - 1), simp);
            switch (op)
            {
            case '*':
                return simp ? Star::make(r) : new Star(r);
            case '?':
                return simp ? Disj::make(new Epsilon(), r) : new Disj(new Epsilon(), r);
            case '+':
                return simp ? Seq::make(r, Star::make(r->clone())) : new Seq(r, new Star(r->clone()));
            }
            return nullptr;
        }

        Regex *atom(std::string_view s, bool simp)
        {
            if (s == "")
                return new Epsilon();
            else if (s == "()") // empty set: matches nothing
                return new Empty();
            else if (s[0] == '(')
                return D(s.substr(1, s.length() - 2), simp);
            else if (s[0] == '.')
                return new Wildcard();
            else if (s[0] == '#') // epsilon: matches only the empty string
                return new Epsilon();
            return new Char(s[0]);
        }
    }

    Regex *regex(std::string s, bool simp)
    {
        return D(s, simp);
    }

    bool matches(Regex *r, std::string s)
    {
        Regex *clone = r->clone();
        for (char c : s)
        {
            Regex *n = clone->deriv(c);
            delete clone;
            clone = n;
        }
        bool flag = clone->is_nullable();
        delete clone;
        return flag;
    }

    // matches checks the whole string; contains checks for a matching substring.
    bool contains(Regex *r, std::string s)
    {
        Regex *wrapped = Seq::make(Seq::make(Star::make(new Wildcard()), r->clone()), Star::make(new Wildcard()));
        bool flag = matches(wrapped, s);
        delete wrapped;
        return flag;
    }
}