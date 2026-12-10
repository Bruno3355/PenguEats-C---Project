#include "data/repositories/LogEntryRepository.hpp"
#include <utility>
#include <algorithm>

namespace penguEats
{

    int LogRepository::add(LogEntry entry)
    {
        entry.id = _nextId++;
        const int id = entry.id;
        _items.push_back(std::move(entry));
        return id;
    }

    void LogRepository::restore(const LogEntry &entry)
    {
        _items.push_back(entry);
        _nextId = std::max(_nextId, entry.id + 1);
    }

    const std::vector<LogEntry> &LogRepository::all() const
    {
        return _items;
    }

    std::size_t LogRepository::size() const
    {
        return _items.size();
    }

    const LogEntry *LogRepository::last() const
    {
        return _items.empty() ? nullptr : &_items.back();
    }

    void LogRepository::clear()
    {
        _items.clear();
        _nextId = 1;
    }

};