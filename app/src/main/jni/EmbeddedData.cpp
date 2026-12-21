// =====================================================================
//  EmbeddedData.cpp — SEUL fichier qui compile les gros tableaux binaires
//  (polices + icones pets). Voir EmbeddedData.h pour le pourquoi.
//  Ne rien y ajouter d'autre : chaque modif ici le fait recompiler.
// =====================================================================
#include "EmbeddedData.h"

#include "Font/GoogleSans.h"       // GoogleSans_compressed_data / _size
#include "Font/Iconcpp2.h"         // font_awesome_data / font_awesome_size (FA 5)
#include "Font/autofont_data.h"    // FontAwesome6_compressed_data_base85 (FA 6)
#include "PetIcons.h"              // peticon_* + PetIconRaw (genere par gen_pet_icons.py)

const void* Emb_GoogleSansData()     { return GoogleSans_compressed_data; }
int         Emb_GoogleSansSize()     { return (int)GoogleSans_compressed_size; }
const void* Emb_FontAwesome5Data()   { return font_awesome_data; }
int         Emb_FontAwesome5Size()   { return (int)font_awesome_size; }
const char* Emb_FontAwesome6Base85() { return FontAwesome6_compressed_data_base85; }

bool Emb_PetIconRaw(const char* folder, const char* id, const unsigned char** d, int* len) {
    if (!folder || !id || !d || !len) return false;
    return PetIconRaw(folder, id, d, len);
}
