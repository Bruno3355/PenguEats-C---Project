#include "data/FileStorage.hpp"
#include "data/entities/Types.hpp"
#include <utility>
#include <sstream>
#include <locale>
#include <fstream>
#include <mutex>
#include <chrono>
#include <charconv>

namespace penguEats
{
    namespace
    {
        std::string escapeCsvField(const std::string &value) // Purpose: Find and fix special characters that may influence the result
        {
            if (value.find_first_of(";\"\n\r") == std::string::npos)
            {
                return value;
            }
            std::string escaped = "\"";
            for (char c : value)
            {
                if (c == '"')
                {
                    escaped += "\"\"";
                }
                else
                {
                    escaped += c;
                }
            }
            escaped += '"';
            return escaped;
        }

        long long toEpochSeconds(TimePoint tp) // Purpose: Time conversion to Epoch (more reliable)
        {
            return std::chrono::duration_cast<std::chrono::seconds>(tp.time_since_epoch()).count();
        }

        TimePoint fromEpochSeconds(long long seconds)
        {
            return TimePoint{std::chrono::seconds{seconds}};
        }

        std::string formatDouble(double value) // Purpose: Locale formatting
        {
            std::ostringstream oss;
            oss.imbue(std::locale::classic());
            oss << value;
            return oss.str();
        }

        std::optional<double> parseDouble(const std::string &text)
        {
            std::istringstream iss(text);
            iss.imbue(std::locale::classic());
            double value = 0.0;
            if (!(iss >> value) || !(iss >> std::ws).eof())
            {
                return std::nullopt;
            }
            return value;
        }

        std::optional<int> parseInt(const std::string_view text)
        {
            int value = 0;
            const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (ec != std::errc{} || ptr != text.data() + text.size())
            {
                return std::nullopt;
            }
            return value;
        }

        std::optional<std::vector<std::string>> parseCsvLine(std::string_view line, char delimiter = ';') // Purpose: Diferentiate commas used to separate columns from text commas in the value.
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.remove_suffix(1);
            }

            enum class State
            {
                FieldStart,
                Unquoted,
                Quoted,
                QuoteInQuoted
            };

            std::vector<std::string> fields; // Finished columns
            std::string current;             // "notepad"
            State state = State::FieldStart;

            const auto endField = [&]
            {
                fields.push_back(std::move(current)); // Save the column
                current.clear();                      // Reset the notepad
                state = State::FieldStart;            // Reset state for a new column to come
            };

            for (const char c : line)
            {
                switch (state)
                {
                case State::FieldStart:
                    if (c == delimiter)
                        endField();
                    else if (c == '"')
                        state = State::Quoted;
                    else
                    {
                        current += c;
                        state = State::Unquoted;
                    }
                    break;

                case State::Unquoted:
                    if (c == delimiter)
                        endField();
                    else if (c == '"')
                        return std::nullopt;
                    else
                        current += c;
                    break;

                case State::Quoted:
                    if (c == '"')
                        state = State::QuoteInQuoted;
                    else
                        current += c;
                    break;

                case State::QuoteInQuoted:
                    if (c == '"')
                    {
                        current += '"';
                        state = State::Quoted;
                    }
                    else if (c == delimiter)
                        endField();
                    else
                        return std::nullopt;
                    break;
                }
            }

            if (state == State::Quoted)
            {
                return std::nullopt;
            }

            fields.push_back(std::move(current));
            return fields;
        }

    }

    std::string_view toString(Category value)
    {
        switch (value)
        {
        case Category::Protein:
            return "Protein";

        case Category::Mineral:
            return "Mineral";

        case Category::Additive:
            return "Additive";

        case Category::Supplement:
            return "Supplement";

        case Category::Other:
            return "Other";
        }
        return "Other";
    }

    std::string_view toString(Freshness value)
    {
        switch (value)
        {
        case Freshness::Fresh:
            return "Fresh";

        case Freshness::Dried:
            return "Dried";

        case Freshness::Frozen:
            return "Frozen";
        }
        return "Other";
    }

    std::string_view toString(TxType value)
    {
        switch (value)
        {
        case TxType::In:
            return "In";

        case TxType::Out:
            return "Out";

        case TxType::Adjust:
            return "Adjust";
        }
        return "Other";
    }

    std::string_view toString(EntityType value)
    {
        switch (value)
        {
        case EntityType::Supplier:
            return "Supplier";

        case EntityType::Ingredient:
            return "Ingredient";

        case EntityType::Transaction:
            return "Transaction";
        }
        return "Other";
    }

    std::string_view toString(Action value)
    {
        switch (value)
        {
        case Action::Create:
            return "Create";

        case Action::Update:
            return "Update";

        case Action::Remove:
            return "Remove";

        case Action::Record:
            return "Record";

        case Action::Undo:
            return "Undo";
        }
        return "Other";
    }

    FileStorage::FileStorage(std::filesystem::path filePath) : _filePath(std::move(filePath))
    {
    }

    bool FileStorage::load(DataStore &store, std::vector<std::string> &warnings) const
    {

        return true;
    }

    bool FileStorage::save(const DataStore &store) const
    {
        std::scoped_lock lock(store.mutex());
        std::filesystem::path tmpPath = _filePath;
        tmpPath += ".tmp";
        std::ofstream out(tmpPath, std::ios::trunc);
        if (!out.is_open())
        {
            return false;
        }
        out << "INVENTORY;1\n";
        for (const auto &s : store.suppliers.all())
        {
            out << "S;"
                << s.id << ';'
                << escapeCsvField(s.name) << ';'
                << escapeCsvField(s.contact) << '\n';
        }

        for (const auto &ing : store.ingredients.all())
        {
            out << "I;"
                << ing.id << ';'
                << escapeCsvField(ing.name) << ';'
                << escapeCsvField(ing.description) << ';'
                << toString(ing.category) << ';'
                << toString(ing.freshness) << ';'
                << toEpochSeconds(ing.expiresAt) << ';'
                << formatDouble(ing.cost) << ';'
                << ing.quantity << ';'
                << ing.minStock << ';'
                << ing.supplierId << ';'
                << toEpochSeconds(ing.createdAt) << ';'
                << (ing.active ? 1 : 0) << '\n';
        }

        for (const auto &log : store.logs.all())
        {
            out << "L;"
                << log.id << ";"
                << toEpochSeconds(log.timestamp) << ";"
                << toString(log.entityType) << ";"
                << log.entityId << ";"
                << toString(log.action) << ";"
                << escapeCsvField(log.details) << "\n";
        }

        for (const auto &trans : store.transactions.all())
        {
            out << "T;"
                << trans.id << ";"
                << trans.ingredientId << ";"
                << toString(trans.type) << ";"
                << trans.supplierId << ";"
                << trans.amount << ";"
                << escapeCsvField(trans.note) << ";"
                << toEpochSeconds(trans.timestamp) << "\n";
        }
        if (!out.good())
        {
            out.close();
            return false;
        }
        std::error_code ec;
        std::filesystem::rename(tmpPath, _filePath, ec);
        return !ec;
    }
};