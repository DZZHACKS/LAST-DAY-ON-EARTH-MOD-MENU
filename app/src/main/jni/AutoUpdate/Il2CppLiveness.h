#pragma once

// =====================================================================
//  Il2CppLiveness.h — extensão do AutoUpdate/Il2Cpp.h existente.
//
//  Adiciona DUAS funções que o Il2Cpp.h/.cpp originais NÃO têm e que o
//  InboxAddItem.h (e outros .h prontos que usam heap-walk) esperam
//  encontrar soltas, sem namespace:
//
//      std::vector<void*> Il2CppFindObjects(image, namespaze, clazz);
//      void*               Il2CppGetMethod(image, namespaze, clazz, name, argsCount);
//
//  Não precisa mexer no seu Il2Cpp.cpp/.h original — só incluir este
//  header DEPOIS de "AutoUpdate/Il2Cpp.h" e compilar o Il2CppLiveness.cpp
//  junto no seu CMakeLists/Android.mk.
// =====================================================================

#include "AutoUpdate/Il2Cpp.h"
#include <vector>

// Il2CppFindObjects: faz heap-walk (GC liveness scan) e retorna TODAS as
// instâncias vivas de uma classe. Usado para achar objetos sem precisar
// de hook no construtor (ex.: achar a instância do Inbox já carregada).
std::vector<void*> Il2CppFindObjects(const char *image, const char *namespaze, const char *clazz);

// Il2CppGetMethod: igual ao Il2CppGetMethodOffset, mas retorna o
// MethodInfo* (ponteiro pra struct), não o function pointer cru.
// Necessário pra chamar métodos IL2CPP que pedem o MethodInfo* como
// último argumento (convenção de invoke do il2cpp).
void *Il2CppGetMethod(const char *image, const char *namespaze, const char *clazz, const char *name, int argsCount = 0);
