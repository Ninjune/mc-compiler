// File: util.h
#pragma once
#define DETAILED_ERRORS false
#include <iostream>
#include <string>


// extracts file name from path
inline std::string extractFileName(std::string path)
{
    std::string file_name;

    unsigned int end = path.size() - 1;

    while (end > 0 && path[end] != '.')
        end--;

    for (unsigned int i = 0; i < end; i++)
        file_name += path[i];

    return file_name;
}


inline void error(std::string s, int line)
{
    s = "error: line " + std::to_string(line) + ":" +
        (DETAILED_ERRORS ? " " + s : "") + "\n";

    std::cerr << s;
    /*std::string errorFilePath = extractFileName(inputFilePath) + ".err";

    std::ofstream file(errorFilePath);

    if(!file.is_open())
        std::cerr << "Could not open the input file! Path: " << inputFilePath;

    file << s;

    file.close();*/
}
