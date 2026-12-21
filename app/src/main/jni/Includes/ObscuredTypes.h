union intfloat {
	int i;
	float f;
};

int GetObscuredIntValue(uint64_t location){
	int cryptoKey = *(int *)location;
	int obfuscatedValue = *(int *)(location + 0x8);
	
	return obfuscatedValue ^ cryptoKey;
}


int GetObscuredIntAB(uint64_t location){
	int cryptoKey = *(int *)location;
    int encryptedValue = *(int *)(location + 0x4);
 	int realValue = encryptedValue ^ cryptoKey;
    return (realValue + 1) * -1;
}

void SetObscuredIntAB(uint64_t location, int value){
int cryptoKey = *(int *)location;
 int encryptedValue = *(int *)(location + 0x4);
 *(int *)(location + 0x4) = (value + 1) * -1;
}

void SetObscuredIntValue(uint64_t location, int value){
	int cryptoKey = *(int *)location;
	
	*(int *)(location + 0x8) = value ^ cryptoKey;
}

float GetObscuredFloatValue(uint64_t location){
	int cryptoKey = *(int *)location;
	int obfuscatedValue = *(int *)(location + 0x8);
	
	intfloat IF;
	IF.i = obfuscatedValue ^ cryptoKey;
	
	return IF.f;
}

void SetObscuredFloatValue(uint64_t location, float value){
	int cryptoKey = *(int *)location;

	intfloat IF;
	IF.f = value;
	
	intfloat IF2;
	IF2.i = IF.i ^ cryptoKey;
	
	*(float *)(location + 0x8) = IF2.f;
}

