#include "function_pointers.h"

/**
 * int_index - Searches for an integer using a comparison function.
 * @array: The array to search.
 * @size: The number of elements.
 * @cmp: Pointer to the comparison function.
 *
 * Return: Index of the first matching element, or -1 on failure.
 */
int int_index(int *array, int size, int (*cmp)(int))
{
	int i;

	if (array == NULL || cmp == NULL || size <= 0)
		return (-1);

	for (i = 0; i < size; i++)
	{
		if (cmp(array[i]) != 0)
			return (i);
	}

	return (-1);
}
