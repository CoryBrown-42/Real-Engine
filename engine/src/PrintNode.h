#pragma once

#include "Node.h"
#include <iostream>

namespace RealEngine {
    struct PrintNode : public Node {
        PrintNode(int id, const std::string& name, const ImVec2& pos, NodeType type)
            : Node(id, name, pos, type) {
            inputs.resize(1);
            inputValues.resize(1);
        }

        void Process() override {
            std::cout << "PrintNode: " << inputValues[0] << std::endl;
        }
    };
}
