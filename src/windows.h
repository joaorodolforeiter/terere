#ifndef TERERE_WINDOWS_H
#define TERERE_WINDOWS_H

#include <stdint.h>

enum {
    PE_DIRECTORY_COUNT = 16,
    PE_IMPORT_DIRECTORY = 1,
    PE_DOS_SIGNATURE = 0x5a4d,
    PE_NT_SIGNATURE = 0x00004550,
    PE32_PLUS_MAGIC = 0x020b,
};

#define PE_ORDINAL_FLAG64 (0x8000000000000000)

typedef struct {
    uint16_t e_magic;
    uint16_t e_cblp;
    uint16_t e_cp;
    uint16_t e_crlc;
    uint16_t e_cparhdr;
    uint16_t e_minalloc;
    uint16_t e_maxalloc;
    uint16_t e_ss;
    uint16_t e_sp;
    uint16_t e_csum;
    uint16_t e_ip;
    uint16_t e_cs;
    uint16_t e_lfarlc;
    uint16_t e_ovno;
    uint16_t e_res[4];
    uint16_t e_oemid, e_oeminfo;
    uint16_t e_res2[10];
    int32_t e_lfanew;
} PeDosHeader;

typedef struct {
    uint16_t machine;
    uint16_t section_count;
    uint32_t timestamp;
    uint32_t symbol_table;
    uint32_t symbol_count;
    uint16_t optional_header_size;
    uint16_t characteristics;
} PeFileHeader;

typedef struct {
    uint8_t name[8];
    uint32_t virtual_size;
    uint32_t virtual_address;
    uint32_t raw_size;
    uint32_t raw_offset;
    uint32_t relocations;
    uint32_t line_numbers;
    uint16_t relocation_count;
    uint16_t line_number_count;
    uint32_t characteristics;
} PeSectionHeader;

typedef struct {
    uint32_t virtual_address;
    uint32_t size;
} PeDataDirectory;

typedef struct {
    uint16_t magic;
    uint8_t major_linker_version;
    uint8_t minor_linker_version;
    uint32_t code_size;
    uint32_t initialized_data_size;
    uint32_t uninitialized_data_size;
    uint32_t entry_point, code_base;
    uint64_t image_base;
    uint32_t section_alignment;
    uint32_t file_alignment;
    uint16_t major_os_version;
    uint16_t minor_os_version;
    uint16_t major_image_version;
    uint16_t minor_image_version;
    uint16_t major_subsystem_version;
    uint16_t minor_subsystem_version;
    uint32_t win32_version;
    uint32_t image_size;
    uint32_t headers_size;
    uint32_t checksum;
    uint16_t subsystem;
    uint16_t dll_characteristics;
    uint64_t stack_reserve;
    uint64_t stack_commit;
    uint64_t heap_reserve;
    uint64_t heap_commit;
    uint32_t loader_flags;
    uint32_t directory_count;
    PeDataDirectory directories[PE_DIRECTORY_COUNT];
} PeOptionalHeader64;

typedef union {
    uint64_t forwarder_string;
    uint64_t function;
    uint64_t ordinal;
    uint64_t address_of_data;
} PeThunk64;

typedef struct {
    uint16_t hint;
    char name[];
} PeImportByName;

typedef struct {
    union {
        uint32_t characteristics;
        uint32_t original_first_thunk;
    };

    uint32_t timestamp;
    uint32_t forwarder_chain;
    uint32_t name;
    uint32_t first_thunk;
} PeImportDescriptor;

typedef void (*Function)();

Function find_windows_function(const char *dll, const char *name);

void windows_set_command_line(int argc, char **argv);

#endif
