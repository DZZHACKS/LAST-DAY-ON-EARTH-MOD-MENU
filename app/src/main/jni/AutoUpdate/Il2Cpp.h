#pragma once

//
// Created by aimar on 12/28/2019.
//
#pragma once

#include <stdio.h>
#include <string>
#include <inttypes.h>
#include <codecvt>
#include <locale>
#include <dlfcn.h>

#ifndef IL2CPP_H
#define IL2CPP_H

// ================================================================================================================================ //
typedef void(*Il2CppMethodPointer)();

struct MethodInfo;

struct VirtualInvokeData
{
    Il2CppMethodPointer methodPtr;
    const MethodInfo* method;
};

struct Il2CppType
{
    void* data;
    unsigned int bits;
};

struct Il2CppClass;

struct Il2CppObject
{
    Il2CppClass *klass;
    void *monitor;
};

union Il2CppRGCTXData
{
    void* rgctxDataDummy;
    const MethodInfo* method;
    const Il2CppType* type;
    Il2CppClass* klass;
};

struct Il2CppClass_1
{
    void* image;
    void* gc_desc;
    const char* name;
    const char* namespaze;
    Il2CppType* byval_arg;
    Il2CppType* this_arg;
    Il2CppClass* element_class;
    Il2CppClass* castClass;
    Il2CppClass* declaringType;
    Il2CppClass* parent;
    void *generic_class;
    void* typeDefinition;
    void* interopData;
    void* fields;
    void* events;
    void* properties;
    void* methods;
    Il2CppClass** nestedTypes;
    Il2CppClass** implementedInterfaces;
    void* interfaceOffsets;
};

struct Il2CppClass_2
{
    Il2CppClass** typeHierarchy;
    uint32_t cctor_started;
    uint32_t cctor_finished;
    uint64_t cctor_thread;
    int32_t genericContainerIndex;
    int32_t customAttributeIndex;
    uint32_t instance_size;
    uint32_t actualSize;
    uint32_t element_size;
    int32_t native_size;
    uint32_t static_fields_size;
    uint32_t thread_static_fields_size;
    int32_t thread_static_fields_offset;
    uint32_t flags;
    uint32_t token;
    uint16_t method_count;
    uint16_t property_count;
    uint16_t field_count;
    uint16_t event_count;
    uint16_t nested_type_count;
    uint16_t vtable_count;
    uint16_t interfaces_count;
    uint16_t interface_offsets_count;
    uint8_t typeHierarchyDepth;
    uint8_t genericRecursionDepth;
    uint8_t rank;
    uint8_t minimumAlignment;
    uint8_t packingSize;
    uint8_t bitflags1;
    uint8_t bitflags2;
};

struct Il2CppClass
{
    Il2CppClass_1 _1;
    void* static_fields;
    Il2CppRGCTXData* rgctx_data;
    Il2CppClass_2 _2;
    VirtualInvokeData vtable[255];
};

typedef int32_t il2cpp_array_size_t;
typedef int32_t il2cpp_array_lower_bound_t;
struct Il2CppArrayBounds
{
    il2cpp_array_size_t length;
    il2cpp_array_lower_bound_t lower_bound;
};

struct MethodInfo
{
    Il2CppMethodPointer methodPointer;
    void* invoker_method;
    const char* name;
    Il2CppClass *declaring_type;
    const Il2CppType *return_type;
    const void* parameters;
    union
    {
        const Il2CppRGCTXData* rgctx_data;
        const void* methodDefinition;
    };
    union
    {
        const void* genericMethod;
        const void* genericContainer;
    };
    int32_t customAttributeIndex;
    uint32_t token;
    uint16_t flags;
    uint16_t iflags;
    uint16_t slot;
    uint8_t parameters_count;
    uint8_t bitflags;
};

struct FieldInfo
{
public:
    const char* name;
    const Il2CppType* type;
    Il2CppClass *parent;
    int32_t offset;
    uint32_t token;
};

template<typename T> struct Il2CppArray {
    Il2CppClass *klass;
    void *monitor;
    void *bounds;
    int max_length;
    T m_Items[65535];

    int getLength() {
        return max_length;
    }

    T *getPointer() {
        return (T *)m_Items;
    }

    T &operator[](int i) {
        return m_Items[i];
    }

    T &operator[](int i) const {
        return m_Items[i];
    }
};

template<typename T>
using Array = Il2CppArray<T>;

struct Il2CppString {
    Il2CppClass *klass;
    void *monitor;
    int32_t length;
    uint16_t start_char;

    const char *CString();

    const wchar_t *WCString();

    static Il2CppString *Create(const char *s);
    static Il2CppString *Create(const wchar_t *s, int len);

    int getLength() {
        return length;
    }
};

typedef Il2CppString String;

template<typename T> struct Il2CppList {
    Il2CppClass *klass;
    void *unk1;
    Il2CppArray<T> *items;
    int size;
    int version;

    T *getItems() {
        return items->getPointer();
    }

    int getSize() {
        return size;
    }

    int getVersion() {
        return version;
    }

    T &operator[](int i) {
        return items->m_Items[i];
    }

    T &operator[](int i) const {
        return items->m_Items[i];
    }
};

template<typename T>
using List = Il2CppList<T>;

template<typename K, typename V> struct Il2CppDictionary {
    Il2CppClass *klass;
    void *unk1;
    Il2CppArray<int **> *table;
    Il2CppArray<void **> *linkSlots;
    Il2CppArray<K> *keys;
    Il2CppArray<V> *values;
    int touchedSlots;
    int emptySlot;
    int size;

    K *getKeys() {
        return keys->getPointer();
    }

    V *getValues() {
        return values->getPointer();
    }

    int getNumKeys() {
        return keys->getLength();
    }

    int getNumValues() {
        return values->getLength();
    }

    int getSize() {
        return size;
    }
};

template<typename K, typename V>
using Dictionary = Il2CppDictionary<K, V>;

void Il2CppAttach(const char *name="libil2cpp.so");
void *Il2CppGetImageByName(const char *image);
void *Il2CppGetClassType(const char *image, const char *namespaze, const char *clazz);
// Lit le nom de la classe reelle via les pointeurs IL2CPP resolus a l'attache.
// nullptr si l'API est indisponible : pas d'acces direct aux layouts internes.
const char *Il2CppGetObjectClassName(void *object);
void *Il2CppCreateClassInstance(const char *image, const char *namespaze, const char *clazz);
void* Il2CppCreateArray(const char *image, const char *namespaze, const char *clazz, size_t length);

void Il2CppGetStaticFieldValue(const char *image, const char *namespaze, const char *clazz, const char *name, void *output);
void Il2CppSetStaticFieldValue(const char *image, const char *namespaze, const char *clazz, const char *name, void* value);

void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz, const char *name, int argsCount = 0);
void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz, const char *name, char** args, int argsCount);
// MethodInfo* d'une surcharge precise (par types d'args) + invoke anti-crash avec.
void *Il2CppGetMethodTyped(const char *image, const char *namespaze, const char *clazz, const char *name, char** args, int argsCount);
void *Il2CppInvokeSafeMi(void *obj, void *mi, void **params, bool *ok);

size_t Il2CppGetFieldOffset(const char *image, const char *namespaze, const char *clazz, const char *name);
size_t Il2CppGetStaticFieldOffset(const char *image, const char *namespaze, const char *clazz, const char *name);

// Decouvre dans quelle DLL est une classe (toutes images). nullptr si introuvable.
const char *Il2CppFindImageOfClass(const char *namespaze, const char *clazz);

// Resout/appelle une methode par la classe REELLE de l'objet (methodes virtuelles).
void *Il2CppGetMethodFromObject(void *obj, const char *name, int argsCount);
int   Il2CppCallIntGetter(void *obj, const char *name);
void  Il2CppCallVoidObjArg(void *obj, const char *name, void *arg);
void *Il2CppCallPtrGetter(void *obj, const char *name);
void  Il2CppCallVoidIntArg(void *obj, const char *name, int arg);
void  Il2CppCallVoidDoubleArg(void *obj, const char *name, double arg);

// Appelle une methode STATIQUE (image,ns,classe,nom) a 1 argument objet, retour objet.
// Convention il2cpp statique : fn(arg, MethodInfo*).  Retourne nullptr si introuvable.
void *Il2CppCallStaticPtrObjArg(const char *image, const char *namespaze, const char *clazz, const char *name, void *arg);

// Appelle une methode STATIQUE void 0-arg (ex: SyncSynchronizer.MarkToSynchronize).
void  Il2CppCallStaticVoid0(const char *image, const char *namespaze, const char *clazz, const char *name);

// Appels ANTI-CRASH via il2cpp_runtime_invoke : les exceptions managees sont
// capturees (retour false) au lieu de faire crasher le jeu.
bool Il2CppInvokeSafeObjArg(void *obj, const char *name, void *arg);
bool Il2CppInvokeSafeIntArg(void *obj, const char *name, int arg);
bool Il2CppInvokeSafe0(void *obj, const char *name);   // methode 0-arg void (anti-crash)
bool Il2CppInvokeSafeDoubleArg(void *obj, const char *name, double arg);
bool Il2CppInvokeSafeDoubleRet(void *obj, const char *name, double *out); // lit un double 0-arg (anti-crash)
// Invoke generique N-args, retour pointeur objet (dispatch virtuel via classe reelle).
//   params[] : ref-type = pointeur objet ; value-type = pointeur vers la valeur.
//   Exceptions capturees -> nullptr + *ok=false (pas de crash). ok peut etre nullptr.
void *Il2CppInvokeSafeRet(void *obj, const char *name, int argc, void **params, bool *ok);
// Nom de classe de la DERNIERE exception managee capturee (diagnostic ; ex "NullReferenceException").
extern char g_LastInvokeExc[128];

// Offset d'un champ via la classe reelle de l'objet (generiques OK). -1 si absent.
size_t Il2CppGetFieldOffsetFromObject(void *obj, const char *name);

// Getter renvoyant un double (ex: IResource.GetAmount()), via la classe reelle.
double Il2CppCallDoubleGetter(void *obj, const char *name);
float  Il2CppCallFloatGetter(void *obj, const char *name);

// GC handle : garde un objet manage en vie entre deux frames (ex. une
// UnityWebRequest en cours que seul le natif reference). 0 = echec.
uint32_t Il2CppGcHandleNew(void *obj, bool pinned);
void     Il2CppGcHandleFree(uint32_t handle);

bool Il2CppIsAssembliesLoaded();
#endif

