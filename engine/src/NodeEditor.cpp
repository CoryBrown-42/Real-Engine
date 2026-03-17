#include "NodeEditor.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "AddNode.h"
#include "FloatNode.h"
#include "PrintNode.h"
#include <iostream>
#include <algorithm>

namespace RealEngine {

    NodeEditor::NodeEditor() {
        nodes.emplace_back(std::make_shared<Node>(next_id++, "Start", ImVec2(40, 50), NodeType::Start));
        nodes.back()->outputs.resize(1);

        nodes.emplace_back(std::make_shared<Node>(next_id++, "End", ImVec2(400, 50), NodeType::End));
        nodes.back()->inputs.resize(1);

        nodes.emplace_back(std::make_shared<AddNode>(next_id++, "Add", ImVec2(200, 50), NodeType::Add));
        
        nodes.emplace_back(std::make_shared<FloatNode>(next_id++, "Float", ImVec2(40, 150), NodeType::Float));

        nodes.emplace_back(std::make_shared<PrintNode>(next_id++, "Print", ImVec2(400, 150), NodeType::Print));

    }

    NodeEditor::~NodeEditor() {}

    void NodeEditor::Draw() {
        ImGui::Begin("Node Editor");
        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        // Split channels: 0 = node background, 1 = node content
        draw_list->ChannelsSplit(2);

        // Handle connections
        static int selected_pin = -1;
        static int selected_node_id = -1;
        static bool is_input = false;

        // Draw links
        for (const auto& link : links) {
            ImVec2 p1 = nodes[link.first]->GetOutputSlotPos(0);
            ImVec2 p2 = nodes[link.second]->GetInputSlotPos(0);
            draw_list->AddLine(p1, p2, IM_COL32(200, 200, 100, 255), 3.0f);
        }

        // Draw nodes
        for (auto& node : nodes) {
            ImGui::PushID(node->id);
            ImVec2 node_rect_min = ImGui::GetWindowPos() + node->pos;

            draw_list->ChannelsSetCurrent(1);
            ImGui::SetCursorScreenPos(node_rect_min + ImVec2(5, 5));
            ImGui::Text("%s", node->name.c_str());

            if (node->type == NodeType::Float) {
                ImGui::SetCursorScreenPos(node_rect_min + ImVec2(5, 25));
                ImGui::SetNextItemWidth(80);
                ImGui::DragFloat("##value", &node->value, 0.1f);
            }

            draw_list->ChannelsSetCurrent(0);
            ImGui::SetCursorScreenPos(node_rect_min);
            ImGui::InvisibleButton("node", node->size);

            if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                node->pos = node->pos + ImGui::GetIO().MouseDelta;
            }

            draw_list->AddRectFilled(node_rect_min, node_rect_min + node->size, IM_COL32(60, 60, 60, 255), 4.0f);
            draw_list->AddRect(node_rect_min, node_rect_min + node->size, IM_COL32(100, 100, 100, 255), 4.0f);

            for (size_t j = 0; j < node->inputs.size(); ++j) {
                ImVec2 pin_pos = ImGui::GetWindowPos() + node->GetInputSlotPos(j);
                ImGui::SetCursorScreenPos(pin_pos - ImVec2(5,5));
                ImGui::InvisibleButton(("input" + std::to_string(node->id) + std::to_string(j)).c_str(), ImVec2(10,10));
                if (ImGui::IsItemClicked()) {
                    if (selected_pin != -1 && !is_input) {
                        links.push_back({ selected_node_id, node->id });
                        selected_pin = -1;
                        selected_node_id = -1;
                    }
                }
                draw_list->AddCircleFilled(pin_pos, 5.f, IM_COL32(150, 150, 150, 255));
            }

            for (size_t j = 0; j < node->outputs.size(); ++j) {
                ImVec2 pin_pos = ImGui::GetWindowPos() + node->GetOutputSlotPos(j);
                 ImGui::SetCursorScreenPos(pin_pos - ImVec2(5,5));
                ImGui::InvisibleButton(("output" + std::to_string(node->id) + std::to_string(j)).c_str(), ImVec2(10,10));
                if (ImGui::IsItemClicked()) {
                    selected_pin = j;
                    selected_node_id = node->id;
                    is_input = false;
                }
                draw_list->AddCircleFilled(pin_pos, 5.f, IM_COL32(150, 150, 150, 255));
            }
            ImGui::PopID();
        }
        
        draw_list->ChannelsMerge();

        if (ImGui::Button("Process")) {
            Process();
        }

        ImGui::End();
    }

    void NodeEditor::Process() {
        for (auto& node : nodes) {
            if (node->type == NodeType::Start) {
                node->value = 10.0f;
            }
        }

        for (const auto& link : links) {
            auto from_node = std::find_if(nodes.begin(), nodes.end(), [id = link.first](const auto& n) { return n->id == id; });
            auto to_node = std::find_if(nodes.begin(), nodes.end(), [id = link.second](const auto& n) { return n->id == id; });
            
            if (from_node != nodes.end() && to_node != nodes.end()) {
                (*to_node)->inputValues[0] = (*from_node)->value;
            }
        }

        for (auto& node : nodes) {
            node->Process();
        }
    }
}
