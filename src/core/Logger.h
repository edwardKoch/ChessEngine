//-------------------------------------------------------
//
// File: Logger.h
// Author: Edward Koch
// Description: Holds the Declarations of Logger class
//
// Revision History
// Author    Date    Description
//-------------------------------------------------------
// E. Koch    04/14/23    Initial Creation of Logger Class
//-------------------------------------------------------

#ifndef LOGGER_H
#define LOGGER_H

class Logger
{
public:
    /**
     * @brief Enables the Logger.
     * @note This function sets the logger's enabled status to true.
     */
    static void enable();

    /**
     * @brief Disables the Logger.
     * @note This function sets the logger's enabled status to false.
     */
    static void disable();

    /**
     * @brief Restores the Logger to the status before the last Enable or Disable.
     * @note This function resets the logger's enabled status to its last known state.
     */
    static void restore();

    /**
     * @brief Prints a log message to the console.
     * @param msg printf-style format string.
     * @param ... Additional arguments to be formatted into the message.
     * @note This function prints the message to the console if the logger is enabled.
     */
    static void log(const char* msg, ...);

private:
    // Only prints if the Logger is enabled
    static bool enabled;

    // Holds the last logger value for restoration
    static bool lastStatus;

    // Default Constructor
    Logger();

    // Default Destructor
    ~Logger();
};

#endif // LOGGER_H
