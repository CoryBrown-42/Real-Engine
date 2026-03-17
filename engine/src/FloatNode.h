#pragma once

#include "Node.h"

namespace RealEngine {
    struct FloatNode : public Node {
        FloatNode(int id, const std::string& name, const ImVec2& pos, NodeType type)
            : Node(id, name, pos, type) {
            outputs.resize(1);
        }

        void Process() override {
            // Value is set from the editor
        }
    };
}
