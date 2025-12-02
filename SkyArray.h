#pragma once

/*	Dynamic array for variable typed/sized elements.

	Example of iteration:
		char* p = skyarray_start_iterator(&array);
		char* s = NULL;
		while (s = skyarray_get_next(&array, &p)) {
			printf("%s\n", s);
		}
 */

#include <stddef.h> // size_t

typedef struct {
	void* start;
	void* last;
	size_t size;
} SkyArray;

SkyArray skyarray_create();
SkyArray skyarray_create_and_reserve(size_t size);
void skyarray_free(SkyArray* array);
void* skyarray_push(SkyArray* array, const void* element, size_t size);
void skyarray_pop(SkyArray* array);
void skyarray_remove(SkyArray* array, char* ptr);
void* skyarray_get_next(const SkyArray* array, char** itr);
char* skyarray_start_iterator(const SkyArray* array);
void skyarray_clear(SkyArray* array);