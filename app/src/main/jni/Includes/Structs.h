
// Rect
class Rect {
public:
    float x;
    float y;
    float w;
    float h;

    Rect()
        : x(0), y(0), w(0), h(0) {
    }

    Rect(float x1, float y1, float w1, float h1)
        : x(x1), y(y1), w(w1), h(h1) {
    }

    Rect(const Rect& v)
        : x(v.x), y(v.y), w(v.w), h(v.h) {
    }

    ~Rect() {
    }
};

// Color
class Color {
public:
    float r, b, g, a;

    Color() {
        SetColor( 0 , 0 , 0 , 255 );
    }

    Color( float r , float g , float b ) {
        SetColor( r , g , b , 255 );
    }

    Color( float r, float g, float b, float a) {
        SetColor( r , g , b , a );
    }

    void SetColor( float r1 , float g1 , float b1 , float a1 = 255 ) {
        r = r1;
        g = g1;
        b = b1;
        a = a1;
    }

    static Color Black(float a = 255){ return Color(0, 0, 0, a); }
    static Color White(float a = 255){ return Color(255 , 255 , 255, a); }
    static Color Red(float a = 255){ return Color(255 , 0 , 0, a); }
    static Color Green(float a = 255){ return Color(0 , 255 , 0, a); }
    static Color Blue(float a = 255){ return Color(0 , 0 , 255, a); }
    static Color Yellow(float a = 255){ return Color(255 , 255 , 0, a); }
    static Color Cyan(float a = 255){ return Color(0 , 255 , 255, a); }
    static Color Magenta(float a = 255){ return Color(255 , 0 , 255, a); }
};


template <typename T>
struct monoArray
{
    void *klass;
    void *monitor;
    void *bounds;
    int max_length;
    void *vector[1];
    int getLength()
    {
        return max_length;
    }
    T getPointer()
    {
        return (T)vector;
    }
    T get(size_t index)
    {
        return (T)vector[index];
    }
};

template <typename T>
struct monoList
{
    void *unk0;
    void *unk1;
    monoArray<T> *items;
    int size;
    int version;

    T getItems()
    {
        return items->getPointer();
    }

    T get(size_t index)
    {
        return items->get(index);
    }

    int getSize()
    {
        return size;
    }

    int getVersion()
    {
        return version;
    }
};

template <typename K, typename V>
struct monoDictionary {
    void *unk0;
    void *unk1;
    monoArray<int **> *table;
    monoArray<void **> *linkSlots;
    monoArray<K> *keys;
    monoArray<V> *values;
    int touchedSlots;
    int emptySlot;
    int size;

    K getKeys(){
        return keys->getPointer();
    }

    V getValues(){
        return values->getPointer();
    }

    int getNumKeys(){
        return keys->getLength();
    }

    int getNumValues(){
        return values->getLength();
    }

    int getSize(){
        return size;
    }
};

