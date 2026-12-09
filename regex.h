#pragma once
#include <string>
#include <stdexcept>
#include <iostream>

// This is the code we wrote in class, with one more `contains`
// function stubbed out at the bottom. Note the gaps in this
// code and the tests---a few require further additions not noted here.

// enums for differentiating classes. make a getType() method x
// make functions that act as smart constructors. implemented per method.

// act as a simplify method. Pass in clones as args and make sure we delete them if necessary
// clone method x
// override equals?

namespace rx
{
    enum class RegexType
    {
        Disj,
        Seq,
        Star,
        Char,
        Epsilon,
        Empty,
        Wildcard
    };

    class Regex
    {
    public:
        virtual ~Regex() {}
        virtual bool is_nullable() const = 0;
        virtual bool is_empty() const = 0;
        virtual Regex *deriv(char c) const = 0;
        virtual Regex *clone() const = 0;
        virtual RegexType getType() const = 0;
        virtual bool operator==(const Regex &other) const = 0;
        virtual void print(std::ostream &os) const = 0;
    };

    inline std::ostream &operator<<(std::ostream &os, const Regex &r)
    {
        r.print(os);
        return os;
    }

    class Empty : public Regex
    {
        Empty(const Empty &) = delete;
        Empty &operator=(const Empty &) = delete;

    public:
        Empty() = default;
        bool is_nullable() const final { return false; }         // doesn't contain epsilon
        bool is_empty() const final { return true; }             // is empty set
        Regex *deriv(char) const final { return new Empty(); } // return an empty set (D(0, a) = 0

        Regex *clone() const final { return new Empty(); }

        RegexType getType() const final { return RegexType::Empty; }

        bool operator==(const Regex &other) const final
        {
            return (this->getType() == other.getType());
        }

        void print(std::ostream &os) const final
        {
            os << "()";
        }
    };

    class Epsilon : public Regex
    {
        Epsilon(const Epsilon &) = delete;
        Epsilon &operator=(const Epsilon &) = delete;

    public:
        Epsilon() = default;
        bool is_nullable() const final { return true; }
        bool is_empty() const final { return false; }
        Regex *deriv(char) const final { return new Empty(); } // return empty set unless c is ""

        Regex *clone() const final { return new Epsilon(); }

        RegexType getType() const final { return RegexType::Epsilon; }

        bool operator==(const Regex &other) const final
        {
            return (this->getType() == other.getType());
        }

        void print(std::ostream &os) const final
        {
            os << "#";
        }
    };

    class Char : public Regex
    {
    private:
        char c;
        Char(const Char &) = delete;
        Char &operator=(const Char &) = delete;

    public:
        Char(char _c) : c(_c) {}
        bool is_nullable() const final { return false; }
        bool is_empty() const final { return false; }
        Regex *deriv(char _c) const final
        {
            if (c == _c)
                return new Epsilon();
            return new Empty();
        }

        Regex *clone() const final { return new Char(c); }

        RegexType getType() const final { return RegexType::Char; }

        bool operator==(const Regex &other) const final
        {
            if (this->getType() != other.getType())
                return false;
            return (this->c == static_cast<const Char &>(other).c);
        }

        void print(std::ostream &os) const final
        {
            os << c;
        }
    };

    class Disj final : public Regex
    {
    private:
        Regex *left;
        Regex *right;

    public:
        Disj(Regex *r0, Regex *r1)
            : left(r0), right(r1) {}
        Disj(const Disj &) = delete;
        Disj &operator=(const Disj &) = delete;
        ~Disj() final
        {
            delete left;
            delete right;
        }

        bool is_nullable() const final
        {
            return left->is_nullable() || right->is_nullable();
        }

        bool is_empty() const final
        {
            return left->is_empty() && right->is_empty();
        }

        Regex *deriv(char _c) const final
        {
            return Disj::make(left->deriv(_c), right->deriv(_c));
        }

        Regex *clone() const final { return new Disj(left->clone(), right->clone()); }

        RegexType getType() const final { return RegexType::Disj; }

        static Regex *make(Regex *left, Regex *right)
        {
            // Empty cases
            if (left->getType() == RegexType::Empty)
            {
                delete left;
                return right;
            }
            if (right->getType() == RegexType::Empty)
            {
                delete right;
                return left;
            }
            // a | a
            if (*left == *right)
            {
                delete right;
                return left;
            }
            // base case
            return new Disj(left, right);
        }

        bool operator==(const Regex &other) const final
        {
            if (this->getType() != other.getType())
                return false;

            const Disj &casted = static_cast<const Disj &>(other);

            return (*(this->left) == *(casted.left) &&
                    *(this->right) == *(casted.right));
        }

        void print(std::ostream &os) const final
        {
            this->left->print(os);
            os << "|";
            this->right->print(os);
        }
    };

    class Seq final : public Regex
    {
    private:
        Regex *left;
        Regex *right;

    public:
        Seq(Regex *r0, Regex *r1) : left(r0), right(r1) {}
        Seq(const Seq &) = delete;
        Seq &operator=(const Seq &) = delete;
        ~Seq() final
        {
            delete left;
            delete right;
        }
        bool is_nullable() const final
        {
            return left->is_nullable() && right->is_nullable();
        }

        bool is_empty() const final
        {
            return left->is_empty() || right->is_empty();
        }

        Regex *deriv(char _c) const final
        {
            return !left->is_nullable() ? Seq::make(left->deriv(_c), right->clone())
                                        : Disj::make(Seq::make(left->deriv(_c), right->clone()), right->deriv(_c));
        }

        Regex *clone() const final { return new Seq(left->clone(), right->clone()); }

        RegexType getType() const final { return RegexType::Seq; }

        static Regex *make(Regex *left, Regex *right)
        {
            // a0
            if (left->getType() == RegexType::Empty || right->getType() == RegexType::Empty)
            {
                delete left;
                delete right;
                return new Empty();
            }
            // ea
            if (left->getType() == RegexType::Epsilon)
            {
                delete left;
                return right;
            }
            // ae
            if (right->getType() == RegexType::Epsilon)
            {
                delete right;
                return left;
            }
            // base case
            return new Seq(left, right);
        }

        bool operator==(const Regex &other) const final
        {
            if (this->getType() != other.getType())
                return false;

            const Seq &casted = static_cast<const Seq &>(other);

            return (*(this->left) == *(casted.left) &&
                    *(this->right) == *(casted.right));
        }

        void print(std::ostream &os) const final
        {
            bool l = (((int)this->left->getType() < (int)this->getType()));
            bool r = ((int)this->right->getType() < (int)this->getType());

            if (l)
                os << "(";
            this->left->print(os);
            if (l)
                os << ")";

            if (r)
                os << "(";
            this->right->print(os);
            if (r)
                os << ")";
        }
    };

    class Star final : public Regex
    {
    private:
        Regex *child;

    public:
        Star(Regex *r0) : child(r0) {}
        Star(const Star &) = delete;
        Star &operator=(const Star &) = delete;
        ~Star() final
        {
            delete child;
        }
        bool is_nullable() const final
        {
            return true;
        }
        bool is_empty() const final
        {
            return false;
        }
        Regex *deriv(char _c) const final
        {
            return Seq::make(child->deriv(_c), this->clone());
        }

        Regex *clone() const final { return new Star(child->clone()); }

        RegexType getType() const final { return RegexType::Star; }

        static Regex *make(Regex *child)
        {
            // 0
            if (child->getType() == RegexType::Empty)
            {
                delete child;
                return new Epsilon();
            }
            // epsilon
            if (child->getType() == RegexType::Epsilon)
            {
                delete child;
                return new Epsilon();
            }
            // base case
            return new Star(child);
        }

        bool operator==(const Regex &other) const final
        {
            if (this->getType() != other.getType())
                return false;
            return (*(this->child) == *(static_cast<const Star &>(other).child));
        }

        void print(std::ostream &os) const final
        {
            if ((int)this->child->getType() < (int)this->getType())
            {
                os << "(";
                this->child->print(os);
                os << ")*";
            }
            else
            {
                this->child->print(os);
                os << "*";
            }
        }
    };

    class Wildcard final : public Regex
    {
        Wildcard(const Wildcard &) = delete;
        Wildcard &operator=(const Wildcard &) = delete;

    public:
        Wildcard() = default;
        bool is_nullable() const final { return false; }
        bool is_empty() const final { return false; }
        Regex *deriv(char) const final { return new Epsilon(); }
        Regex *clone() const final { return new Wildcard(); }
        RegexType getType() const final { return RegexType::Wildcard; }
        bool operator==(const Regex &other) const final { return this->getType() == other.getType(); }
        void print(std::ostream &os) const final
        {
            os << ".";
        }
    };
}