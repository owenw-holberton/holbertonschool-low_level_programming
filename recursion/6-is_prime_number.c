#include "main.h"

/**
 * check_divisor - searches for a divisor of a number
 * @n: the number, at least 2
 * @i: the divisor to try
 *
 * Return: 1 if no divisor is found, otherwise 0
 */
int check_divisor(int n, int i)
{
	if (i > n / i)
		return (1);
	if (n % i == 0)
		return (0);
	return (check_divisor(n, i + 1));
}

/**
 * is_prime_number - checks if a number is prime
 * @n: the number
 *
 * Return: 1 if n is prime, otherwise 0
 */
int is_prime_number(int n)
{
	if (n < 2)
		return (0);
	return (check_divisor(n, 2));
}
