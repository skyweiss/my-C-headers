#include "SkyArray.h"
#include <string.h>
#include <stdio.h>

#if defined(_MSC_VER)
	#include <malloc.h>
	#define ALIGNED_ALLOC(size, alignment) _aligned_malloc(size, alignment)
	#define ALIGNED_FREE(ptr) _aligned_free(ptr)
#else
	#include <stdlib.h>
	#define ALIGNED_ALLOC(size, alignment) aligned_alloc(alignment, size)
	#define ALIGNED_FREE(ptr) free(ptr)
#endif

#define ALIGNED_SIZE(size, alignment) (((size) + (alignment) - 1) & ~((alignment) - 1))

void* aligned_calloc(size_t size, size_t alignment) {
	if (size == 0) {
		return NULL;
	}

	void* buf = ALIGNED_ALLOC(size, alignment);

	if (buf) {
		memset(buf, 0, size);
	}

	return buf;
}

#define SKYARRAY_INIT_SIZE 8192
#define SKYARRAY_CHUNK_SIZE 64

typedef struct {
	unsigned long long length;		// element size in bytes
	unsigned long long step_back;	// offset (from array start) of previous element
} Header;

SkyArray skyarray_create() {
	return skyarray_create_and_reserve(SKYARRAY_INIT_SIZE);
}

SkyArray skyarray_create_and_reserve(size_t size) {
	size_t aligned_size = ALIGNED_SIZE(size, SKYARRAY_CHUNK_SIZE);
	SkyArray array;
	array.start = aligned_calloc(aligned_size, SKYARRAY_CHUNK_SIZE);

	if (!array.start) {
		printf("Error initializing array!\n");
	}

	array.last = NULL;
	array.size = aligned_size;
	return array;
}

void skyarray_free(SkyArray* array) {
	ALIGNED_FREE(array->start);
}

void* skyarray_push(SkyArray* array, const void* element, size_t size) {
	if (!array->start) {
		return NULL;
	}

	Header my_header;
	my_header.length = ALIGNED_SIZE(size + sizeof(Header), SKYARRAY_CHUNK_SIZE);
	my_header.step_back = 0;
	char* ptr = (char*)array->start;

	if (!array->last) {
		memcpy(ptr, &my_header, sizeof(Header));
		memcpy(ptr + sizeof(Header), element, size);
		array->last = ptr;
		return ptr;
	}

	// Check if we have enough space after the last element
	Header last_header;
	memcpy(&last_header, array->last, sizeof(Header));
	size_t allotted_space = (char*)array->start + array->size - (char*)array->last - last_header.length;

	if (my_header.length > allotted_space) {
		// Double the array size and compact it
		size_t new_size = array->size;
		size_t required_size = array->size + my_header.length - allotted_space;

		while (new_size < required_size) {
			new_size *= 2;
		}

		size_t aligned_size = ALIGNED_SIZE(new_size, SKYARRAY_CHUNK_SIZE);
		char* new_array = aligned_calloc(aligned_size, SKYARRAY_CHUNK_SIZE);

		if (!new_array) {
			printf("Error resizing array - element NOT pushed!\n");
			return NULL;
		}

		ptr = new_array;
		unsigned long long step_back = 0;
		char* search = (char*)array->start;
		char* element;

		while (element = (char*)skyarray_get_next(array, &search)) {
			// Copy every element to the new buffer, updating step_back to the previous element
			Header header;
			memcpy(&header, element - sizeof(Header), sizeof(Header));
			header.step_back = step_back;
			memcpy(ptr, &header, sizeof(Header));
			memcpy(ptr + sizeof(Header), element, header.length - sizeof(Header));
			step_back = ptr - new_array;
			ptr += header.length;
		}

		my_header.step_back = step_back;
		skyarray_free(array);
		array->start = new_array;
		array->size = aligned_size;
	}
	else {
		ptr = (char*)array->last + last_header.length;
		my_header.step_back = (char*)array->last - (char*)array->start;
	}

	memcpy(ptr, &my_header, sizeof(Header));
	memcpy(ptr + sizeof(Header), element, size);
	array->last = ptr;
	return ptr + sizeof(Header);
}

void skyarray_pop(SkyArray* array) {
	if (!array->start) {
		return;
	}

	if (!array->last) {
		Header header;
		memcpy(&header, array->start, sizeof(Header));
		memset(array->start, 0, header.length);
		return;
	}

	Header header;
	memcpy(&header, array->last, sizeof(Header));
	memset(array->last, 0, header.length);

	if (header.step_back) {
		array->last = (char*)array->start + header.step_back;
	}
	else {
		array->last = NULL;
	}
}

void skyarray_remove(SkyArray* array, char* ptr) {
	if (!array->start || !ptr) {
		return;
	}

	ptr -= sizeof(Header);

	if (ptr == array->last) {
		skyarray_pop(array);
		return;
	}

	Header header;
	memcpy(&header, ptr, sizeof(Header));
	memset(ptr, 0, header.length);
	char* search = ptr;
	char* element = NULL;

	if (element = skyarray_get_next(array, &search)) {
		Header next_header;
		memcpy(&next_header, element - sizeof(Header), sizeof(Header));
		next_header.step_back = header.step_back;
		memcpy(element - sizeof(Header), &next_header, sizeof(Header));
	}
}

void* skyarray_get_next(const SkyArray* array, char** itr) {
	if (!array->start) {
		return NULL;
	}

	char* end = (char*)array->start + array->size;

	while (*itr < end) {
		Header next_header;
		memcpy(&next_header, *itr, sizeof(Header));

		if (next_header.length) {
			char* element = *itr + sizeof(Header);
			*itr += next_header.length;
			return element;
		}
		else {
			*itr += SKYARRAY_CHUNK_SIZE;
		}
	}

	return NULL;
}

char* skyarray_start_iterator(const SkyArray* array) {
	return array->start;
}

void skyarray_clear(SkyArray* array) {
	if (!array->start) {
		return;
	}

	memset(array->start, 0, array->size);
	array->last = NULL;
}