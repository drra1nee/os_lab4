#include "utils.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void print_error(const char *msg) {
    DWORD err = GetLastError();
    wchar_t wbuf[512];
    char buf[1024];

    DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                             NULL, err, 0, wbuf, sizeof(wbuf) / sizeof(wbuf[0]), NULL);
    if (n == 0 ||
        WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, buf, sizeof(buf), NULL, NULL) == 0) {
        fprintf(stderr, "[PID %lu TID %lu] %s: код ошибки %lu\n",
                GetCurrentProcessId(), GetCurrentThreadId(), msg, err);
        return;
    }

    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\r' || buf[len - 1] == '\n' || buf[len - 1] == ' '))
        buf[--len] = '\0';

    fprintf(stderr, "[PID %lu TID %lu] %s: %s (код %lu)\n",
            GetCurrentProcessId(), GetCurrentThreadId(), msg, buf, err);
}

void log_msg(const char *tag, const char *fmt, ...) {
    char text[10240];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);

    // stdout потомка - это файл, поэтому журнал в stderr
    fprintf(stderr, "[%-6s | PID %5lu TID %5lu] %s\n",
            tag, GetCurrentProcessId(), GetCurrentThreadId(), text);
    fflush(stderr);
}

int read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL)
        return -1;

    size_t len = strlen(buf);
    int too_long = 0;

    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
    } else if (!feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
        too_long = 1;
    }

    while (len > 0 && buf[len - 1] == '\r')
        buf[--len] = '\0';

    return too_long ? -2 : (int)len;
}

static int utf8_char_len(unsigned char c) {
    if (c < 0x80)           return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

int read_line_chunk(char *buf, int size, int *eol) {
    int len = 0;
    *eol = 0;

    while (len < size - 1) {
        int c = getchar();
        if (c == EOF) {
            *eol = 1;
            if (len == 0) {
                buf[0] = '\0';
                return -1;
            }
            break;
        }
        if (c == '\n') {
            while (len > 0 && buf[len - 1] == '\r')
                len--;
            *eol = 1;
            break;
        }
        if (c == '\r') {
            int next = getchar();
            if (next == '\n' || next == EOF) {
                while (len > 0 && buf[len - 1] == '\r')
                    len--;
                *eol = 1;
                break;
            }
            buf[len++] = '\r';
            ungetc(next, stdin);
            continue;
        }

        int need = utf8_char_len((unsigned char)c);
        if (len > 0 && len + need >= size) {
            ungetc(c, stdin);
            break;
        }

        buf[len++] = (char)c;
        for (int i = 1; i < need && len < size - 1; i++) {
            int b = getchar();
            if (b == EOF) {
                *eol = 1;
                buf[len] = '\0';
                return len;
            }
            if ((b & 0xC0) != 0x80) {
                ungetc(b, stdin);
                break;
            }
            buf[len++] = (char)b;
        }
    }

    buf[len] = '\0';
    return len;
}
