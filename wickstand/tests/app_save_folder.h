// A folder of a test's own for the game's save, under the temp folder, so
// that no test reads or writes the save in the player's own folder. The
// app's tests of the save and of the program itself share it.
#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

// A folder for one test's save under the temp folder, made empty for it
// and cleared away when the test is done. Its name holds the time it was
// made, so that two runs of the tests at once, in two working copies, keep
// apart.
class SaveFolder {
public:
    // Makes the folder, by a name of the test's own, empty.
    explicit SaveFolder(const std::string& name)
        : path_(std::filesystem::temp_directory_path() /
                ("wickstand-tests-" + name + "-" +
                 std::to_string(std::chrono::steady_clock::now()
                                    .time_since_epoch()
                                    .count()))) {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }

    // Clears the folder away, with all it holds.
    ~SaveFolder() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    // Can't be copied, since it clears the folder away.
    SaveFolder(const SaveFolder&) = delete;
    // Can't be copied, since it clears the folder away.
    SaveFolder& operator=(const SaveFolder&) = delete;

    // Returns the folder's name, in UTF-8, as the app takes it.
    std::string name() const {
        const std::u8string name = path_.u8string();
        return std::string(name.begin(), name.end());
    }

    // Returns the path of a file in the folder.
    std::filesystem::path file(const std::string& name) const {
        return path_ / name;
    }

    // Writes a file in the folder holding some text.
    void write(const std::string& name, const std::string& text) const {
        std::ofstream(file(name), std::ios::binary) << text;
    }

    // Returns the text of a file in the folder, or "" if there's none.
    std::string read(const std::string& name) const {
        std::ifstream in(file(name), std::ios::binary);
        std::ostringstream text;
        text << in.rdbuf();
        return text.str();
    }

    // Says whether a file is in the folder.
    bool holds(const std::string& name) const {
        return std::filesystem::exists(file(name));
    }

private:
    std::filesystem::path path_;
};
