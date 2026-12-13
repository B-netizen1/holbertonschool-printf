#include <stdio.h> 
#include <stdarg.h>
#include <unistd.h>
#include "main.h"

int _printf(const char *format, ...){

	
	int count, position;
	va_list args;

	if (format == NULL){
                return (-1);
        }

	count = 0;
        position = 0;

	va_start(args, format);

	while (format[position] != '\0'){
	
		if (format[position] != '%'){
		write(1, &format[position], 1);
		position++;
		count++;
		continue;
		
		}	

		
		position++;
	
		if (format[position] == '\0'){
		
			va_end(args);
			return(-1);
		}	
		
		if (format[position] == 'c'){

			char character;
			character = (char)va_arg(args, int);
			write(1, &character, 1);
			count++;
		}
		else if (format[position] == 's'){
			
			char *string;
			int i;

			string = va_arg(args, char *);
			if (string == NULL){
				string  = "(null)";
			}

			i = 0;

			while(string[i] != '\0'){
		
				write(1, &string[i], 1);
				count++;
				i++;
			}


		}
		else if (format[position] == 'd' || format[position] == 'i')
		{
    		
			int number;
			number = va_arg(args, int);
			count += print_number(number);
		}			
		else if (format[position] == '%'){
			
			write(1, "%", 1);
			count++;
		}

		else{
			write(1, "%", 1);
    			write(1, &format[position], 1);
    			count += 2;
		}

	
	position++;
	
	
	}

	va_end(args);
	return (count);

}
