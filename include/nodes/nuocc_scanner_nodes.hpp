#pragma once

#include <string>
#include <utility>

#include "nodes/nuocc_nodes.hpp"
#include "utils/nuocc_types.hpp"

namespace nuocc
{

template<typename T, NodeTag tag>
class Literal : public Node
{
public:
    Literal() : Node(tag) {}
    explicit Literal(T value) : Node(tag), value_(std::move(value)) {}

    Literal(const Literal&) = default;
    Literal(Literal&&) noexcept = default;
    Literal& operator=(const Literal&) = default;
    Literal& operator=(Literal&&) noexcept = default;
    ~Literal() override = default;

public:
    const T& GetValue() const
    {
        return value_;
    }

private:
    T value_{};
};

class KeyWord : public Node
{
public:
    KeyWord() : Node(T_KeyWord) {}
    explicit KeyWord(NodeTag word) : Node(T_KeyWord), word_(word) {}

    KeyWord(const KeyWord&) = default;
    KeyWord(KeyWord&&) noexcept = default;
    KeyWord& operator=(const KeyWord&) = default;
    KeyWord& operator=(KeyWord&&) noexcept = default;
    ~KeyWord() override = default;

public:
    NodeTag GetWord() const
    {
        return word_;
    }

private:
    NodeTag word_ = T_UnknownToken;
};

class Identifier : public Node
{
public:
    Identifier() : Node(T_Identifier) {}
    explicit Identifier(std::string name) :
        Node(T_Identifier),
        name_(std::move(name)) {}

    Identifier(const Identifier&) = default;
    Identifier(Identifier&&) noexcept = default;
    Identifier& operator=(const Identifier&) = default;
    Identifier& operator=(Identifier&&) noexcept = default;
    ~Identifier() override = default;

public:
    const std::string& GetName() const
    {
        return name_;
    }

private:
    std::string name_;
};

}   /* namespace nuocc */
