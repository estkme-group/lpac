find_package(Criterion REQUIRED)

if (NOT LPAC_BUILD_LIBEUICC_ONLY)
    add_executable(lpac-utils-tests utils_test.c)
    target_compile_options(lpac-utils-tests PRIVATE -Wall -Wextra -Wconversion)
    target_link_libraries(lpac-utils-tests PRIVATE lpac-utils Criterion::Criterion)

    add_executable(lpac-tests applet_test.c)
    target_compile_options(lpac-tests PRIVATE -Wall -Wextra -Wconversion)
    target_link_libraries(lpac-tests PRIVATE lpac-lib lpac-internal Criterion::Criterion)

    add_test(NAME lpac-utils-tests COMMAND lpac-utils-tests)
    add_test(NAME lpac-tests COMMAND lpac-tests)

    if (LPAC_WITH_APDU_PCSC AND NOT WIN32 AND NOT APPLE)
        # IMPORTED targets are directory-scoped: the PCSCLite::PCSCLite driver/ creates is not visible here
        find_package(PCSCLite REQUIRED)
        add_executable(lpac-pcsc-tests pcsc_transmit_test.c ${CMAKE_SOURCE_DIR}/driver/apdu/pcsc.c)
        # only the test file: driver/apdu/pcsc.c is built here the way the driver builds it
        set_source_files_properties(pcsc_transmit_test.c PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wconversion")
        target_include_directories(lpac-pcsc-tests PRIVATE ${CMAKE_SOURCE_DIR})
        target_link_libraries(lpac-pcsc-tests PRIVATE euicc euicc-drivers cjson-ext lpac-utils
                                                            PCSCLite::PCSCLite Criterion::Criterion)
        target_link_options(
            lpac-pcsc-tests
            PRIVATE "LINKER:--wrap=SCardEstablishContext" "LINKER:--wrap=SCardListReaders" "LINKER:--wrap=SCardTransmit"
        )
        add_test(NAME lpac-pcsc-tests COMMAND lpac-pcsc-tests)
    endif ()
endif ()

add_executable(libeuicc-tests libeuicc_test.c)
target_compile_options(libeuicc-tests PRIVATE -Wall -Wextra -Wconversion)
target_link_libraries(libeuicc-tests PRIVATE euicc euicc-internal Criterion::Criterion)

add_test(NAME libeuicc-tests COMMAND libeuicc-tests)

