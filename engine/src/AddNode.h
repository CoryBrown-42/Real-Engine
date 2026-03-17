#pragma once

#include "Node.h"

namespace RealEngine {
    struct AddNode : public Node {
        AddNode(int id, const std::string& name, const ImVec2& pos, NodeType type)
            : Node(id, name, pos, type) {
            inputs.resize(2);
            outputs.resize(1);
            inputValues.resize(2);
        }

        void Process() override {
            value = inputValues[0] + inputValues[1];
        }
    };
}
