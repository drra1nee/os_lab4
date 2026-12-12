#ifndef UTILS_H
#define UTILS_H

#include <windows.h>

void print_error(const char *msg);

void log_msg(const char *tag, const char *fmt, ...);

// длина строки, -1 конец ввода, -2 строка не влезла в буфер
int read_line(char *buf, int size);

// чтение фрагмента строки без разрыва символов UTF-8; *eol = 1 если достигнут конец строки/ввода
// возвращает длину фрагмента (>= 0) или -1 при конце ввода до начала фрагмента
int read_line_chunk(char *buf, int size, int *eol);

#endif
