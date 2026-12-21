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
