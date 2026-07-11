# RLSS - Ruleless Lua Subsystem
This is a subsystem designed for POSIX-compliant systems
that allows you to do whatever you wish without fear of
harming your computer. Lua is the scripting language of
choice for the subsystem and all core system utilities are
written in it. It is possible to edit these tools to create
better, fun, or even malicious results. RLSS is currently
in a minimal state.

## Building RLSS
In order to build RLSS, you must run the make.sh script in
the src directory. Then, make a copy of the subsystem
directory and move it to a directory of your choice. 
Finally move the rlss program to the same directory. You
can easily access all files the subsystem has access to
from the subsystem directory. From there you can simply
run the rlss program in the terminal to activate the
subsystem.

### Dependencies
The only dependencies for RLSS at this time is the Lua 
library.

## Using RLSS
By default, RLSS uses a scripting language similar to bash
for the command line. Currently scripts are 
single-threaded, so libraries such as Lua's coroutine
library are inaccessible. The available standard libraries
RLSS permits are:

- The standard library (except the dofile() function)
- The string library
- The table library
- The math library

### System Calls
In addition to the standard library, there are also a host
of "system calls" that allow extra functionality to be
added to the program. These are:

- open() - opens or creates a file
- read() - reads a set amount of bytes from a file
- write() - writes bytes to a file
- close() - closes a file
- seek() - sets the file pointer position
- tell() - returns the file pointer position
- mkdir() - makes a directory
- remove() - deletes a file or directory
- cwd() - returns the current working directory
- chdir() - changes the current working directory
- exec() - executes a file
- getargs() - returns a table of the arguments passed into
a file
- input() - gets user input
- exists() - checks if a file or directory exists
- shutdown() - shuts down the subsystem
- contents() - returns the contents of the current working
directory

## To Be Done
Despite being functional, there are many parts of RLSS I
w/ish to be expanded upon. These include:

- User-made library support
- Multi-threaded programs
- A simple library for graphical interfaces