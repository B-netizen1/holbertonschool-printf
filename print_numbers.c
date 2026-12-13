#include <unistd.h>
#include "main.h"

/**
 * print_unsigned - prints an unsigned number digit by digit
 * @num: the number to print
 *
 * Return: number of characters printed
 */
static int print_unsigned(unsigned int num)
{
	int count;
	char digit;

	count = 0;
	if (num / 10 != 0)
		count += print_unsigned(num / 10);
	digit = (num % 10) + '0';
	write(1, &digit, 1);
	return (count + 1);
}

/**
 * print_number - prints a signed integer
 * @number: the number to print
 *
 * Return: number of characters printed
 */
int print_number(int number)
{
	unsigned int num;

	if (number < 0)
	{
		write(1, "-", 1);
		num = (unsigned int)(-(number + 1)) + 1;
		return (1 + print_unsigned(num));
	}
	num = (unsigned int)number;
	return (print_unsigned(num));
}
