/**
 * Copyright (C) 2026 Brooke Vincent
 * 
 * rlss.c
 * main entry point for the program
 */

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <stdio.h>
#include "system.h"

int main(int argc, char* argv[]){
    init_system();

    exec_script(NULL, "subsystem/bin/startup", 0, NULL);

    destroy_system();
    return 0;
}
