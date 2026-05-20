#pragma once

#include <stdlib.h>

#include <system_error>


namespace systematic :: posix
{
    /**
     * @brief Set an environment variable.
     *
     * @param name Name of the variable to set.
     * @param value Value to assign to the variable.
     * @param overwrite If non-zero, overwrite an existing value; otherwise leave it unchanged.
     *
     * @throw std::system_error if setenv() fails.
    */
    inline void setenv(char const * name, char const * value, int overwrite)
    {
        if (::setenv(name, value, overwrite) < 0)
            throw std::system_error {errno, std::system_category(), "setenv() failed"};
    }
}
