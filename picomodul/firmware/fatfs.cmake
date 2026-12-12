# FatFs liegt im SDK bei TinyUSB. ff.h bindet die ffconf.h aus dem eigenen
# Verzeichnis ein, deshalb eine Kopie mit angepasster Konfiguration.
set(FATFS_SRC ${PICO_SDK_PATH}/lib/tinyusb/lib/fatfs/source)
set(FATFS_DIR ${CMAKE_CURRENT_BINARY_DIR}/fatfs)
foreach(name ff.c ff.h diskio.h ffunicode.c)
    configure_file(${FATFS_SRC}/${name} ${FATFS_DIR}/${name} COPYONLY)
endforeach()

file(READ ${FATFS_SRC}/ffconf.h ffconf)
foreach(setting "FF_USE_MKFS 1" "FF_USE_LABEL 1" "FF_VOLUMES 1" "FF_FS_RPATH 0")
    separate_arguments(setting)
    list(GET setting 0 key)
    list(GET setting 1 value)
    string(REGEX REPLACE "#define[ \t]+${key}[ \t]+[0-9]+" "#define ${key} ${value}" ffconf "${ffconf}")
endforeach()
file(WRITE ${FATFS_DIR}/ffconf.h "${ffconf}")
