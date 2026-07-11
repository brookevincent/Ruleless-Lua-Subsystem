/**
 * Copyright (C) 2026 Brooke Vincent
 * 
 * system-calls.c
 * implements the systems calls defined in system-calls.h
 */

#include "system.h"
#include "structures/map.h"
#include "structures/stack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>

/**
 * pathe to subsystem folder
 */
static const char* PATH_PREFIX = "/subsystem";
/**
 * bad path
 */
static const char* BAD_PATH = "/subsystem/..";
/**
 * map containing all opened files
 */
static Map* file_map;
/**
 * current working directory
 */
static char* cwd;
/**
 * argument stack
 */
static Stack* args;
/**
 * signal to shutdown the machine
 * value 1 indicates the shutdown signal is active
 */
static int shutdown_signal = 0;

/**
 * hash function for strings
 */
int str_hash(void* data){
	char* str = (char*) data;
	unsigned long hash = 5381;
    int c;

    while (c = *str++)
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */

    return hash;
}

/**
 * compares two strings
 */
int str_comp(void* s1, void* s2){
	return strcmp((const char*) s1, (const char*) s2);
}

/**
 * deletes a file from memory
 */
void free_file(void* data){
	fclose((FILE*) data);
}

/*
 * Combine two paths into one. Note that the function
 * will write to the specified buffer, which has to
 * be allocated beforehand.
 * 
 * returns 0 if path doesn't start at PATH_PREFIX, 1 otherwise
 *
 * modified from: https://stackoverflow.com/questions/3142365/combine-directory-and-file-path-c
 * by:skratpa
*/
int join_path(char *dst, const char *pth1, const char *pth2){
    if(pth1 == NULL && pth2 == NULL) {
        strcpy(dst, "");
    }
    else if(pth2 == NULL || strlen(pth2) == 0) {
        strcpy(dst, pth1);
    }
    else if(pth1 == NULL || strlen(pth1) == 0) {
        strcpy(dst, pth2);
    }
    else {
        char directory_separator[] = "/";

        const char *last_char = pth1;
        while(*last_char != '\0')
            last_char++;        
        int append_directory_separator = 0;
        if(strcmp(last_char, directory_separator) != 0) {
            append_directory_separator = 1;
        }
        strcpy(dst, pth1);
        if(append_directory_separator)
            strcat(dst, directory_separator);
        strcat(dst, pth2);
    }

    int l = 0, r = 0;
    int e = strlen(dst);
    Stack* folder_stk = stk_create(16);
    while(dst[l] != 0) {
        if (	dst[l] == '/' &&
        		dst[l + 1] == '.' &&
        		dst[l + 2] == '.'){
        	int* prev = stk_pop(folder_stk);
        	r = l + 3;
        	//inbounds check
        	if (*prev == 0) return 0;

        	memcpy(dst + *prev, dst + r, e - r);
        	e -=  r - *prev;

        	dst[e] = 0;
        	
        	l = *((int*) stk_peek(folder_stk));
        	free(prev);
        }
        else if (dst[l] == '/'){
        	int* cur = malloc(sizeof(int));
        	*cur = l;
        	stk_push(folder_stk, cur);
        }
        l++;
    }

    //clean folder_stk
    while(stk_size(folder_stk) > 0){
    	free(stk_pop(folder_stk));
    }
    stk_destroy(folder_stk);
    
    return 1;
}

/**
 * open and/ or creates a file
 */
static int dofile_override(lua_State* L){
	return luaL_error(L, "attempt to call a nil value (global 'dofile')");
}

/**
 * initializes the system
 */
void init_system(){
	//init argument map
	args = stk_create(16);

	//init cwd path
	cwd = malloc(strlen(PATH_PREFIX));
	strcpy(cwd, PATH_PREFIX);
	
	//init file map
	file_map = map_create(16);
}

/**
 * creates a calling environment and executes a script
 */
void exec_script(lua_State* calling_ls, char* script_path, int argc, char** argv){
	int error_flag = 0;
	//create new Lua state
    lua_State *L = luaL_newstate();

    init_syscalls(L);

    //init stack frame
    ArgumentHolder* stack_frame = malloc(sizeof(ArgumentHolder));

    stack_frame->argc = argc;
    stack_frame->argv = argv;

    stk_push(args, stack_frame);

    lua_pushboolean(L, shutdown_signal);
    lua_setglobal(L, "shutdown_signal");

    //do file
    if(luaL_dofile(L, script_path) != LUA_OK){
    	fprintf(stderr, "Error: %s\n", lua_tostring(L, -1));
    	if(calling_ls != NULL){
    		lua_pushstring(calling_ls, lua_tostring(L, -1));
    		error_flag = 1;
    	}
    }

    //free and clean up
    stk_pop(args);
	
	if(argc != 0){
		free(argv);
	}
	
	free(stack_frame);

    lua_close(L);

    if(error_flag == 0 && calling_ls != NULL){
    	lua_pushstring(calling_ls, "");
    }
}

/**
 * initializes the system calls
 */
void init_syscalls(lua_State* L){
	//init libraries
	luaL_openselectedlibs(L, LUA_GLIBK | LUA_STRLIBK | LUA_TABLIBK | LUA_MATHLIBK, 0);

	//init functions

    lua_pushcfunction(L, ss_open);
    lua_setglobal(L, "open");

    lua_pushcfunction(L, ss_close);
    lua_setglobal(L, "close");

    lua_pushcfunction(L, ss_read);
    lua_setglobal(L, "read");

    lua_pushcfunction(L, ss_write);
    lua_setglobal(L, "write");

    lua_pushcfunction(L, ss_fseek);
    lua_setglobal(L, "seek");

    lua_pushcfunction(L, ss_ftell);
    lua_setglobal(L, "tell");

    lua_pushcfunction(L, ss_mkdir);
    lua_setglobal(L, "mkdir");

    lua_pushcfunction(L, ss_remove);
    lua_setglobal(L, "remove");

    lua_pushcfunction(L, ss_cwd);
    lua_setglobal(L, "cwd");

    lua_pushcfunction(L, ss_chdir);
    lua_setglobal(L, "chdir");

    lua_pushcfunction(L, ss_exec);
    lua_setglobal(L, "exec");

    lua_pushcfunction(L, ss_get_args);
    lua_setglobal(L, "getargs");

    lua_pushcfunction(L, ss_input);
    lua_setglobal(L, "input");

    lua_pushcfunction(L, ss_exists);
    lua_setglobal(L, "exists");

    lua_pushcfunction(L, ss_shutdown);
    lua_setglobal(L, "shutdown");

    lua_pushcfunction(L, ss_contents);
    lua_setglobal(L, "contents");


    // override standard library functions i dont like
    lua_pushcfunction(L, dofile_override);
    lua_setglobal(L, "dofile");
}

/**
 * open and/ or creates a file
 */
static int ss_open(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 2) {
        return luaL_error(L, "open(): expecting exactly 2 arguments");
    }

    //get relative path
	size_t len;
	const char* file_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2); 
	
	int inside_bounds = join_path(path, cwd, file_name);

	if (!inside_bounds){
		return luaL_error(L, "open(): file path outside of bounds of subsystem");
	}

	//get mode
	size_t mode_len;
	const char* mode = luaL_checklstring(L, 2, &mode_len);

	//open file
	FILE* f = fopen(path + 1, mode);

	if(f == NULL){
		free(path);
		return luaL_error(L, "open(): file not found");
	}

	map_put(file_map, path, str_hash, str_comp, f);
	
	return 0;
}

/**
 * closes a file
 */
static int ss_close(lua_State* L){
	//get relative path
	size_t len;
	const char* file_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, file_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "close(): file path outside of bounds of subsystem");
	}

	FILE* f = map_remove(file_map, path, str_hash, str_comp, free);

	if(f == NULL){
		free(path);
		return luaL_error(L, "close(): file not opened");
	}

	fclose(f);
	free(path);

	return 0;
}

/**
 * reads from a file
 */
static int ss_read(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 2) {
        return luaL_error(L, "read(): expecting exactly 2 arguments");
    }

    //get relative path
	size_t len;
	const char* file_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, file_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "read(): file path outside of bounds of subsystem");
	}

	FILE* f = map_get(file_map, path, str_hash, str_comp);

	if(f == NULL){
		free(path);
		return luaL_error(L, "read(): file not opened");
	}

	if (feof(f)){
		lua_pushnumber(L, -1);
		return 1;
	} 
	//get number to read
	size_t bytes_to_read = luaL_checknumber(L, 2);

	char* buf = malloc(bytes_to_read + 1);

	fread(buf, sizeof(char), bytes_to_read, f);

	buf[bytes_to_read] = 0;
	
	lua_pushstring(L, buf);
	free(buf);

	return 1;
}

/**
 * writes to a file
 */
static int ss_write(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 2) {
        return luaL_error(L, "write(): expecting exactly 2 arguments");
    }

    //get relative path
	size_t len;
	const char* file_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, file_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "write(): file path outside of bounds of subsystem");
	}

	FILE* f = map_get(file_map, path, str_hash, str_comp);

	if(f == NULL){
		free(path);
		return luaL_error(L, "write(): file not opened");
	}

	//get string to write
	size_t write_len;
	const char* str_to_write = luaL_checklstring(L, 2, &write_len);

	fwrite(str_to_write, sizeof(char), write_len, f);

	free(path);
	return 0;
}

/**
 * set file pointer location (from beginning)
 */
static int ss_fseek(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 2) {
        return luaL_error(L, "seek(): expecting exactly 2 arguments");
    }

    //get relative path
	size_t len;
	const char* file_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, file_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "seek(): file path outside of bounds of subsystem");
	}

	FILE* f = map_get(file_map, path, str_hash, str_comp);

	if(f == NULL){
		free(path);
		return luaL_error(L, "seek(): file not opened");
	}

	//get number to read
	size_t offset_from_start = luaL_checknumber(L, 2);

	fseek(f, offset_from_start, SEEK_SET);

	free(path);
	return 0;
}

/**
 * get file pointer location
 */
static int ss_ftell(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 1) {
        return luaL_error(L, "tell(): expecting exactly 1 arguments");
    }

    //get relative path
	size_t len;
	const char* file_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, file_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "tell(): file path outside of bounds of subsystem");
	}

	FILE* f = map_get(file_map, path, str_hash, str_comp);

	if(f == NULL){
		free(path);
		return luaL_error(L, "tell(): file not opened");
	}

	long pos = ftell(f);

	lua_pushnumber(L, pos);

	free(path);
	return 1;
}

/**
 * makes a directory
 */
static int ss_mkdir(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 1) {
        return luaL_error(L, "mkdir(): expecting exactly 1 argument");
    }

    //get relative path
	size_t len;
	const char* dir_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, dir_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "mkdir(): directory path outside of bounds of subsystem");
	}

	//create directory
	if(mkdir(path + 1, 0755) == 0){
		lua_pushboolean(L, 1);
	}
	else {
		lua_pushboolean(L, 0);
	}

	free(path);
	return 1;
}

/**
 * deletes a file/ directory
 */
static int ss_remove(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 1) {
        return luaL_error(L, "remove(): expecting exactly 1 argument");
    }

    //get relative path
	size_t len;
	const char* dir_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, dir_name);

	if (!inside_bounds){
		return luaL_error(L, "remove(): directory path outside of bounds of subsystem");
	}

	//create directory
	if(remove(path + 1) == 0){
		lua_pushboolean(L, 1);
	}
	else {
		lua_pushboolean(L, 0);
		
	}

	free(path);
	return 1;
}

/**
 * changes current directory
 */
static int ss_chdir(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 1) {
        return luaL_error(L, "chdir(): expecting exactly 1 argument");
    }

    //get relative path
	size_t len;
	const char* dir_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, dir_name);

	if (!inside_bounds){
		return luaL_error(L, "chdir(): directory path outside of bounds of subsystem");
	}

	free(cwd);
	//change path
	cwd = path;

	return 1;
}

/**
 * gets the current working directory
 */
static int ss_cwd(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 0) {
        return luaL_error(L, "cwd(): expecting exactly 0 arguments");
    }

    int len = strlen(cwd) - strlen(PATH_PREFIX) - 1;
    if (len <= 0){
    	lua_pushstring(L, "~");
    }
    else {
    	lua_pushstring(L, cwd + strlen(PATH_PREFIX) + 1);
    }
	
	return 1;
}

/**
 * shuts down the sub system
 */
static int ss_shutdown(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 0) {
        return luaL_error(L, "shutdown(): expecting exactly 0 arguments");
    }

    shutdown_signal = 1;

    lua_pushboolean(L, shutdown_signal);
    lua_setglobal(L, "shutdown_signal");

	return 0;
}

/**
 * accepts input from the terminal
 */
static int ss_input(lua_State* L){
	//check argument count
	int func_argc = lua_gettop(L);
    if (func_argc != 0) {
        return luaL_error(L, "input(): expecting exactly 0 arguments");
    }

	/**
	 * following from: https://stackoverflow.com/questions/314401/how-to-read-a-line-from-the-console-in-c
	 */
    char * line = malloc(100), * linep = line;
    size_t lenmax = 100, len = lenmax;
    int c;
    
    if(line == NULL)
        return luaL_error(L, "input(): failed to take input");

    for(;;) {
        c = fgetc(stdin);
        if(c == EOF)
            break;

        if(--len == 0) {
            len = lenmax;
            char * linen = realloc(linep, lenmax *= 2);

            if(linen == NULL) {
                free(linep);
                luaL_error(L, "input(): failed to take input");
            }
            line = linen + (line - linep);
            linep = linen;
        }

        if((*line++ = c) == '\n')
            break;
    }
    
    *line = '\0';

    lua_pushstring(L, linep);

    free(linep);
	return 1;
}

/**
 * retrives all arguments FIXME
 */
static int ss_get_args(lua_State* L){
	int func_argc = lua_gettop(L);

	if (func_argc != 0) {
        return luaL_error(L, "getargs(): expecting exactly 0 arguments");
    }

    ArgumentHolder* arg_holder = stk_peek(args);

    lua_createtable(L, 0, arg_holder->argc);

	for(int i = 0; i < arg_holder->argc; i++){
		lua_pushnumber(L, i + 1);
		lua_pushstring(L, arg_holder->argv[i]);
		lua_settable(L, -3);
	}

	return 1;
}

/**
 * executes another file
 */
static int ss_exec(lua_State* L){
	int func_argc = lua_gettop(L);
    if (func_argc != 2) {
        return luaL_error(L, "exec(): expecting at exactly 2 arguments");
    }

    //get relative path
	size_t len;
	const char* dir_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, dir_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "exec(): directory path outside of bounds of subsystem");
	}

	lua_len(L, 2);

	int table_size = lua_tointeger(L, lua_gettop(L));
	char** argv = malloc(sizeof(char*) * table_size);

	for(int i = 0; i < table_size; i++){
		lua_pushnumber(L, i + 1);
		lua_gettable(L, 2);
		size_t len;
		const char* arg = luaL_checklstring(L, lua_gettop(L), &len);
		argv[i] = arg;
	}

	exec_script(L, path + 1, table_size, argv);

	lua_pushboolean(L, shutdown_signal);
    lua_setglobal(L, "shutdown_signal");

    free(path);
	return 1;
}

/**
 * checks if a file/ folder exists
 */
static int ss_exists(lua_State* L){
	int func_argc = lua_gettop(L);
    if (func_argc != 1 && func_argc  != 2) {
        return luaL_error(L, "exists(): expecting at exactly 1 or 2 arguments");
    }

    //get relative path
	size_t len;
	const char* dir_name = luaL_checklstring(L, 1, &len);

	//get absolute path
	char* path = malloc(len + strlen(cwd) + 2);
	
	int inside_bounds = join_path(path, cwd, dir_name);

	if (!inside_bounds){
		free(path);
		return luaL_error(L, "exists(): directory path outside of bounds of subsystem");
	}

	//check if file exists
	if(access(path + 1, F_OK) == 0) {
		//check if file is directory
		if (func_argc == 2 && lua_toboolean(L, 1)){
			DIR* d;
			//directory exists
			if ((d = opendir(path + 1)) != NULL){
				closedir(d);
				lua_pushboolean(L, 1);
			}
			//file not directory
			else {
				lua_pushboolean(L, 0);
			}
		}
		//file/ directory exists
		else {
			lua_pushboolean(L, 1);
		}
		
	}
	else lua_pushboolean(L, 0);

	free(path);
	return 1;
}

/**
 * returns a list of the contents of a directory
 */
static int ss_contents(lua_State* L){
	int func_argc = lua_gettop(L);
    if (func_argc != 0) {
        return luaL_error(L, "contents(): expecting at no arguments");
    }

	struct dirent* de;
	DIR* d;

	//directory exists
	if ((d = opendir(cwd + 1)) != NULL){
		lua_newtable(L);

		int i = 1;
		while((de = readdir(d)) != NULL){
			if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
			lua_pushnumber(L, i);
			lua_pushstring(L, de->d_name);
			lua_settable(L, -3);
			i++;
		}

		closedir(d);
		return 1;
	}
	//file not directory
	else {
		return luaL_error(L, "contents(): directory does not exist");
	}
}

/**
 * destroys the system
 */
void destroy_system(){
	//free cwd
	free(cwd);

	//free stacks
	while(stk_size(args) > 0){
		ArgumentHolder* top = stk_pop(args);
		for(int i = 0; i < top->argc; i++){
			free(top->argv[i]);
		}
		free(top);
	}
	stk_destroy(args);

	//free file map
	map_clear(file_map, free_file, free);
	map_destroy(file_map);
}