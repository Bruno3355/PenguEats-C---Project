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
        // Whenever a data member of an Entity is changed, the values below must also be changed:
        constexpr std::size_t kSupplierColumns = 4;
        constexpr std::size_t kTransactionColumns = 8;
        constexpr std::size_t kLogEntryColumns = 7;
        constexpr std::size_t kIngredientColumns = 13;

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

        std::optional<long long> parseLongLong(const std::string_view text)
        {
            long long value = 0;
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

        std::optional<Supplier> parseSupplierRow(const std::vector<std::string> &fields)
        {
            if (fields.size() != kSupplierColumns)
            {
                return std::nullopt;
            }

            const auto id = parseInt(fields[1]);
            if (!id || *id <= 0 || fields[2].empty())
            {
                return std::nullopt;
            }

            return Supplier{*id, fields[2], fields[3]};
        }

        std::optional<Ingredient> parseIngredientRow(const std::vector<std::string> &fields)
        {
            if (fields.size() != kIngredientColumns)
            {
                return std::nullopt;
            }

            const auto id = parseInt(fields[1]);
            const auto activeInt = parseInt(fields[2]);
            const auto category = parseCategory(fields[5]);
            const auto freshness = parseFreshness(fields[6]);
            const auto expiresAtSec = parseLongLong(fields[7]);
            const auto cost = parseDouble(fields[8]);
            const auto quantity = parseInt(fields[9]);
            const auto minStock = parseInt(fields[10]);
            const auto supplierId = parseInt(fields[11]);
            const auto createdAtSec = parseLongLong(fields[12]);

            if (!id || *id <= 0 ||
                !activeInt || (*activeInt != 0 && *activeInt != 1) ||
                fields[3].empty() ||
                !category || !freshness ||
                !expiresAtSec ||
                !cost || *cost < 0.0 ||
                !quantity || *quantity < 0 ||
                !minStock || *minStock < 0 ||
                !supplierId || *supplierId < 0 ||
                !createdAtSec)
            {
                return std::nullopt;
            }

            return Ingredient{
                .id = *id,
                .active = (*activeInt == 1),
                .name = fields[3],
                .description = fields[4],
                .category = *category,
                .freshness = *freshness,
                .expiresAt = fromEpochSeconds(*expiresAtSec),
                .cost = *cost,
                .quantity = *quantity,
                .minStock = *minStock,
                .supplierId = *supplierId,
                .createdAt = fromEpochSeconds(*createdAtSec)};
        }

        std::optional<Transaction> parseTransactionRow(const std::vector<std::string> &fields)
        {
            if (fields.size() != kTransactionColumns)
            {
                return std::nullopt;
            }

            const auto id = parseInt(fields[1]);
            const auto ingredientId = parseInt(fields[2]);
            const auto type = parseTxType(fields[3]);
            const auto supplierId = parseInt(fields[4]);
            const auto amount = parseInt(fields[5]);
            const auto timestampSec = parseLongLong(fields[7]);

            if (!id || *id <= 0 ||
                !ingredientId || *ingredientId <= 0 ||
                !type ||
                !supplierId || *supplierId < 0 ||
                !amount || *amount == 0 ||
                !timestampSec)
            {
                return std::nullopt;
            }

            return Transaction{
                *id,
                *ingredientId,
                *type,
                *supplierId,
                *amount,
                fields[6],
                fromEpochSeconds(*timestampSec)};
        }

        std::optional<LogEntry> parseLogEntryRow(const std::vector<std::string> &fields)
        {
            if (fields.size() != kLogEntryColumns)
            {
                return std::nullopt;
            }

            const auto id = parseInt(fields[1]);
            const auto timestampSec = parseLongLong(fields[2]);
            const auto entityType = parseEntityType(fields[3]);
            const auto entityId = parseInt(fields[4]);
            const auto action = parseAction(fields[5]);

            if (!id || *id <= 0 ||
                !timestampSec ||
                !entityType ||
                !entityId || *entityId <= 0 ||
                !action)
            {
                return std::nullopt;
            }

            return LogEntry{
                *id,
                fromEpochSeconds(*timestampSec),
                *entityType,
                *entityId,
                *action,
                fields[6]};
        }

    }

    FileStorage::FileStorage(std::filesystem::path filePath) : _filePath(std::move(filePath))
    {
    }

    bool FileStorage::load(DataStore &store, std::vector<std::string> &warnings) const
    {
        warnings.clear();

        std::error_code ec;
        if (!std::filesystem::exists(_filePath, ec))
        {
            return !ec;
        }

        std::ifstream in(_filePath);
        if (!in.is_open())
        {
            return false;
        }

        std::string line;
        if (!std::getline(in, line))
        {
            return false;
        }

        const auto header = parseCsvLine(line);
        if (!header || header->size() != 2 || (*header)[0] != "INVENTORY" || (*header)[1] != "1")
        {
            return false;
        }

        DataStore loaded;
        int lineNum = 1;

        while (std::getline(in, line))
        {
            ++lineNum;

            if (line.empty() || line == "\r")
            {
                continue;
            }

            const auto fields = parseCsvLine(line);
            if (!fields || fields->empty())
            {
                warnings.push_back("Line " + std::to_string(lineNum) + ": malformed CSV syntax");
                continue;
            }

            const std::string &prefix = (*fields)[0];
            // Adjust later:  Implement template instead of else/if
            if (prefix == "S")
            {
                if (auto supplier = parseSupplierRow(*fields))
                {
                    loaded.suppliers.restore(std::move(*supplier));
                }
                else
                {
                    warnings.push_back("Line " + std::to_string(lineNum) + ": invalid supplier record");
                }
            }

            else if (prefix == "I")
            {
                if (auto ingredient = parseIngredientRow(*fields))
                {
                    loaded.ingredients.restore(std::move(*ingredient));
                }
                else
                {
                    warnings.push_back("Line " + std::to_string(lineNum) + ": invalid ingredient record");
                }
            }

            else if (prefix == "T")
            {
                if (auto transaction = parseTransactionRow(*fields))
                {
                    loaded.transactions.restore(std::move(*transaction));
                }
                else
                {
                    warnings.push_back("Line " + std::to_string(lineNum) + ": invalid transaction record");
                }
            }

            else if (prefix == "L")
            {
                if (auto logEntry = parseLogEntryRow(*fields))
                {
                    loaded.logs.restore(std::move(*logEntry));
                }
                else
                {
                    warnings.push_back("Line " + std::to_string(lineNum) + ": invalid log entry record");
                }
            }

            else
            {
                warnings.push_back("Line " + std::to_string(lineNum) + ": unknown record type '" + prefix + "'");
            }
        }
        std::scoped_lock lock(store.mutex());
        store.suppliers = std::move(loaded.suppliers);
        store.ingredients = std::move(loaded.ingredients);
        store.transactions = std::move(loaded.transactions);
        store.logs = std::move(loaded.logs);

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
                << (ing.active ? 1 : 0) << ';'
                << escapeCsvField(ing.name) << ';'
                << escapeCsvField(ing.description) << ';'
                << toString(ing.category) << ';'
                << toString(ing.freshness) << ';'
                << toEpochSeconds(ing.expiresAt) << ';'
                << formatDouble(ing.cost) << ';'
                << ing.quantity << ';'
                << ing.minStock << ';'
                << ing.supplierId << ';'
                << toEpochSeconds(ing.createdAt) << '\n';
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
        out.close();
        std::filesystem::rename(tmpPath, _filePath, ec);
        return !ec; // Success = True, Error = False
    }
}