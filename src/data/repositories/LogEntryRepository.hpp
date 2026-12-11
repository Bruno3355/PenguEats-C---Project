#pragma once
#include <vector>
#include <cstddef>
#include "data/entities/LogEntry.hpp"

namespace penguEats
{

    // ToDo: append, last, restore, all
    class LogEntryRepository
    {
    public:
        int add(LogEntry entry);
        void restore(const LogEntry &log_entry);
        const std::vector<LogEntry> &all() const;
        std::size_t size() const;
        const LogEntry *last() const;
        void clear();

    private:
        std::vector<LogEntry> _items;
        int _nextId = 1;
    };
};