file(GLOB_RECURSE MAIN_SRCS "Lighter.c" "*.c")
idf_component_register(SRCS "${MAIN_SRCS}"
                    INCLUDE_DIRS "." "board" "platform")
