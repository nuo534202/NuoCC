#pragma once

#include "nodes/nuocc_nodes_tag.hpp"

namespace nuocc
{

class Node
{
public:
    Node() = default;
    explicit Node(NodeTag tag) : tag_(tag) {}

protected:
    /* Derived nodes may copy or move the base, but callers cannot slice one. */
    Node(const Node&) = default;
    Node(Node&&) noexcept = default;
    Node& operator=(const Node&) = default;
    Node& operator=(Node&&) noexcept = default;

public:
    virtual ~Node() = default;

public:
    NodeTag GetNodeTag() const
    {
        return tag_;
    }

    bool IsA(NodeTag tag) const
    {
        return tag_ == tag;
    }

private:
    NodeTag tag_ = T_UnknownToken;
};

}   /* namespace nuocc */
