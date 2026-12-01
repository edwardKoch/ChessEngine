//-------------------------------------------------------
//
// File: Logger.cpp
// Author: Edward Koch
// Description: Holds the Definitions of Logger class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/14/23    Initial Creation of Logger Class
//-------------------------------------------------------
#include <stdio.h>
#include <stdarg.h>

#include "Logger.h"

bool Logger::enabled = true;
bool Logger::lastStatus = false;

/**
 * @brief Enables the Logger.
 * @note This function sets the logger's enabled status to true.
 */
void Logger::enable()
{
	lastStatus = enabled;
    enabled = true;
}

/**
 * @brief Disables the Logger.
 * @note This function sets the logger's enabled status to false.
 */
void Logger::disable()
{
	lastStatus = enabled;
    enabled = false;
}

/**
 * @brief Restores the Logger to the status before the last Enable or Disable.
 * @note This function resets the logger's enabled status to its last known state.
 */
void Logger::restore()
{
	enabled = lastStatus;
}

/**
 * @brief Prints a log message to the console.
 * @param msg printf-style format string.
 * @param ... Additional arguments to be formatted into the message.
 * @note This function prints the message to the console if the logger is enabled.
 */
void Logger::log(const char* msg, ...)
{
    if (!enabled) return;

	va_list argp;
	va_start(argp, msg);
	vfprintf(stderr, msg, argp);
	va_end(argp);
}
