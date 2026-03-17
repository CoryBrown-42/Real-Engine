#pragma once

#include <vector>
#include <string>

#include <imgui.h>

namespace RealEngine {
    enum class NodeType {
        Start,
        End,
        Add,
        Float,
        Print
    };

    struct Node {
        int id;
        std::string name;
        ImVec2 pos, size;
        NodeType type;
        
        std::vector<int> inputs;
        std::vector<int> outputs;
        std::vector<float> inputValues;
        float value = 0.0f;

        Node(int id, const std::string& name, const ImVec2& pos, NodeType type)
            : id(id), name(name), pos(pos), size(100, 50), type(type) {}

        virtual ~Node() = default;

        ImVec2 GetInputSlotPos(int slot_idx) const {
            return ImVec2(pos.x, pos.y + size.y * ((float)slot_idx + 1) / ((float)inputs.size() + 1));
        }

        ImVec2 GetOutputSlotPos(int slot_idx) const {
            return ImVec2(pos.x + size.x, pos.y + size.y * ((float)slot_idx + 1) / ((float)outputs.size() + 1));
        }

        virtual void Process() {}
    };
}
