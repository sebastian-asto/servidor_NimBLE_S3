idf_component_register(
    SRCS 
    "main.c"
    "modules/counter.c"
    "connectivity/ble_conn.c"
                    
    INCLUDE_DIRS 
    "."
    "modules"
    "connectivity"
    
    )