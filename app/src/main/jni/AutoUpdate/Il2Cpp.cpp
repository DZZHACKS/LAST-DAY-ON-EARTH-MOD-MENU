#include <android/log.h>
#include <map>
#include <jni.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>  // strcmp (AIDE / NDK : inclusion explicite)
#include "AutoUpdate/Il2Cpp.h"
#include "Includes/xdl/xdl.h"

// ─────────────────────────────────────────────────────────────────────
//  ANTI-FUITE : journalisation neutralisee.
//  Ces logs dumpaient dans logcat CHAQUE namespace, classe, methode et
//  son ADRESSE resolue — lisible par toute app disposant de READ_LOGS
//  ou via adb, et suffisant pour reconstruire la carte du menu.
//  La macro ci-dessous n'evalue PAS ses arguments : les chaines de
//  format ne sont donc plus emises dans .rodata (verifie sur le .so).
//  (Aucun argument n'avait d'effet de bord : neutralisation sure.)
// ─────────────────────────────────────────────────────────────────────
#undef  __android_log_print
#define __android_log_print(...) ((void)0)

#define g_LogTag "AnekoCheat"

typedef unsigned short UTF16;
typedef wchar_t UTF32;
typedef char UTF8;


namespace {
	const void *(*il2cpp_assembly_get_image)(const void *assembly);
	void *(*il2cpp_domain_get)();
	void **(*il2cpp_domain_get_assemblies)(const void *domain, size_t *size);
	const char *(*il2cpp_image_get_name)(void *image);
    void *(*il2cpp_class_from_name)(const void *image, const char *namespaze, const char *name);
    void *(*il2cpp_class_get_field_from_name)(void *klass, const char *name);
    void *(*il2cpp_class_get_method_from_name)(void *klass, const char *name, int argsCount);
    size_t (*il2cpp_field_get_offset)(void *field);
    void (*il2cpp_field_static_get_value)(void *field, void *value);
    void (*il2cpp_field_static_set_value)(void *field, void *value);
    void *(*il2cpp_array_new)(void *elementTypeInfo, size_t length);
    uint16_t *(*il2cpp_string_chars)(void *str);
    Il2CppString *(*il2cpp_string_new)(const char *str);
    Il2CppString *(*il2cpp_string_new_utf16)(const wchar_t *str, int32_t length);
    char *(*il2cpp_type_get_name)(void *type);
    void* (*il2cpp_method_get_param)(void *method, uint32_t index);
    void* (*il2cpp_class_get_methods)(void *klass, void* *iter);
    const char* (*il2cpp_method_get_name)(void *method);
    void *(*il2cpp_object_new)(void *klass);
    void *(*il2cpp_runtime_invoke)(void *method, void *obj, void **params, void **exc);
    void *(*il2cpp_object_get_class)(void *obj);
    const char *(*il2cpp_class_get_name)(void *klass);
    uint32_t (*il2cpp_gchandle_new)(void *obj, bool pinned);
    void (*il2cpp_gchandle_free)(uint32_t handle);
}

// Dernier nom de classe d'exception capture par Il2CppInvokeSafeRet (diagnostic).
char g_LastInvokeExc[128] = "";

int is_surrogate(UTF16 uc) {
    return (uc - 0xd800u) < 2048u;
}

int is_high_surrogate(UTF16 uc) {
    return (uc & 0xfffffc00) == 0xd800;
}

int is_low_surrogate(UTF16 uc) {
    return (uc & 0xfffffc00) == 0xdc00;
}

UTF32 surrogate_to_utf32(UTF16 high, UTF16 low) {
    return (high << 10) + low - 0x35fdc00;
}

const char* utf16_to_utf8(const UTF16* source, size_t len) {
    std::u16string s(source, source + len);
    std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> convert;
    return convert.to_bytes(s).c_str();
}

const wchar_t* utf16_to_utf32(const UTF16* source, size_t len) {
	auto output = new UTF32[len + 1];

    for (int i = 0; i < len; i++) {
        const UTF16 uc = source[i];
        if (!is_surrogate(uc)) {
            output[i] = uc;
        }
        else {
            if (is_high_surrogate(uc) && is_low_surrogate(source[i]))
                output[i] = surrogate_to_utf32(uc, source[i]);
            else
                output[i] = L'?';
        }
    }

    output[len] = L'\0';
    return output;
}
// =========================================================================== //
const char* Il2CppString::CString() {
    return utf16_to_utf8(&this->start_char, this->length);
}

const wchar_t* Il2CppString::WCString() {
    return utf16_to_utf32(&this->start_char, this->length);
}

Il2CppString *Il2CppString::Create(const char *s) {
    return il2cpp_string_new(s);
}

Il2CppString *Il2CppString::Create(const wchar_t *s, int len) {
    return il2cpp_string_new_utf16(s, len);
}

void *Il2CppGetImageByName(const char *image) {
	size_t size;
	void **assemblies = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &size);
	for(int i = 0; i < size; ++i) {
		void *img = (void *)il2cpp_assembly_get_image(assemblies[i]);
		const char *img_name = il2cpp_image_get_name(img);
		if (strcmp(img_name, image) == 0) {
			return img;
		}
	}
	return 0;
}

// Cherche dans QUELLE image (DLL) se trouve une classe, sans la connaitre a
// l'avance. Retourne le nom d'image (stable) ou nullptr. Permet de ne plus
// jamais coder en dur le nom de la DLL.
// Resout un MethodInfo par nom sur la classe REELLE de l'objet (runtime klass).
// Marche pour les methodes virtuelles de classes generiques (ex Building<T>.get_X)
// que l'on ne peut pas resoudre par (image, ns, classe).
void *Il2CppGetMethodFromObject(void *obj, const char *name, int argsCount) {
	if (!obj) return nullptr;
	void *klass = *(void **)obj;          // header objet il2cpp : klass @ 0
	if (!klass) return nullptr;
	return il2cpp_class_get_method_from_name(klass, name, argsCount);
}

// Appelle un getter int sans argument (ex get_X/get_Y) sur l'objet.
int Il2CppCallIntGetter(void *obj, const char *name) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 0);
	if (!mi) return 0;
	void *fn = *(void **)mi;              // MethodInfo.methodPointer @ 0
	if (!fn) return 0;
	return ((int (*)(void *, void *))fn)(obj, mi);
}

// Appelle une methode void(arg) a 1 argument pointeur (ex Grade(IEntity player)).
// Resolue sur la classe REELLE -> no-op si la methode n'existe pas (pas de crash).
void Il2CppCallVoidObjArg(void *obj, const char *name, void *arg) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 1);
	if (!mi) return;
	void *fn = *(void **)mi;
	if (!fn) return;
	((void (*)(void *, void *, void *))fn)(obj, arg, mi);
}

// Appelle un getter sans argument qui renvoie un pointeur (ex get_Name -> string).
void *Il2CppCallPtrGetter(void *obj, const char *name) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 0);
	if (!mi) return nullptr;
	void *fn = *(void **)mi;
	if (!fn) return nullptr;
	return ((void *(*)(void *, void *))fn)(obj, mi);
}

// Appelle une methode void(int) a 1 argument entier (ex SetRank(int)).
void Il2CppCallVoidIntArg(void *obj, const char *name, int arg) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 1);
	if (!mi) return;
	void *fn = *(void **)mi;
	if (!fn) return;
	((void (*)(void *, int, void *))fn)(obj, arg, mi);
}

// Appelle une methode void(double) a 1 argument double (ex IResource.SetAmount).
void Il2CppCallVoidDoubleArg(void *obj, const char *name, double arg) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 1);
	if (!mi) return;
	void *fn = *(void **)mi;
	if (!fn) return;
	((void (*)(void *, double, void *))fn)(obj, arg, mi);
}

// Appels ANTI-CRASH : il2cpp_runtime_invoke capture les exceptions managees
// (NullReference, ArgumentException, rejet serveur...) au lieu de tuer le
// process. Retourne false si la methode a leve une exception.
bool Il2CppInvokeSafeObjArg(void *obj, const char *name, void *arg) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 1);
	if (!mi) return false;
	if (!il2cpp_runtime_invoke) {                    // secours : appel direct
		void *fn = *(void **)mi; if (!fn) return false;
		((void (*)(void *, void *, void *))fn)(obj, arg, mi);
		return true;
	}
	void *params[1] = { arg };
	void *exc = nullptr;
	il2cpp_runtime_invoke(mi, obj, params, &exc);
	if (exc) __android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafe %s: exception managee", name);
	return exc == nullptr;
}
bool Il2CppInvokeSafe0(void *obj, const char *name) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 0);
	if (!mi) return false;
	if (!il2cpp_runtime_invoke) {
		void *fn = *(void **)mi; if (!fn) return false;
		((void (*)(void *, void *))fn)(obj, mi);
		return true;
	}
	void *exc = nullptr;
	il2cpp_runtime_invoke(mi, obj, nullptr, &exc);
	if (exc) __android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafe0 %s: exception managee", name);
	return exc == nullptr;
}

// Lit un double 0-arg en ANTI-CRASH (via runtime_invoke : exceptions capturees).
// Retourne true si l'appel a reussi (valeur dans *out). Sur une methode qui
// planterait (ex: drone pas construit), l'exception est capturee -> false, pas de crash.
bool Il2CppInvokeSafeDoubleRet(void *obj, const char *name, double *out) {
	if (out) *out = 0.0;
	void *mi = Il2CppGetMethodFromObject(obj, name, 0);
	if (!mi) return false;
	if (!il2cpp_runtime_invoke) {                    // secours : appel direct
		void *fn = *(void **)mi; if (!fn) return false;
		double v = ((double (*)(void *, void *))fn)(obj, mi);
		if (out) *out = v;
		return true;
	}
	void *exc = nullptr;
	void *boxed = il2cpp_runtime_invoke(mi, obj, nullptr, &exc);
	if (exc) { __android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafeDouble %s: exception managee", name); return false; }
	if (boxed && out) *out = *(double *)((char *)boxed + 0x10);   // valeur boxee apres l'entete objet
	return true;
}

bool Il2CppInvokeSafeIntArg(void *obj, const char *name, int arg) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 1);
	if (!mi) return false;
	if (!il2cpp_runtime_invoke) {
		void *fn = *(void **)mi; if (!fn) return false;
		((void (*)(void *, int, void *))fn)(obj, arg, mi);
		return true;
	}
	int v = arg;
	void *params[1] = { &v };                        // type valeur : pointeur vers la valeur
	void *exc = nullptr;
	il2cpp_runtime_invoke(mi, obj, params, &exc);
	if (exc) __android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafe %s: exception managee", name);
	return exc == nullptr;
}

double Il2CppCallDoubleGetter(void *obj, const char *name) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 0);
	if (!mi) return 0.0;
	void *fn = *(void **)mi;
	if (!fn) return 0.0;
	return ((double (*)(void *, void *))fn)(obj, mi);
}

float Il2CppCallFloatGetter(void *obj, const char *name) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 0);
	if (!mi) return 0.0f;
	void *fn = *(void **)mi;
	if (!fn) return 0.0f;
	return ((float (*)(void *, void *))fn)(obj, mi);
}

bool Il2CppInvokeSafeDoubleArg(void *obj, const char *name, double arg) {
	void *mi = Il2CppGetMethodFromObject(obj, name, 1);
	if (!mi) return false;
	if (!il2cpp_runtime_invoke) {
		void *fn = *(void **)mi; if (!fn) return false;
		((void (*)(void *, double, void *))fn)(obj, arg, mi);
		return true;
	}
	double v = arg;
	void *params[1] = { &v };                        // type valeur : pointeur vers la valeur
	void *exc = nullptr;
	il2cpp_runtime_invoke(mi, obj, params, &exc);
	if (exc) __android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafe %s: exception managee", name);
	return exc == nullptr;
}

// Invoke ANTI-CRASH generique a N arguments, retour POINTEUR (objet).
//   Resolu par la classe REELLE de obj (dispatch virtuel correct : override OK).
//   Convention params[] pour il2cpp_runtime_invoke :
//     - argument type REFERENCE  -> pointeur objet directement
//     - argument type VALEUR     -> POINTEUR vers la valeur (ex &Vector3, &float, &bool)
//   Retour : pour un type reference (ex CharacterModel) = le pointeur objet directement ;
//            pour un type valeur = objet boxe (valeur a +0x10). Sur exception -> nullptr,
//            *ok=false, et le jeu NE CRASHE PAS.
void *Il2CppInvokeSafeRet(void *obj, const char *name, int argc, void **params, bool *ok) {
	if (ok) *ok = false;
	if (!obj) return nullptr;
	void *mi = Il2CppGetMethodFromObject(obj, name, argc);
	if (!mi) return nullptr;
	if (!il2cpp_runtime_invoke) {                    // secours : pas de runtime_invoke -> abandon (pas de crash)
		return nullptr;
	}
	void *exc = nullptr;
	void *ret = il2cpp_runtime_invoke(mi, obj, params, &exc);
	if (exc) {
		const char *en = "Exception";
		if (il2cpp_object_get_class && il2cpp_class_get_name) {
			void *ek = il2cpp_object_get_class(exc);
			const char *n = ek ? il2cpp_class_get_name(ek) : nullptr;
			if (n) en = n;
		}
		snprintf(g_LastInvokeExc, sizeof(g_LastInvokeExc), "%s", en);
		__android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafeRet %s: exception managee (%s)", name, en);
		return nullptr;
	}
	if (ok) *ok = true;
	return ret;
}

void *Il2CppCallStaticPtrObjArg(const char *image, const char *namespaze, const char *clazz, const char *name, void *arg) {
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) return nullptr;
	void *mi = (void *)il2cpp_class_get_method_from_name(klass, name, 1);
	if (!mi) return nullptr;
	void *fn = *(void **)mi;
	if (!fn) return nullptr;
	return ((void *(*)(void *, void *))fn)(arg, mi);   // static : (arg, MethodInfo*)
}

// Appelle une methode STATIQUE void 0-arg (ex: SyncSynchronizer.MarkToSynchronize).
void Il2CppCallStaticVoid0(const char *image, const char *namespaze, const char *clazz, const char *name) {
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) return;
	void *mi = (void *)il2cpp_class_get_method_from_name(klass, name, 0);
	if (!mi) return;
	void *fn = *(void **)mi;
	if (!fn) return;
	((void (*)(void *))fn)(mi);   // static 0-arg : (MethodInfo*)
}

// Acces public controle aux fonctions IL2CPP resolues dans cette unite.
// Evite de referencer directement les symboles internes (namespace anonyme)
// depuis les en-tetes de trace inclus par main.cpp.
const char *Il2CppGetObjectClassName(void *object) {
    if (!object || !il2cpp_object_get_class || !il2cpp_class_get_name) return nullptr;
    void *klass = il2cpp_object_get_class(object);
    return klass ? il2cpp_class_get_name(klass) : nullptr;
}

const char *Il2CppFindImageOfClass(const char *namespaze, const char *clazz) {
	size_t size;
	void **assemblies = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &size);
	for (int i = 0; i < (int)size; ++i) {
		void *img = (void *)il2cpp_assembly_get_image(assemblies[i]);
		if (!img) continue;
		if (il2cpp_class_from_name(img, namespaze, clazz)) {
			return il2cpp_image_get_name(img);
		}
	}
	return nullptr;
}

void *Il2CppGetClassType(const char *image, const char *namespaze, const char *clazz) {
	static std::map<std::string, void *> cache;
	std::string s = image;
	s += namespaze;
	s += clazz;
	if (cache.count(s) > 0)
		return cache[s];
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return 0;
	}
	void *klass = il2cpp_class_from_name(img, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find class %s!", clazz);
		return 0;
	}
	cache[s] = klass;
	return klass;
}

void *Il2CppCreateClassInstance(const char *image, const char *namespaze, const char *clazz) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return 0;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find class %s!", clazz);
		return 0;
	}
	void *obj = il2cpp_object_new(klass);
	if (!obj) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't create object %s!", clazz);
		return 0;
	}
	return obj;
}

void* Il2CppCreateArray(const char *image, const char *namespaze, const char *clazz, size_t length) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return 0;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find class %s!", clazz);
		return 0;
	}
	return il2cpp_array_new(klass, length);
}

void Il2CppGetStaticFieldValue(const char *image, const char *namespaze, const char *clazz, const char *name, void *output) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s!",name);
		return;
	}
    void *field = il2cpp_class_get_field_from_name(klass, name);
	if (!field) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s in class %s!", name, clazz);
		return;
	}
	il2cpp_field_static_get_value(field, output);
}

void Il2CppSetStaticFieldValue(const char *image, const char *namespaze, const char *clazz, const char *name, void* value) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s!", name);
		return;
	}
	void *field = il2cpp_class_get_field_from_name(klass, name);
	if (!field) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s in class %s!", name, clazz);
		return;
	}
	il2cpp_field_static_set_value(field, value);
}

void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz, const char *name, int argsCount) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return 0;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find method %s!", name);
		return 0;
	}
	void **method = (void**)il2cpp_class_get_method_from_name(klass, name, argsCount);
	if (!method) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find method %s in class %s!", name, clazz);
		return 0;
	}
	__android_log_print(ANDROID_LOG_DEBUG, g_LogTag, "%s - [%s] %s::%s: %p", image, namespaze, clazz, name, *method);
	return *method;
}

void *Il2CppGetMethodOffset(const char *image, const char *namespaze, const char *clazz, const char *name, char** args, int argsCount) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return 0;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find class %s for method %s!", clazz, name);
		return 0;
	}
	void *iter = 0;
	int score = 0;
	void **method = (void**) il2cpp_class_get_methods(klass, &iter);
	
	while(method) {
		const char *fname = il2cpp_method_get_name(method);
		if (strcmp(fname, name) == 0) {
			for (int i = 0; i < argsCount; i++) {
				void *arg = il2cpp_method_get_param(method, i);
				if (arg) {
					const char *tname = il2cpp_type_get_name(arg);
					if (strcmp(tname, args[i]) == 0) {
						score++;
					} else {
						__android_log_print(ANDROID_LOG_INFO, g_LogTag, "Argument at index %d didn't matched requested argument!\n\tRequested: %s\n\tActual: %s\nnSkipping function...", i, args[i], tname);
						score = 0;
						goto skip;
					}
				}
			}
		}
		skip:
		if (score == argsCount) {
			__android_log_print(ANDROID_LOG_DEBUG, g_LogTag, "%s - [%s] %s::%s: %p", image, namespaze, clazz, name, *method);
			return *method;
		}
		method = (void **) il2cpp_class_get_methods(klass, &iter);
	}
	__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Cannot find function %s in class %s!", name, clazz);
	return 0;
}

// Comme Il2CppGetMethodOffset(args-typed) mais renvoie le MethodInfo* (pas *method) :
// permet un runtime_invoke anti-crash sur la BONNE surcharge quand l'argc ne suffit pas
// a lever l'ambiguite (ex GameEventsManager.TriggerEvent(string) vs (IGameEventData)).
void *Il2CppGetMethodTyped(const char *image, const char *namespaze, const char *clazz, const char *name, char** args, int argsCount) {
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) return nullptr;
	void *iter = 0;
	void **method = (void**) il2cpp_class_get_methods(klass, &iter);
	while (method) {
		if (strcmp(il2cpp_method_get_name(method), name) == 0) {
			bool match = true;
			for (int i = 0; i < argsCount; i++) {
				void *arg = il2cpp_method_get_param(method, i);
				const char *tname = arg ? il2cpp_type_get_name(arg) : "";
				if (!arg || strcmp(tname, args[i]) != 0) { match = false; break; }
			}
			if (match) return method;
		}
		method = (void**) il2cpp_class_get_methods(klass, &iter);
	}
	return nullptr;
}

// runtime_invoke ANTI-CRASH avec un MethodInfo DEJA resolu (retour pointeur objet).
void *Il2CppInvokeSafeMi(void *obj, void *mi, void **params, bool *ok) {
	if (ok) *ok = false;
	if (!mi || !il2cpp_runtime_invoke) return nullptr;
	void *exc = nullptr;
	void *ret = il2cpp_runtime_invoke(mi, obj, params, &exc);
	if (exc) {
		const char *en = "Exception";
		if (il2cpp_object_get_class && il2cpp_class_get_name) {
			void *ek = il2cpp_object_get_class(exc);
			const char *n = ek ? il2cpp_class_get_name(ek) : nullptr;
			if (n) en = n;
		}
		snprintf(g_LastInvokeExc, sizeof(g_LastInvokeExc), "%s", en);
		__android_log_print(ANDROID_LOG_WARN, g_LogTag, "InvokeSafeMi: exception managee (%s)", en);
		return nullptr;
	}
	if (ok) *ok = true;
	return ret;
}

size_t Il2CppGetFieldOffset(const char *image, const char *namespaze, const char *clazz, const char *name) {
	void *img = Il2CppGetImageByName(image);
	if (!img) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
		return -1;
	}
	void *klass = Il2CppGetClassType(image, namespaze, clazz);
	if (!klass) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s!", name);
		return -1;
	}
	void *field = il2cpp_class_get_field_from_name(klass, name);
	if (!field) {
		__android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s in class %s!", clazz, name);
		return -1;
	}
	auto result = il2cpp_field_get_offset(field);
	__android_log_print(ANDROID_LOG_DEBUG, g_LogTag, "%s - [%s] %s::%s: %p", image, namespaze, clazz, name, (void *) result);
	return result;
}

// Offset d'un champ resolu via la CLASSE REELLE de l'objet (klass @ *(void**)obj).
// Marche meme pour les classes GENERIQUES (Resource<T>) ou le dump montre 0x0.
// Retourne (size_t)-1 si introuvable.
size_t Il2CppGetFieldOffsetFromObject(void *obj, const char *name) {
    if (!obj) return (size_t)-1;
    void *klass = *(void **)obj;                 // header il2cpp : klass @ 0
    if (!klass) return (size_t)-1;
    void *field = il2cpp_class_get_field_from_name(klass, name);
    if (!field) return (size_t)-1;
    return il2cpp_field_get_offset(field);
}

size_t Il2CppGetStaticFieldOffset(const char *image, const char *namespaze, const char *clazz, const char *name){
    void *img = Il2CppGetImageByName(image);
    if(!img) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find image %s!", image);
        return -1;
    }
    void *klass = Il2CppGetClassType(image, namespaze, clazz);
    if(!klass) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s!", name);
        return -1;
    }

    FieldInfo *field = (FieldInfo*)il2cpp_class_get_field_from_name(klass, name);
    if(!field) {
        __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "Can't find field %s in class %s!", clazz, name);
        return -1;
    }
    return (unsigned long)((uint64_t)field->parent->static_fields + field->offset);
}

uint32_t Il2CppGcHandleNew(void *obj, bool pinned) {
	if (!obj || !il2cpp_gchandle_new) return 0;
	return il2cpp_gchandle_new(obj, pinned);
}

void Il2CppGcHandleFree(uint32_t handle) {
	if (handle && il2cpp_gchandle_free) il2cpp_gchandle_free(handle);
}

bool Il2CppIsAssembliesLoaded() {
	size_t size;
	void **assemblies = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &size);
	return size != 0 && assemblies != 0;
}

void Il2CppAttach(const char *name) {
	void *handle = xdl_open(name, 0);
	while (!handle) {
		handle = xdl_open(name, 0);
		sleep(1);
	}
	il2cpp_assembly_get_image = (const void *(*)(const void *)) xdl_sym(handle, "il2cpp_assembly_get_image",0);
    il2cpp_domain_get = (void *(*)()) xdl_sym(handle, "il2cpp_domain_get",0);
    il2cpp_domain_get_assemblies = (void **(*)(const void* , size_t*)) xdl_sym(handle, "il2cpp_domain_get_assemblies",0);
    il2cpp_image_get_name = (const char *(*)(void *)) xdl_sym(handle, "il2cpp_image_get_name",0);
    il2cpp_class_from_name = (void* (*)(const void*, const char*, const char *)) xdl_sym(handle, "il2cpp_class_from_name",0);
    il2cpp_class_get_field_from_name = (void* (*)(void*, const char *)) xdl_sym(handle, "il2cpp_class_get_field_from_name",0);
    il2cpp_class_get_method_from_name = (void* (*)(void *, const char*, int)) xdl_sym(handle, "il2cpp_class_get_method_from_name",0);
    il2cpp_field_get_offset = (size_t (*)(void *)) xdl_sym(handle, "il2cpp_field_get_offset",0);
    il2cpp_field_static_get_value = (void (*)(void*, void *)) xdl_sym(handle, "il2cpp_field_static_get_value",0);
    il2cpp_field_static_set_value = (void (*)(void*, void *)) xdl_sym(handle, "il2cpp_field_static_set_value",0);
    il2cpp_array_new = (void *(*)(void*, size_t)) xdl_sym(handle, "il2cpp_array_new",0);
    il2cpp_string_chars = (uint16_t *(*)(void*)) xdl_sym(handle, "il2cpp_string_chars",0);
    il2cpp_string_new = (Il2CppString *(*)(const char *)) xdl_sym(handle, "il2cpp_string_new",0);
    il2cpp_string_new_utf16 = (Il2CppString *(*)(const wchar_t *, int32_t)) xdl_sym(handle, "il2cpp_string_new",0);
    il2cpp_type_get_name = (char *(*)(void *)) xdl_sym(handle, "il2cpp_type_get_name",0);
    il2cpp_method_get_param = (void *(*)(void *, uint32_t)) xdl_sym(handle, "il2cpp_method_get_param",0);
    il2cpp_class_get_methods = (void *(*)(void *, void **)) xdl_sym(handle, "il2cpp_class_get_methods",0);
    il2cpp_method_get_name = (const char *(*)(void *)) xdl_sym(handle, "il2cpp_method_get_name",0);
    il2cpp_object_new = (void *(*)(void *)) xdl_sym(handle, "il2cpp_object_new",0);
    il2cpp_runtime_invoke = (void *(*)(void*,void*,void**,void**)) xdl_sym(handle, "il2cpp_runtime_invoke",0);
    il2cpp_object_get_class = (void *(*)(void*)) xdl_sym(handle, "il2cpp_object_get_class",0);
    il2cpp_class_get_name = (const char *(*)(void*)) xdl_sym(handle, "il2cpp_class_get_name",0);
    il2cpp_gchandle_new = (uint32_t (*)(void*, bool)) xdl_sym(handle, "il2cpp_gchandle_new",0);
    il2cpp_gchandle_free = (void (*)(uint32_t)) xdl_sym(handle, "il2cpp_gchandle_free",0);
    xdl_close(handle);
}
