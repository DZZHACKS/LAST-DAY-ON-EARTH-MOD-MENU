



#pragma once

#include "ImGui/imgui_internal.h"
#include <unordered_map>
#include <cstdio>


namespace ImGui
{
    bool AnimatedCheckbox(const char* label, bool* v);
    bool CustomCheckbox(const char* label, bool* v);
}

// MyAnimatedImGui.cpp (Animação de Fade - Estilo Vermelho)

// Estrutura para guardar o estado da animação
struct CheckBoxAnimState
{
    float AnimationProgress = 1.0f; // 0.0f = marcado, 1.0f = desmarcado
};

// Mapa estático para guardar os estados
static std::unordered_map<ImGuiID, CheckBoxAnimState> g_CheckboxAnimStates;

// Nossa função customizada - Quadrado na Esquerda, Menor, Mais Redondo
bool ImGui::AnimatedCheckbox(const char* label, bool* v)
{
    ImGuiWindow* window = GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = CalcTextSize(label, NULL, true);

    // --- Ajustes de Tamanho e Arredondamento ---
    const float square_sz = g.FontSize * 1.6f;
    float rounding = 10.0f;
    rounding = ImMin(rounding, square_sz * 0.5f);

    const ImVec2 pos = window->DC.CursorPos;
    const float line_height = ImMax(ImMin(window->DC.CurrLineSize.y, g.FontSize + style.FramePadding.y * 2), g.FontSize);

    // Bounding Box Total (sem usar operador '+')
    const ImRect total_bb(
            pos,
            ImVec2(
                    pos.x + square_sz + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f),
                    pos.y + ImMax(line_height, square_sz)
            )
    );

    ItemSize(total_bb, style.FramePadding.y);
    if (!ItemAdd(total_bb, id))
    {
        IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | ImGuiItemStatusFlags_Checkable | (*v ? ImGuiItemStatusFlags_Checked : 0));
        return false;
    }

    bool hovered, held;
    bool pressed = ButtonBehavior(total_bb, id, &hovered, &held);
    if (pressed)
    {
        *v = !(*v);
        MarkItemEdited(id);
    }

    // --- Animação (Fade) ---
    auto it = g_CheckboxAnimStates.find(id);
    if (it == g_CheckboxAnimStates.end())
    {
        it = g_CheckboxAnimStates.insert({ id, CheckBoxAnimState() }).first;
        it->second.AnimationProgress = *v ? 0.0f : 1.0f;
    }

    CheckBoxAnimState& anim_state = it->second;
    const float target_progress = *v ? 0.0f : 1.0f;
    anim_state.AnimationProgress = ImLerp(anim_state.AnimationProgress, target_progress, g.IO.DeltaTime * 12.0f);
    float alpha_multiplier = 1.0f - anim_state.AnimationProgress;

    ImDrawList* draw_list = window->DrawList;

    // --- Quadrado Esquerdo ---
    const float check_y_offset = (total_bb.GetHeight() - square_sz) * 0.5f;
    ImRect check_bb(
            ImVec2(total_bb.Min.x, total_bb.Min.y + check_y_offset),
            ImVec2(total_bb.Min.x + square_sz, total_bb.Max.y - check_y_offset)
    );

    // --- Cores ---
    const ImU32 col_bg_unchecked = ImColor(35, 35, 35, (int)(style.Alpha * 255));
    const ImU32 col_border       = ImColor(40, 40, 40, (int)(style.Alpha * 255));
    const ImU32 col_fill_checked = IM_COL32(200, 24, 34, 255);   // rouge ZUKE BR
    const ImU32 col_mark         = IM_COL32(255, 255, 255, 255);

    draw_list->AddRectFilled(check_bb.Min, check_bb.Max, col_bg_unchecked, rounding);
    draw_list->AddRect(check_bb.Min, check_bb.Max, col_border, rounding);

    // Preenchimento animado
    ImU32 col_fill_animated = (col_fill_checked & ~IM_COL32_A_MASK)
                              | (IM_F32_TO_INT8_SAT(alpha_multiplier * ImGui::ColorConvertU32ToFloat4(col_fill_checked).w) << IM_COL32_A_SHIFT);

    if (alpha_multiplier > 0.01f)
    {
        draw_list->AddRectFilled(check_bb.Min, check_bb.Max, col_fill_animated, rounding);
    }

    // Checkmark (✓)
    ImU32 col_mark_animated = (col_mark & ~IM_COL32_A_MASK)
                              | (IM_F32_TO_INT8_SAT(alpha_multiplier * ImGui::ColorConvertU32ToFloat4(col_mark).w) << IM_COL32_A_SHIFT);

    if (alpha_multiplier > 0.01f)
    {
        float check_padding = ImMax(square_sz * 0.25f, 2.0f);
        float checkmark_size = square_sz - check_padding * 2.0f;
        ImVec2 center = check_bb.GetCenter();
        ImVec2 check_pos(center.x - checkmark_size / 2.0f, center.y - checkmark_size / 2.0f);
        RenderCheckMark(draw_list, check_pos, col_mark_animated, checkmark_size);
    }

    // Label (Texto)
    if (label_size.x > 0.0f)
    {
        float label_y = check_bb.GetCenter().y - label_size.y * 0.5f;
        RenderText(
                ImVec2(check_bb.Max.x + style.ItemInnerSpacing.x, label_y),
                label
        );
    }

    IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | ImGuiItemStatusFlags_Checkable | (*v ? ImGuiItemStatusFlags_Checked : 0));

    return pressed;
}


bool CustomSlider(const char* label, float* v, float v_min, float v_max, const char* format = "%.0f")
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);

    // ── Dimensions : barre FINE et moderne ──
    float w = ImGui::CalcItemWidth();
    const float track_h = 18.0f;       // epaisseur de la barre
    const float grab_r  = 11.0f;      // rayon du curseur
    const float row_h   = 29.0f;      // hauteur de la zone de tap
    const float text_spacing = 6.0f;

    ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
    char value_buf[64];
    snprintf(value_buf, sizeof(value_buf), format, *v);
    ImVec2 value_size = ImGui::CalcTextSize(value_buf, NULL, true);

    ImVec2 pos = window->DC.CursorPos;
    float total_h = label_size.y + text_spacing + row_h;
    ImRect total_bb(pos, ImVec2(pos.x + w, pos.y + total_h));

    ImRect slider_bb(
            ImVec2(pos.x, pos.y + label_size.y + text_spacing),
            ImVec2(pos.x + w, pos.y + label_size.y + text_spacing + row_h)
    );

    ImGui::ItemSize(total_bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(total_bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(slider_bb, id, &hovered, &held);

    // le curseur reste a l'interieur de la barre : piste utile [x0, x1]
    float x0 = slider_bb.Min.x + grab_r;
    float x1 = slider_bb.Max.x - grab_r;
    if (held || pressed)
    {
        float t = (x1 > x0) ? (g.IO.MousePos.x - x0) / (x1 - x0) : 0.0f;
        t = ImClamp(t, 0.0f, 1.0f);
        *v = v_min + (v_max - v_min) * t;
        ImGui::MarkItemEdited(id);
    }

    // Animations (valeur qui glisse + halo au survol)
    ImGuiStorage* storage = &window->StateStorage;
    float anim_v = storage->GetFloat(id, *v);
    anim_v += (*v - anim_v) * ImClamp(18.0f * g.IO.DeltaTime, 0.0f, 1.0f);
    storage->SetFloat(id, anim_v);

    float anim_hover = storage->GetFloat(id + 1, 0.0f);
    float target_hover = (hovered || held) ? 1.0f : 0.0f;
    anim_hover += (target_hover - anim_hover) * ImClamp(12.0f * g.IO.DeltaTime, 0.0f, 1.0f);
    storage->SetFloat(id + 1, anim_hover);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Couleurs
    ImU32 col_track = ImGui::GetColorU32(ImVec4(0.18f, 0.12f, 0.13f, 1.00f));
    ImU32 col_fill  = ImGui::GetColorU32(ImVec4(0.96f, 0.13f, 0.17f, 1.00f));  // rouge ZUKE BR
    ImU32 col_glow  = ImGui::GetColorU32(ImVec4(0.96f, 0.13f, 0.17f, 0.28f));
    ImU32 col_text  = ImGui::GetColorU32(ImVec4(0.80f, 0.80f, 0.84f, 1.00f));
    ImU32 col_val   = ImGui::GetColorU32(ImVec4(1.00f, 0.45f, 0.47f, 1.00f));  // valeur rouge clair

    // Label + valeur (valeur alignee a droite, violet clair)
    draw_list->AddText(pos, col_text, label);
    draw_list->AddText(ImVec2(total_bb.Max.x - value_size.x, pos.y), col_val, value_buf);

    float ty = slider_bb.GetCenter().y;
    float fraction = ImClamp((anim_v - v_min) / (v_max - v_min), 0.0f, 1.0f);
    float grab_x = x0 + (x1 - x0) * fraction;

    // Piste (fond) : pilule fine arrondie
    ImVec2 tmin(slider_bb.Min.x, ty - track_h * 0.5f);
    ImVec2 tmax(slider_bb.Max.x, ty + track_h * 0.5f);
    draw_list->AddRectFilled(tmin, tmax, col_track, track_h * 0.5f);

    // Partie remplie (violet vif, arrondie)
    if (grab_x > tmin.x + 0.5f)
        draw_list->AddRectFilled(tmin, ImVec2(grab_x, tmax.y), col_fill, track_h * 0.5f);

    // Curseur : halo au survol + disque blanc + anneau violet
    float r = grab_r + anim_hover * 2.0f;
    if (anim_hover > 0.01f)
        draw_list->AddCircleFilled(ImVec2(grab_x, ty), r + 5.0f, col_glow);
    draw_list->AddCircleFilled(ImVec2(grab_x, ty), r, IM_COL32(255, 255, 255, 255));
    draw_list->AddCircle(ImVec2(grab_x, ty), r, col_fill, 0, 2.5f);

    return (held || pressed);
}
