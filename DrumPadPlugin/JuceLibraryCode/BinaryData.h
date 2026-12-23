/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   chat_1_wav;
    const int            chat_1_wavSize = 1148802;

    extern const char*   chat_2_wav;
    const int            chat_2_wavSize = 70984;

    extern const char*   clap_1_wav;
    const int            clap_1_wavSize = 60954;

    extern const char*   clap_2_wav;
    const int            clap_2_wavSize = 1310838;

    extern const char*   crash_wav;
    const int            crash_wavSize = 91160;

    extern const char*   kick_1_wav;
    const int            kick_1_wavSize = 91786;

    extern const char*   kick_2_wav;
    const int            kick_2_wavSize = 72214;

    extern const char*   ohat_wav;
    const int            ohat_wavSize = 36308;

    extern const char*   rim_1_wav;
    const int            rim_1_wavSize = 98034;

    extern const char*   rim_2_wav;
    const int            rim_2_wavSize = 112569;

    extern const char*   rim_3_wav;
    const int            rim_3_wavSize = 1595392;

    extern const char*   rim_4_wav;
    const int            rim_4_wavSize = 141177;

    extern const char*   rim_5_wav;
    const int            rim_5_wavSize = 129276;

    extern const char*   sino_wav;
    const int            sino_wavSize = 1148802;

    extern const char*   snare_wav;
    const int            snare_wavSize = 60021;

    extern const char*   tom_wav;
    const int            tom_wavSize = 60857;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 16;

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
