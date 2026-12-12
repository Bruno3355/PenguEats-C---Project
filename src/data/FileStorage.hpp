#pragma once
#include <filesystem>
#include "data/DataStore.hpp"

namespace penguEats
{

    class FileStorage
    {
    public:
        explicit FileStorage(std::filesystem::path filePath = "inventory.csv");

        bool load(DataStore &store, std::vector<std::string> &warnings) const;
        bool save(const DataStore &store) const;

    private:
        std::filesystem::path _filePath;
    };
};