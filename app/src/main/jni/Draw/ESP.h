#ifndef ImGuiAndroid_ESP
#define ImGuiAndroid_ESP

#include "../ImGui/imgui_internal.h"

namespace ESP {
    
  void DrawLine(ImVec2 start, ImVec2 end,ImVec4 color,float size) {
   auto background = ImGui::GetBackgroundDrawList();
     if(background) {
    background->AddLine(start, end, ImColor(color.x, color.y, color.z, color.w),size);
   }
}

    /*void DrawBox(ImVec4 rect, ImVec4 color, float w) {
        ImVec2 v1(rect.x, rect.y);
        ImVec2 v2(rect.x + rect.z, rect.y);
        ImVec2 v3(rect.x + rect.z, rect.y + rect.w);
        ImVec2 v4(rect.x, rect.y + rect.w);

        DrawLine(v1, v2, color, w);
        DrawLine(v2, v3, color, w);
        DrawLine(v3, v4, color, w);
        DrawLine(v4, v1, color, w);
    }*/
	
	/*void DrawBox1(const ImVec4& rect, const ImVec4& color, float rounding, int flags, float thickness) {
        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        draw->AddRect(
            ImVec2(rect.x, rect.y), 
            ImVec2(rect.z, rect.w), 
            ImGui::ColorConvertFloat4ToU32(color), 
            rounding, 
            flags, 
            thickness
        );
    }*/
	

// ESP BOX + DrawBoxWithShadow
void DrawBox(Rect rect, ImVec4 color,float size)
{
        ImVec2 v1(rect.x, rect.y);
        ImVec2 v2(rect.x + rect.w, rect.y);
        ImVec2 v3(rect.x + rect.w, rect.y + rect.h);
        ImVec2 v4(rect.x, rect.y + rect.h);

        DrawLine(v1, v2, color,size);
        DrawLine(v2, v3, color,size);
        DrawLine(v3, v4, color,size);
        DrawLine(v4, v1, color,size);
    }
	
	Vector3 add(Vector3 a, Vector3 b) {
    Vector3 c;
    c.x= a.x + b.x;
    c.y = a.y + b.y;
    c.z = a.z + b.z;
    return c;
}

void DrawBoxWithShadow(Rect rect, ImVec4 boxColor, float size, ImVec4 shadowColor, float shadowOffset)
{
    // Desenha a sombra (preta) com deslocamento
    Rect shadowRect = Rect(
        rect.x + shadowOffset, 
        rect.y + shadowOffset, 
        rect.w, 
        rect.h
    );

    DrawBox(shadowRect, shadowColor, size);

    // Desenha a caixa branca por cima
    DrawBox(rect, boxColor, size);
}


// ESP CORTADO (FILLED) COM SOMBRA

void DrawBoxFilledWithCornerShadows(Rect rect, ImVec4 color, float size, ImVec4 shadowColor, float shadowOffset)
{
    ImVec2 v1(rect.x, rect.y);                     // Topo esquerdo
    ImVec2 v2(rect.x + rect.w, rect.y);            // Topo direito
    ImVec2 v3(rect.x + rect.w, rect.y + rect.h);   // Base direita
    ImVec2 v4(rect.x, rect.y + rect.h);            // Base esquerda

    float cornerSizeW = rect.w * 0.25f; // Tamanho do corte lateral (horizontal)
    float cornerSizeH = rect.h * 0.25f; // Tamanho do corte vertical

    // Função auxiliar para desenhar sombra no canto
    auto DrawShadow = [&](ImVec2 start, ImVec2 end) {
        DrawLine(ImVec2(start.x + shadowOffset, start.y + shadowOffset), 
                 ImVec2(end.x + shadowOffset, end.y + shadowOffset), 
                 shadowColor, size);
    };

    // Topo esquerdo (Sombra)
    DrawShadow(v1, ImVec2(v1.x + cornerSizeW, v1.y));
    DrawShadow(v1, ImVec2(v1.x, v1.y + cornerSizeH));

    // Topo direito (Sombra)
    DrawShadow(v2, ImVec2(v2.x - cornerSizeW, v2.y));
    DrawShadow(v2, ImVec2(v2.x, v2.y + cornerSizeH));

    // Base direita (Sombra)
    DrawShadow(v3, ImVec2(v3.x, v3.y - cornerSizeH));
    DrawShadow(v3, ImVec2(v3.x - cornerSizeW, v3.y));

    // Base esquerda (Sombra)
    DrawShadow(v4, ImVec2(v4.x + cornerSizeW, v4.y));
    DrawShadow(v4, ImVec2(v4.x, v4.y - cornerSizeH));

    // Agora desenha a caixa normal com cantos cortados
    DrawLine(v1, ImVec2(v1.x + cornerSizeW, v1.y), color, size);
    DrawLine(v1, ImVec2(v1.x, v1.y + cornerSizeH), color, size);

    DrawLine(v2, ImVec2(v2.x - cornerSizeW, v2.y), color, size);
    DrawLine(v2, ImVec2(v2.x, v2.y + cornerSizeH), color, size);

    DrawLine(v3, ImVec2(v3.x, v3.y - cornerSizeH), color, size);
    DrawLine(v3, ImVec2(v3.x - cornerSizeW, v3.y), color, size);

    DrawLine(v4, ImVec2(v4.x + cornerSizeW, v4.y), color, size);
    DrawLine(v4, ImVec2(v4.x, v4.y - cornerSizeH), color, size);
}




	
	
	
	void DrawVerticalHealth(Vector2 end, float h, float health) {
    float x = end.X;
    float y = end.Y;
    h = -h;

    // Cor padrão (Verde)
    ImVec4 clr = ImVec4(0, 255, 0, 255);

    // Ajuste de cores conforme a porcentagem da vida
    if (health <= 70) {
        clr = ImVec4(255, 255, 0, 255); // Amarelo
    }
    if (health <= 50) {
        clr = ImVec4(255, 165, 0, 255); // Laranja
    }
    if (health <= 30) {
        clr = ImVec4(255, 0, 0, 255); // Vermelho
    }

    // Calcula a altura da barra de vida
    float hpHeight = h * (health / 100.0f);

    // Retângulo da barra de vida (preenchida)
    Rect hpbar((x + h / 4) - 8, y, 4.0f, -h);
    Rect hp((x + h / 4) - 8, y - hpHeight, 2.0f, -h + hpHeight);

    // Desenha fundo da barra (preto)
    DrawBox(hpbar, ImVec4(0, 0, 0, 255), 3);

    // Desenha barra de vida com a cor correspondente
    DrawBox(hp, clr, 3);
}
	
	
	void DrawCircleHealth(ImVec2 position, int health, int max_health, float raddi) {
    float a_max = ((3.14159265359f * 2.0f));
    ImU32 healthColor = IM_COL32(0, 160, 0, 230); // GREEN
    if (health <= (max_health * 0.6)) {
        healthColor = IM_COL32(255, 255, 0, 110); // YELLOW
    }
    if (health < (max_health * 0.3)) {
        healthColor = IM_COL32(255, 0, 0, 255); // RED
    }
    ImGui::GetBackgroundDrawList()->PathArcTo(position, raddi, (-(a_max / 4.0f)) + (a_max / max_health) * (max_health - health), a_max - (a_max / 4.0f));
    ImGui::GetBackgroundDrawList()->PathStroke(healthColor, ImDrawFlags_None, 4);
}

	
	
	void DrawSquareFilled(ImVec2 center, float size, ImVec4 color)
{
    auto background = ImGui::GetBackgroundDrawList();

    if (background)
    {
        float halfSize = size / 2.0f;
        ImVec2 topLeft(center.x - halfSize, center.y - halfSize);
        ImVec2 bottomRight(center.x + halfSize, center.y + halfSize);

        background->AddRectFilled(topLeft, bottomRight, ImColor(color.x, color.y, color.z, color.w));
    }
}
	

	
    void DrawCircle(float X, float Y, float radius, bool filled, ImVec4 color) {
        auto background = ImGui::GetBackgroundDrawList();
        if(background) {
            if(filled) {
                background->AddCircleFilled(ImVec2(X, Y), radius, ImColor(color.x,color.y,color.z,color.w));
            } else {
                background->AddCircle(ImVec2(X, Y), radius, ImColor(color.x,color.y,color.z,color.w));
            }
        }
    }
    void DrawText(float size, ImVec2 position, ImVec4 color, const char *text) {
        auto background = ImGui::GetBackgroundDrawList();
        if(background) {
            background->AddText(NULL, size, position, ImColor(color.x,color.y,color.z,color.w), text);
        }
    }
}

//copy pested hehehe
string float_to_string_health (int value) 
{
    string str; 
    str = "HEALTH : ";
    str += std::to_string(value);
    return str;
}

#endif ImGuiAndroid_ESP
