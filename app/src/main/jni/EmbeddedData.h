#pragma once
// =====================================================================
//  EmbeddedData.h — acces aux donnees binaires LOURDES du mod :
//    - police texte Google Sans (compressee stb)
//    - polices d'icones Font Awesome (5 : Iconcpp2.h, 6 : autofont_data.h)
//    - icones pets de secours (PNG, PetIcons.h)
//
//  Ces ~1,7 Mo de tableaux etaient re-analyses par clang a CHAQUE build de
//  main.cpp (un seul enorme fichier, compile sur le telephone par AIDE).
//  Ils vivent maintenant dans EmbeddedData.cpp, compile UNE fois : tant que
//  ce fichier ne change pas, ndk-build reutilise EmbeddedData.o et une
//  modif du menu ne recompile que main.cpp, sans ces donnees.
//
//  Les tableaux des en-tetes generes sont "static" (lien interne) : on les
//  expose donc par des fonctions, sans toucher aux fichiers generes.
// =====================================================================

const void*  Emb_GoogleSansData();
int          Emb_GoogleSansSize();
const void*  Emb_FontAwesome5Data();
int          Emb_FontAwesome5Size();
const char*  Emb_FontAwesome6Base85();

// Icone pet embarquee "dossier/id" (PNG). false si absente.
bool Emb_PetIconRaw(const char* folder, const char* id, const unsigned char** d, int* len);
