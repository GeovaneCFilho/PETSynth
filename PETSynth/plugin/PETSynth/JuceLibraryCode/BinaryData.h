/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   petsynth_botao_amarelo_png;
    const int            petsynth_botao_amarelo_pngSize = 944;

    extern const char*   petsynth_botao_vermelho_png;
    const int            petsynth_botao_vermelho_pngSize = 949;

    extern const char*   petsynth_fundo_texto_png;
    const int            petsynth_fundo_texto_pngSize = 60988;

    extern const char*   petsynth_knob_filters_png;
    const int            petsynth_knob_filters_pngSize = 12463;

    extern const char*   petsynth_knob_preto_png;
    const int            petsynth_knob_preto_pngSize = 26940;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 5;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
