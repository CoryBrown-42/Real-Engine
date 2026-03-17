#pragma once

#include <vector>
#include <memory>
#include "Node.h"

namespace RealEngine {
    class NodeEditor {
    public:
        NodeEditor();
        ~NodeEditor();

        void Draw();
        void Process();

    private:
        std::vector<std::shared_ptr<Node>> nodes;
        std::vector<std::pair<int, int>> links;
        int next_id = 0;
    };
}
