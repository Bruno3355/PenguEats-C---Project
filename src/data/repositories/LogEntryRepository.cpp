#include "data/repositories/LogEntryRepository.hpp"
#include <utility>
#include <algorithm>

namespace penguEats
{

    int LogEntryRepository::add(LogEntry entry)
    {
        entry.id = _nextId++;
        const int id = entry.id;
        _items.push_back(std::move(entry));
        return id;
    }

    void LogEntryRepository::restore(const LogEntry &entry)
    {
        _items.push_back(entry);
        _nextId = std::max(_nextId, entry.id + 1);
    }

    const std::vector<LogEntry> &LogEntryRepository::all() const
    {
        return _items;
    }

    std::size_t LogEntryRepository::size() const
    {
        return _items.size();
    }

    const LogEntry *LogEntryRepository::last() const
    {
        return _items.empty() ? nullptr : &_items.back();
    }

    void LogEntryRepository::clear()
    {
        _items.clear();
        _nextId = 1;
    }

};