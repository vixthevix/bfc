#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>

/* Basically scala coursework :P
 * One question I have is, since its not an interpreter,
 * what do i write to?
 * I can maybe write printfs to a different c file and compile that.
 * This will make it tho so timers cant be made with the compiler, but ill 
 * tackle that later.
 */

const char* printfileStart = "#include<stdio.h>\nint main() {";
const char* printfileEnd = "return 0;}";

int bfCompile(char* code, FILE* printFile);

int main(int argc, char** argv) {
	printf("start\n");
	if (argc <= 1) {
		printf("Please enter a valid .bf file after bfc\n");
		return 1;
	}
	//check if the file exists
	FILE* file = fopen(argv[1], "r");
	if (file == NULL) {
		printf("File does not exist\n");
		return 1;
	}
	printf("open file\n");

	//lets also get the filename
	char* fileName = (char*) calloc(strlen(argv[1]), sizeof(char));
	for (int i = 0; argv[1][i] != '.'; i++) {
		fileName[i] = argv[1][i];
	}

	
	//stays open
	//read the contents of file into string
	fseek(file, 0, SEEK_END);
	long filesize = ftell(file);;
	fseek(file, 0, SEEK_SET);

	char* bfContents = (char*) calloc(filesize + 1, sizeof(char));
	fread(bfContents, sizeof(char), filesize, file);
	
	printf("get bfContents\n");

	//make a new file to store printf statements
	char* pfName = (char*) calloc(strlen(fileName) + sizeof(".c") + 1, sizeof(char));
	//strcpy(pfName, argv[1]);
	strcpy(pfName, fileName);

	char* gccComand = (char*) calloc(1000, sizeof(char));
	char* gccptr = gccComand;
	gccptr += sprintf(gccptr, "gcc %s.c -o %s", pfName, pfName);
	
	printf("get gcc and pfName\n");

	strcat(pfName, ".c");

	printf("pfName is %s and gcc is %s\n", pfName, gccComand);
	printf("bf contents are %s\n", bfContents);
	FILE* printFile = fopen(pfName, "w");
	if (printFile == NULL) printf("uh oh\n");
	
	int x = fwrite(printfileStart, sizeof(char), strlen(printfileStart), printFile);
	printf("printfileStart success, x = %i\n", x == strlen(printfileStart));
	if (!bfCompile(bfContents, printFile)) printf("jtable failed\n");
	fwrite(printfileEnd, sizeof(char), strlen(printfileEnd), printFile);
	printf("printfileEnd success\n");
	
	printf("compiled\n");

	free(pfName);
	free(bfContents);
	fclose(file);
	fclose(printFile);

	system(gccComand);
	return 0;
}

void writePrint(FILE* printFile, char c) {
	char* buffer = (char*) calloc(sizeof("printf(\"\%c\", 'c');")*2, sizeof(char));
	strcpy(buffer, "printf(\"\%c\", ' ");
	//special check for special characters
	if (c == '\n') {
		buffer[strlen(buffer) - 1] = '\\';
		strcat(buffer, "n");
	}
	else buffer[strlen(buffer) - 1] = c;
	strcat(buffer, "');");
	fwrite(buffer, sizeof(char), strlen(buffer), printFile);
	free(buffer);
}

//jumptable stuff
//since its just indexes, we loop through the pf code in a string, using a stack to keep track
//also allows for bf validation

typedef struct jpair {
	int key;
	int value;
	int pd;
} jpair;

typedef struct jmap {
	jpair** values;
	int count;
	int capacity;
} jmap;

jpair* jpairInit(int key, int value) {
	jpair* newpair = (jpair*) malloc(sizeof(jpair));
	newpair->key = key;
	newpair->value = value;
	newpair->pd = 0;
	
	return newpair;
}

jmap* jmapNewSize(const int oldSize) {
	const int newSize = oldSize << 1;
	jmap* newmap = (jmap*) malloc(sizeof(jmap));
	newmap->count = 0;
	newmap->capacity = newSize;
	newmap->values = (jpair**) calloc(newSize, sizeof(jpair*));
	return newmap;
}

jmap* jmapInit() {
	const int initSize = 8 >> 1;
	return jmapNewSize(initSize);
}

int jmapFree(jmap* map) {
	for (int i = 0; i < map->capacity; i++) {
		if (map->values[i]) free(map->values[i]);
	}
	free(map->values);
	free(map);
	return 1;
}

int jmapInsert(jmap** map, int key, int value);

jmap* jmapResize(jmap* oldmap) {
	printf("jmap resize happening\n");
	jmap* newmap = jmapNewSize(oldmap->capacity);
	newmap->count = 0;

	for (int i = 0; i < oldmap->capacity; i++) {
		jpair* curPair = oldmap->values[i];
		if (curPair) {
			jmapInsert(&newmap, curPair->key, curPair->value);

		}
	}
	jmapFree(oldmap);
	printf("newmap capacity is %i\n", newmap->capacity);
	return newmap;
}

int knuthHash(const int key, jmap* map)
{
    //uses golden ratio as irrational == pseudo random distribution of bits
    //we mask it to get the lower end of bits for convenience ig
    const unsigned goldenRatio = 2654435761u;
    return (key * goldenRatio) & (map->capacity - 1);
}

int jmapInsert(jmap** mapptr, int key, int value) {
	jmap* map = *mapptr;
	if (map->capacity == 0) return 0;
	const int load = map->count * 100 / map->capacity;
	if (load > 60){
		*mapptr = jmapResize(map);
		map = *mapptr;
	}
	jpair* newpair = jpairInit(key, value);
	int initpos = knuthHash(key, map) % map->capacity;
	//printf("hash success\n");
	int index;
	jpair* curpair;

	for (int i = 0; i < map->capacity; i++) {
		index = (initpos + i) % map->capacity;
		curpair = map->values[index];
		//printf("got index and curpair\n");

		if (curpair == NULL) {
			map->values[index] = newpair;
			map->count++;
			return 1;
		}

		if (key == curpair->key) {
			free(map->values[index]);
			map->values[index] = newpair;
			return 1;
		}
		
		if (newpair->pd > curpair->pd) {
			map->values[index] = newpair;
			newpair = curpair;
		}

		newpair->pd++;
	}

	free(newpair);
	return 0;
}

int jmapGet(jmap* map, int key) {
	int initpos = knuthHash(key, map) % map->capacity;
	int index;
	jpair* curpair;
	int curpd = 0;

	for (int i = 0; i < map->capacity; i++) {
		index = (initpos + i) % map->capacity;
		curpair = map->values[index];

		if (curpair == NULL || curpair->pd < curpd) return -1;

		if (key == curpair->key) return curpair->value;
		
		curpd++;
	}
	
	return -1;

}


//building jumptable
jmap* buildJumpTable(char* code) {
	//use a stack of ints (indexes) to keep track of matching key-value pairs
	//and to check for bfc validation
	
	int curSize = 16;
	int* stack = (int*) calloc(curSize, sizeof(int));
	int stackptr = 0;

	jmap* map = jmapInit();
	printf("strlen is %i\n", strlen(code));
	for (int i = 0; i < strlen(code); i++) {
		if (code[i] == '[') {
			//printf("jtable found [\n");
			stack[stackptr] = i;
			stackptr++;
			if (stackptr == curSize - 1) {
				curSize <<= 1;
				stack = (int*) realloc(stack, curSize * sizeof(int));
				printf("newsize of %i\n", curSize);
			}
		}
		else if (code[i] == ']') {
			//printf("jtable found ]\n");
			if (stackptr == 0) {
				printf("stackptr is 0 error\n");
				jmapFree(map);
				free(stack);
				return NULL;
			}
			stackptr--;
			jmapInsert(&map, stack[stackptr], i);
			//also add the reverse
			jmapInsert(&map, i, stack[stackptr]);
		}
		//printf("i is %i\n", i);
	}
	printf("stackptr is %i\n", stackptr);
	if (stackptr != 0) {
		jmapFree(map);
		free(stack);
		return NULL;
	}
	
	free(stack);
	return map;
}

void displayJTable(jmap* table) {
	for (int i = 0; i < table->capacity; i++) {
		jpair* cur = table->values[i];
		if (cur) printf("%i -> %i\n", cur->key, cur->value);
	}
}

int bfCompile(char* code, FILE* printFile) {
	//return 0;
	printf("begin compilation\n");
	fflush(stdout);
	//we initialise an array of the maximum integer size, a pointer, and thats it.
	const int memorySize = 30000;
	char memory[30000] = {0};
	int pointer = 0;

	//jumptable
	printf("building jtable\n");
	jmap* jtable = buildJumpTable(code);
	if (!jtable) {
		jmapFree(jtable);
		return 0;
	}
	printf("jtable built\n");
	//displayJTable(jtable);
	
	for (int i = 0; i < strlen(code) && i >= 0; i++) {
		switch (code[i]) {
			case '+':{
				memory[pointer]++;
				//printf("+\n");
				break;
				}
			case '-':{
				memory[pointer]--;
				//printf("-\n");
				break;
				 }
			case '>':{
				pointer++;
				//printf(">\n");
				break;
				 }
			case '<':{
				pointer--;
				//printf("-\n");
				break;
				 }
			case '.':{
				writePrint(printFile, memory[pointer]);
				//printf(".\n");
				break;
				 }
			//setup jumptable
			case '[':{
				if (memory[pointer] == 0) {
					int x = jmapGet(jtable, i);
					if (x != -1) i = x;
					//printf("[ jump happened\n");
				}
				break;
				 }
			case ']':{
				if (memory[pointer] != 0) {
					int x = jmapGet(jtable, i);
					if (x != -1) i = x;
					//printf("] jump happened, i is %i\n", i);
				}
				break;
				 }
		}
	}
	jmapFree(jtable);
	return 1;
}
