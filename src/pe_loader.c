#include "pe_loader.h"

#include "file.h"
#include "windows.h"

#include <string.h>
#include <sys/mman.h>

typedef int (__attribute__((ms_abi)) *EntryPoint)();

static const PeFileHeader *pe_file(const Buffer input) {
    auto dos = (PeDosHeader *) input.data;
    // Pula a assinatura "PE\0\0" (4 bytes).
    return (PeFileHeader *) (input.data + dos->e_lfanew + sizeof(uint32_t));
}

static const PeOptionalHeader64 *pe_optional(const PeFileHeader *file) {
    return (PeOptionalHeader64 *) (file + 1);
}

// Optional Header tem tamanho variável.
static const PeSectionHeader *pe_sections(const PeFileHeader *file) {
    return (void *) pe_optional(file) + file->optional_header_size;
}

// Mapeia no image_base fixo para evitar relocações.
static Buffer map_image(const PeOptionalHeader64 *header) {
    uint8_t *data = mmap(
        (void *) header->image_base,
        header->image_size,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
        -1,
        0
    );

    return (Buffer){
        .data = data,
        .size = header->image_size
    };
}

static void copy_sections(
    const Buffer image,
    const Buffer input,
    const PeFileHeader *pe
) {
    auto sections = pe_sections(pe);

    for (uint16_t i = 0; i < pe->section_count; ++i) {
        auto section = &sections[i];

        memcpy(
            image.data + section->virtual_address,
            input.data + section->raw_offset,
            section->raw_size
        );
    }
}

static void link_functions(
    const Buffer image,
    const PeImportDescriptor *import,
    const char *dll
) {
    // Nem todo PE preenche original_first_thunk.
    uint32_t lookup_rva = import->original_first_thunk ? : import->first_thunk;

    auto lookup = (PeThunk64 *) (image.data + lookup_rva);
    auto target = (PeThunk64 *) (image.data + import->first_thunk);

    for (; lookup->address_of_data != 0; ++lookup, ++target) {
        auto symbol = (PeImportByName *) (image.data + lookup->address_of_data);

        target->function = (uintptr_t) find_windows_function(dll, symbol->name);
    }
}

static void link_dlls(
    const Buffer image,
    const PeOptionalHeader64 *optional
) {
    uint32_t rva = optional->directories[PE_IMPORT_DIRECTORY].virtual_address;

    if (rva == 0) return;

    for (
        auto import = (PeImportDescriptor *) (image.data + rva);
        import->name != 0;
        ++import
    ) {
        auto dll = (char *) (image.data + import->name);

        link_functions(image, import, dll);
    }
}

int run_pe(const int argc, char **argv) {
    auto file = read_file(argv[0]);

    windows_set_command_line(argc, argv);

    auto pe = pe_file(file);
    auto optional = pe_optional(pe);
    auto image = map_image(optional);

    // O CRT pode ler os cabeçalhos PE na base da imagem.
    memcpy(image.data, file.data, optional->headers_size);

    copy_sections(image, file, pe);

    link_dlls(image, optional);

    mprotect(image.data, image.size, PROT_READ | PROT_EXEC | PROT_WRITE);

    auto entry_point = (EntryPoint) (image.data + optional->entry_point);

    return entry_point();
}
