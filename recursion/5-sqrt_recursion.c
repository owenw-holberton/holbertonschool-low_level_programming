#include "main.h"

/**
 * find_sqrt - searches for the square root of a number
 * @n: the number
 * @i: the candidate root to try
 *
 * Return: the natural square root of n, or -1 if there is none
 */
int find_sqrt(int n, int i)
{
	if (i > 0 && i > n / i)
		return (-1);
	if (i * i == n)
		return (i);
	return (find_sqrt(n, i + 1));
}

/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: the number
 *
 * Return: the natural square root of n, or -1 if there is none
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);
	return (find_sqrt(n, 0));
}
