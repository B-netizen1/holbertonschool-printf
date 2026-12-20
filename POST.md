# Can AI Review Low-Level C? Lessons From Reviewing Our Own printf

## 1. Introduction

At Holberton School, one of the first team projects is rebuilding printf from scratch in C. The rules are strict: no standard library printing functions, only write(). The code must compile with gcc -Wall -Werror -Wextra -pedantic -std=gnu89 and follow the Betty style (at most 40 lines per function, 5 functions per file). Our implementation supports %c, %s, %%, %d and %i.

The codebase is small: a header (main.h), the main function (_printf.c), and a file for integers (print_numbers.c). _printf reads the format string one character at a time. Normal characters are written directly with write(). When it finds a '%', it checks the next character and handles the specifier. Integers are sent to print_number(), which uses a recursive helper to print the digits.

In this post I gave the whole codebase to an AI tool, asked it for a code review, and then evaluated that review critically. The goal was not to fix the code but to understand what the AI got right, what it got wrong, and what it missed.

## 2. Focus Area: Error Handling & Edge Cases

I reviewed the whole codebase, but I chose to go deep on error handling and edge cases.

printf receives input it cannot control: a NULL format, a NULL string for %s, a '%' at the end of the string, unknown specifiers, and extreme values like INT_MIN. If one of these is handled wrong, the result is a crash, undefined behavior, or a wrong return value, and the return value has to match the real printf exactly. Edge cases are also where our implementation makes its most explicit decisions:
- It returns -1 for a NULL format or a trailing '%'.
- It prints "(null)" for a NULL string.
- It prints unknown specifiers as they are.
- It converts negative numbers to unsigned so that INT_MIN doesn't overflow.

In our team, I implemented %d and %i, including the INT_MIN handling, so this is the part of the code I know best.

## 3. AI Prompt

This is the exact prompt I used:

You are reviewing a C project: a custom implementation of printf (_printf) written by students for Holberton School. Constraints: C (gnu89), compiled with gcc -Wall -Werror -Wextra -pedantic -std=gnu89, only write() allowed for output (no printf), Betty style (max 40 lines per function, max 5 functions per file). Supported specifiers: %c, %s, %%, %d, %i.

Act as a code reviewer only. Do NOT rewrite the code, do NOT optimize it, and do NOT provide fixed versions. Only identify and explain issues, referencing the exact file and line or code fragment.

Give feedback in these sections:
1. Code structure and readability
2. Logical correctness (including whether the return value always matches the real printf)
3. Memory safety and low-level concerns
4. Edge cases and undefined behavior (go deepest here: NULL format, NULL string for %s, '%' at the end of the string, unknown specifiers, INT_MIN and negative numbers, write() failures)
5. Efficiency and architectural decisions (for example, number of write calls, no buffer, one long function)

For each issue, state its severity (high / medium / low) and why it matters. If something is handled correctly, say so briefly. If you are unsure about something, say that you are unsure instead of guessing.

Here is the full codebase:

```
=== main.h ===
#ifndef MAIN_H
#define MAIN_H

int _printf(const char *format, ...);
int print_number(int number);

#endif /* MAIN_H */

=== _printf.c ===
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

=== print_numbers.c ===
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
```

I wrote the prompt this way on purpose. Forbidding rewrites keeps the AI in the reviewer role. Asking for severity makes it commit to a priority order. Asking it to say "unsure" gives it permission not to guess.

## 4. Summary of AI Feedback

The AI organized its review into the five sections I asked for. In short:

- Structure: _printf is one long function, far over Betty's 40-line limit. It has no documentation comment, and the style is inconsistent (brace placement, missing spaces after while and return).
- Correctness: it said the return value matches the bytes written for every supported specifier. It also noted that a trailing '%' returns -1 even though characters were already printed.
- Memory and low-level: there is no dynamic allocation, so no leak risk. va_start and va_end are paired on every path. The return value of write() is never checked.
- Edge cases: it confirmed that NULL format, NULL string, trailing '%', unknown specifiers and INT_MIN are all handled. It praised the INT_MIN technique and named unchecked write() failures as the biggest gap.
- Efficiency: it rated one write() call per character, with no buffer, as the main architectural weakness.

## 5. Critical Evaluation

I sorted the feedback into four groups.

**Correct and useful**
- INT_MIN: The AI correctly explained why (unsigned int)(-(number + 1)) + 1 avoids the overflow of negating INT_MIN directly. I checked the math: INT_MIN + 1 can be represented as an int, its negation is INT_MAX, and adding 1 in unsigned space gives 2147483648.
- Unchecked write(): This is the most important finding for my focus area. If write() fails or writes fewer bytes, count still goes up, and the return value stops reflecting what was actually printed.
- va_list safety: Correct. The NULL check returns before va_start, and both other exit paths call va_end.

**Superficial or generic**
- Possible overflow of count: technically true, but it needs more than INT_MAX characters of output. This applies to any printf and is not a real risk here.
- Unknown specifiers marked "unsure": the AI could have checked this against the real printf. I tested printf("%r\n") on glibc 2.39: it prints "%r" and returns 3, exactly like our implementation.

**Incorrect or misleading**
- Line numbers: every reference was wrong. It cited "print_numbers.c:142" for a file of about 40 lines. It had counted lines across the whole prompt instead of per file, and it presented those numbers with full confidence.
- Trailing '%': the AI said there was "no correct answer to match". I tested printf("abc%") on glibc 2.39: it returns -1 and prints nothing, not even "abc". Our implementation returns -1 too, but it has already written "abc". So the real difference is the output, not the return value, and the AI missed it.
- Self-contradiction: section 2 said count "exactly matches" the bytes written on every path, but sections 3 and 4 said count is wrong when write() fails. Both can't be true.
- Buffering rated "High": I disagree. Buffering isn't required by the mandatory tasks, and the claim that graders "commonly dock points" for it has no source. It's a fair performance observation, but medium at most.

**Unsafe or technically invalid**
- Nothing the AI said would introduce a bug if followed, mostly because the prompt forbade rewrites. The closest risk is the buffering advice: adding a buffer without flushing it on every exit path, including the -1 return for a trailing '%', would lose output.

**What the AI missed**
- Width and flags aren't supported. "%5d" is treated as an unknown specifier and consumes no argument. In _printf("%5d %d", 1, 2), the second %d prints 1 instead of 2, so the arguments shift without any error.

I tested the two glibc cases on version 2.39 only. The trailing '%' case is undefined behavior, so other libc versions may behave differently.

## 6. Reflection on AI as a Reviewer

Strengths: The AI was good at reasoning about low-level correctness. It explained the INT_MIN technique better than many tutorials do. It checked va_list pairing across every exit path, and it raised the write() issue, which a beginner reviewer would probably miss. It also followed the constraints of the prompt: no rewrites, explicit severity levels, and "unsure" where it didn't know.

Limitations: It doesn't run code. Every claim came from reading the code, so questions that a ten-second test could answer stayed "unsure", or were answered wrongly. Its precision is unreliable: the line numbers looked exact but were wrong. Its severity ratings reflect general best practice rather than the actual constraints of the project.

Risks in low-level C: In systems code, the difference between "handled" and "almost handled" is often one byte or one return value. The AI's confident tone makes errors hard to spot. A student who trusted the line numbers, or the claim that count always matches, would end up with a wrong mental model of their own code. In C, the gap between what the code looks like it does and what it actually does is exactly where bugs live.

## 7. Conclusion

AI is useful as a first-pass reviewer for systems code. It's fast, it covers categories you might forget, and it can explain tricky techniques well. But it should be treated as a list of claims to verify, not as a verdict. Every finding that matters should be checked, either by reading the code yourself or by testing against the real behavior. Here, two short tests against glibc settled questions the AI couldn't answer.

The skill this project really teaches is not writing prompts. It's being able to tell when the AI is right, when it's guessing, and when it's confidently wrong.
