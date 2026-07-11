/**
 * Copyright (C) 2026 Brooke Vincent
 * 
 * system-calls.h
 * defines the system calls of the sub system
 */

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

#ifndef __SYSTEM__
#define __SYSTEM__

/**
 * argument holder
 */
typedef struct {
	int argc;
	char** argv;
} ArgumentHolder;

/**
 * initializes the system
 */
void init_system();

/**
 * creates a calling environment and executes a script
 */
void exec_script(lua_State* L, char* script_path, int argc, char* argv[]);

/**
 * initializes the system calls
 */
void init_syscalls(lua_State* L);

/**
 * open and/ or creates a file
 */
static int ss_open(lua_State* L);

/**
 * closes a file
 */
static int ss_close(lua_State* L);

/**
 * reads from a file
 */
static int ss_read(lua_State* L);

/**
 * writes to a file
 */
static int ss_write(lua_State* L);

/**
 * set file pointer location
 */
static int ss_fseek(lua_State* L);

/**
 * get file pointer location
 */
static int ss_ftell(lua_State* L);

/**
 * makes a directory
 */
static int ss_mkdir(lua_State* L);

/**
 * deletes a file/ directory
 */
static int ss_remove(lua_State* L);

/**
 * changes current directory
 */
static int ss_chdir(lua_State* L);

/**
 * gets the current working directory
 */
static int ss_cwd(lua_State* L);

/**
 * shuts down the sub system
 */
static int ss_shutdown(lua_State* L);

/**
 * accepts input from the terminal
 */
static int ss_input(lua_State* L);

/**
 * retrives an argument based on index
 */
static int ss_get_args(lua_State* L);

/**
 * executes another file
 */
static int ss_exec(lua_State* L);

/**
 * checks if a file/ folder exists
 */
static int ss_exists(lua_State* L);

/**
 * returns a list of the contents of a directory
 */
static int ss_contents(lua_State* L);

/**
 * destroys the system
 */
void destroy_system();

#endif