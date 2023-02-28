/*
** EPITECH PROJECT, 2022
** my_printf
** File description:
** JSON writing shared by the glibc recorder and the native recording
*/

#include "json.h"
#include <gnu/libc-version.h>
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>

/* Each byte as one character (Latin-1), so that any output fits in JSON. */
void json_bytes(const unsigned char *bytes, size_t length)
{
    putchar('"');
    for (size_t i = 0; i < length; i++) {
        if (bytes[i] == '"' || bytes[i] == '\\')
            printf("\\%c", bytes[i]);
        else if (bytes[i] < 0x20 || bytes[i] >= 0x7f)
            printf("\\u%04x", bytes[i]);
        else
            putchar(bytes[i]);
    }
    putchar('"');
}

static void json_errno(int error)
{
    const char *name = errno_name(error);

    if (name == NULL)
        printf("null");
    else
        printf("\"%s\"", name);
}

/* What the buffer holds, the return value, errno and the %n values. */
void json_snprintf(const capture_t *capture)
{
    printf("{\"returned\": %d, \"errno\": ", capture->result.returned);
    json_errno(capture->result.error);
    printf(", \"output\": ");
    json_bytes(capture->buffer, capture->stored);
    printf(", \"counts\": [");
    for (size_t k = 0; k < capture->count_count; k++)
        printf("%s%lld", k > 0 ? ", " : "", capture->counts[k]);
    printf("]}");
}

/* What reached the descriptor: its length and FNV-1a hash. */
void json_descriptor(const capture_t *capture)
{
    printf("{\"returned\": %d, \"errno\": ", capture->result.returned);
    json_errno(capture->result.error);
    printf(", \"length\": %llu, \"hash\": \"%016llx\"}",
        capture->result.length, capture->result.hash);
}

/* The value of "key: value" or key=value in a text file, quotes removed. */
static void read_field(const char *path, const char *key, char *value,
    size_t size)
{
    char line[512];
    FILE *file = fopen(path, "r");
    size_t length = strlen(key);

    snprintf(value, size, "unknown");
    while (file != NULL && fgets(line, sizeof(line), file) != NULL) {
        if (strncmp(line, key, length) != 0)
            continue;
        line[strcspn(line, "\n")] = '\0';
        snprintf(value, size, "%s", line + length + strspn(line + length,
            " \t:=\""));
        value[strcspn(value, "\"")] = '\0';
        break;
    }
    if (file != NULL)
        fclose(file);
}

/* The machine the recording ran on: system, C library, processor. */
void json_machine(void)
{
    struct utsname name;
    char os[256];
    char cpu[256];

    uname(&name);
    read_field("/etc/os-release", "PRETTY_NAME", os, sizeof(os));
    read_field("/proc/cpuinfo", "model name", cpu, sizeof(cpu));
    printf("{\"os\": ");
    json_bytes((const unsigned char *)os, strlen(os));
    printf(", \"libc\": \"glibc %s\", \"arch\": ", gnu_get_libc_version());
    json_bytes((const unsigned char *)name.machine, strlen(name.machine));
    printf(", \"cpu\": ");
    json_bytes((const unsigned char *)cpu, strlen(cpu));
    printf("}");
}
