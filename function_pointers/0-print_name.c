#include "function_pointers.h"
#include <stddef.h>

/**
 * print_name - calls a function to print a name
 * @name: name string to pass to the callback
 * @f: pointer to function accepting a char pointer and returning void
 *
 * Return: Nothing.
 */
void print_name(char *name, void (*f)(char *))
{
	if (name == NULL || f == NULL)
		return;

	f(name);
}
