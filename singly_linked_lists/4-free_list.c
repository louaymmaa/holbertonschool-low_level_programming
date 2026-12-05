#include <stdlib.h>
#include "lists.h"

/**
 * free_list - Frees all nodes of a linked list.
 * @head: Pointer to the first node.
 */
void free_list(list_t *head)
{
	list_t *next;

	while (head != NULL)
	{
		next = head->next;
		free(head->str);
		free(head);
		head = next;
	}
}
