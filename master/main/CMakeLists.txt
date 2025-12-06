# idf_component_register(SRCS "master.c"
#                     INCLUDE_DIRS ".")
set(srcs "master.c"
                    "app_driver.c")
set(INCLUDE_DIRS "include")
idf_component_register(SRCS "${srcs}"
                    INCLUDE_DIRS "${INCLUDE_DIRS}"
                    ) 