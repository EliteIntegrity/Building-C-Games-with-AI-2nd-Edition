// The helpers for Chapter 25's tests, as Chapter25Helpers.h gives them. Each
// check is run through the system's command line, as the measuring script's
// cases run theirs, and what it said is read back from a file
#include "Chapter25Helpers.h"
#include <cstdlib>       // std::system, to run a check
#include <filesystem>    // std::filesystem, for trees, files and records
#include <fstream>       // std::ifstream and std::ofstream, for files
#include <iterator>      // std::istreambuf_iterator, to read a whole file
#include <sstream>       // std::istringstream, to read what's said by line

namespace fs = std::filesystem;

namespace
{

// This text in quotes, for a command line
std::string inQuotes(const std::string& text)
{
    return "\"" + text + "\"";
}

// The whole of a file, byte for byte, or "" if it can't be read
std::string wholeFile(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file),
                       std::istreambuf_iterator<char>());
}

// Whether this is a letter, a digit or an underscore, which a name goes on
// with
bool wordy(char letter)
{
    return (letter >= 'a' && letter <= 'z') ||
           (letter >= 'A' && letter <= 'Z') ||
           (letter >= '0' && letter <= '9') || letter == '_';
}

}

std::string freshFolder(const std::string& name)
{
    // Taken away whole, as Node allows, rather than file by file
    const fs::path folder = fs::path(SAME_WORK_DIR) / name;
    std::error_code ignored;
    fs::remove_all(folder, ignored);
    fs::create_directories(folder);
    return folder.generic_string();
}

void writeFile(const std::string& folder, const std::string& file,
               const std::string& text)
{
    const fs::path path = fs::path(folder) / file;
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

Checked runCheck(const std::string& script,
                 const std::vector<std::string>& settings,
                 const std::string& saidFile)
{
    // The line starts with a command of no quotes, so Windows' own command
    // prompt keeps every quote after it, as a POSIX shell does
    std::string command = "cd . && " + inQuotes(CMAKE_PROGRAM);
    for (const std::string& setting : settings)
    {
        command += " " + inQuotes("-D" + setting);
    }
    command += " -P " + inQuotes(script) + " > " + inQuotes(saidFile) +
               " 2>&1";
    Checked checked;
    checked.code = std::system(command.c_str());
    checked.said = wholeFile(saidFile);
    return checked;
}

bool passedSaying(const Checked& checked, const std::string& words)
{
    return checked.code == 0 &&
           checked.said.find(words) != std::string::npos;
}

bool failed(const Checked& checked)
{
    return checked.code != 0 &&
           checked.said.find("check passed") == std::string::npos;
}

bool saidLine(const Checked& checked, const std::string& words)
{
    std::istringstream lines(checked.said);
    std::string line;
    while (std::getline(lines, line))
    {
        const std::size_t start = line.find_first_not_of(' ');
        if (start == std::string::npos)
        {
            continue;
        }
        line = line.substr(start);
        if (line.rfind("-- ", 0) == 0)
        {
            line = line.substr(3);
        }
        if (line.rfind(words, 0) == 0 &&
            (line.size() == words.size() || !wordy(line[words.size()])))
        {
            return true;
        }
    }
    return false;
}

Checked checkOrder(const std::string& tree)
{
    return runCheck(SAME_ORDER_CHECK, {"ROOT=" + tree}, tree + ".said.txt");
}

Checked checkDecoders(const std::string& wasm)
{
    return runCheck(NO_DECODER_CHECK, {"WASM=" + wasm}, wasm + ".said.txt");
}

void copyRecords(const std::string& folder)
{
    const fs::path from = RECORDS_DIR;
    for (const fs::directory_entry& entry :
         fs::recursive_directory_iterator(from))
    {
        const fs::path inside = entry.path().lexically_relative(from);
        if (!entry.is_regular_file() ||
            inside.filename().string().rfind("browser-", 0) == 0)
        {
            continue;
        }
        writeFile(folder, inside.generic_string(),
                  wholeFile(entry.path().string()));
    }
}

std::string recordText(const std::string& name)
{
    return wholeFile(std::string(RECORDS_DIR) + "/" + name);
}

Checked checkRecords(const std::string& records)
{
    return runCheck(RUNNER_CHECK,
                    {"RUNNER=" + std::string(RUNNER_PROGRAM),
                     "RECORDS=" + records, "WORK=" + records + ".work"},
                    records + ".said.txt");
}
