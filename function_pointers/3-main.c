#include "3-calc.h"

/**
 * main - performs a simple arithmetic operation from CLI arguments
 * @argc: argument count
 * @argv: argument vector
 *
 * Return: 0 on success, or 98, 99, or 100 on error
 */
int main(int argc, char *argv[])
{
	int a, b;
	int (*op_func)(int, int);

	if (argc != 4)
	{
		printf("Error\n");
		return (98);
	}

	op_func = get_op_func(argv[2]);
	if (op_func == NULL)
	{
		printf("Error\n");
		return (99);
	}

	a = atoi(argv[1]);
	b = atoi(argv[3]);

	if ((argv[2][0] == '/' || argv[2][0] == '%') && b == 0)
	{
		printf("Error\n");
		return (100);
	}

	printf("%d\n", op_func(a, b));
	return (0);
}
