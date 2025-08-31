#include "StockDatabase.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <numeric>
#include <queue>
#include <unordered_set>

StockDatabase::StockDatabase() {}

StockDatabase::~StockDatabase() {}

bool StockDatabase::loadFromCSV(const std::string& filename, int maxRows) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return false;
    }

    std::string line;
    std::getline(file, line); // Preskoèi header

    int rowCount = 0;
    int errorCount = 0;

    while (std::getline(file, line) && rowCount < maxRows) {
        // Preskoèi prazne linije
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string token;

        std::vector<std::string> tokens;
        while (std::getline(ss, token, ',')) {
            tokens.push_back(token);
        }

        if (tokens.size() >= 9) {
            try {
                // Provjeri prazne vrijednosti
                if (tokens[2].empty() || tokens[3].empty() || tokens[4].empty() ||
                    tokens[5].empty() || tokens[6].empty()) {
                    errorCount++;
                    continue;
                }

                std::string date = tokens[0];
                std::string ticker = tokens[1];
                double open = std::stod(tokens[2]);
                double high = std::stod(tokens[3]);
                double low = std::stod(tokens[4]);
                double close = std::stod(tokens[5]);
                double volume = std::stod(tokens[6]);
                double dividends = std::stod(tokens[7]);
                double stockSplits = std::stod(tokens[8]);

                allRecords.emplace_back(date, ticker, open, high, low, close, volume, dividends, stockSplits);
                rowCount++;

            }
            catch (const std::exception& e) {
                errorCount++;
                // std::cerr << "Error parsing line: " << line << " - " << e.what() << std::endl;
            }
        }
        else {
            errorCount++;
        }
    }

    file.close();

    std::cout << "Loaded " << rowCount << " rows, " << errorCount << " errors" << std::endl;

    buildIndexes();
    calculateAggregates();
    return true;
}

void StockDatabase::buildIndexes() {
    for (const auto& record : allRecords) {
        // Indeks po tickeru
        byTicker[record.ticker].push_back(&record);
        allTickers.insert(record.ticker);

        // Indeks po datumu
        byDate[record.date].push_back(&record);

        // Indeks po datumu i tickeru
        byDateAndTicker[record.date][record.ticker] = &record;
    }
}

void StockDatabase::calculateAggregates() {
    // Izraèun prosjeènih cijena i ukupnih volumena po dionici
    for (const auto& pair : byTicker) {
        const std::string& ticker = pair.first;
        const auto& records = pair.second;

        double totalClose = 0.0;
        double totalVolume = 0.0;

        for (const auto* record : records) {
            totalClose += record->close;
            totalVolume += record->volume;
        }

        avgCloseByTicker[ticker] = totalClose / records.size();
        totalVolumeByTicker[ticker] = totalVolume;
    }
}

void StockDatabase::precomputeThresholdDates(double threshold) {
    datesAboveThreshold.clear();
    for (const auto& datePair : byDate) {
        for (const auto* record : datePair.second) {
            if (record->close > threshold) {
                datesAboveThreshold.insert(datePair.first);
                break; // Samo jedan zapis po datumu je dovoljan
            }
        }
    }
}

void StockDatabase::printDataStats() {
    std::cout << "Total records: " << allRecords.size() << std::endl;
    std::cout << "Unique tickers: " << allTickers.size() << std::endl;
    std::cout << "Unique dates: " << byDate.size() << std::endl;

    // Prikaz prvih 5 tickera
    int count = 0;
    std::cout << "First 5 tickers: ";
    for (const auto& ticker : allTickers) {
        if (count++ >= 5) break;
        std::cout << ticker << " ";
    }
    std::cout << std::endl;

    // Prikaz raspona datuma
    if (!allRecords.empty()) {
        std::cout << "Date range: " << allRecords.front().date << " to " << allRecords.back().date << std::endl;
    }
}

void StockDatabase::printTickerInfo(const std::string& ticker) {
    if (byTicker.find(ticker) != byTicker.end()) {
        const auto& records = byTicker[ticker];
        std::cout << "Ticker " << ticker << " has " << records.size() << " records" << std::endl;

        if (!records.empty()) {
            std::cout << "First record: " << records[0]->date << ", Close: " << records[0]->close << std::endl;
            std::cout << "Last record: " << records.back()->date << ", Close: " << records.back()->close << std::endl;
        }
    }
    else {
        std::cout << "Ticker " << ticker << " not found" << std::endl;
    }
}

// Metode za upite
void StockDatabase::addRecord(const StockRecord& record) {
    auto start = std::chrono::high_resolution_clock::now();

    allRecords.push_back(record);
    const StockRecord* newRecord = &allRecords.back();

    // Ažuriraj indekse
    byTicker[record.ticker].push_back(newRecord);
    byDate[record.date].push_back(newRecord);
    byDateAndTicker[record.date][record.ticker] = newRecord;
    allTickers.insert(record.ticker);

    // Ažuriraj agregate
    size_t count = byTicker[record.ticker].size();
    avgCloseByTicker[record.ticker] = ((avgCloseByTicker[record.ticker] * (count - 1)) + record.close) / count;
    totalVolumeByTicker[record.ticker] += record.volume;

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "addRecord took " << duration.count() << " us" << std::endl;
}

std::vector<StockRecord> StockDatabase::getStocksByDate(const std::string& date) {
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<StockRecord> result;
    if (byDate.find(date) != byDate.end()) {
        for (const auto* record : byDate[date]) {
            result.push_back(*record);
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getStocksByDate took " << duration.count() << " us" << std::endl;

    return result;
}

double StockDatabase::getAverageClosePrice(const std::string& ticker) {
    auto start = std::chrono::high_resolution_clock::now();

    double result = 0.0;
    if (avgCloseByTicker.find(ticker) != avgCloseByTicker.end()) {
        result = avgCloseByTicker[ticker];
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getAverageClosePrice took " << duration.count() << " us" << std::endl;

    return result;
}

double StockDatabase::getHighestPrice(const std::string& ticker,
    const std::string& startDate,
    const std::string& endDate) {
    auto start = std::chrono::high_resolution_clock::now();

    double highest = 0.0;
    if (byTicker.find(ticker) != byTicker.end()) {
        for (const auto* record : byTicker[ticker]) {
            if (record->date >= startDate && record->date <= endDate) {
                if (record->high > highest) {
                    highest = record->high;
                }
            }
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getHighestPrice took " << duration.count() << " us" << std::endl;

    return highest;
}

std::set<std::string> StockDatabase::getAllUniqueTickers() {
    auto start = std::chrono::high_resolution_clock::now();

    auto result = allTickers;

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getAllUniqueTickers took " << duration.count() << " us" << std::endl;

    return result;
}

bool StockDatabase::hasTicker(const std::string& ticker) {
    auto start = std::chrono::high_resolution_clock::now();

    bool result = (allTickers.find(ticker) != allTickers.end());

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "hasTicker took " << duration.count() << " us" << std::endl;

    return result;
}

int StockDatabase::countDatesAboveThreshold(double threshold) {
    auto start = std::chrono::high_resolution_clock::now();

    // Precompute ako veæ nije uèinjeno ili ako je threshold promijenjen
    static double lastThreshold = -1.0;
    if (datesAboveThreshold.empty() || threshold != lastThreshold) {
        precomputeThresholdDates(threshold);
        lastThreshold = threshold;
    }

    int result = datesAboveThreshold.size();

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "countDatesAboveThreshold took " << duration.count() << " us" << std::endl;

    return result;
}

double StockDatabase::getClosePrice(const std::string& ticker, const std::string& date) {
    auto start = std::chrono::high_resolution_clock::now();

    double result = 0.0;
    if (byDateAndTicker.find(date) != byDateAndTicker.end() &&
        byDateAndTicker[date].find(ticker) != byDateAndTicker[date].end()) {
        result = byDateAndTicker[date][ticker]->close;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getClosePrice took " << duration.count() << " us" << std::endl;

    return result;
}

std::vector<std::pair<std::string, double>> StockDatabase::getClosePricesForTicker(const std::string& ticker) {
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<std::pair<std::string, double>> result;
    if (byTicker.find(ticker) != byTicker.end()) {
        for (const auto* record : byTicker[ticker]) {
            result.emplace_back(record->date, record->close);
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getClosePricesForTicker took " << duration.count() << " us" << std::endl;

    return result;
}

double StockDatabase::getTotalVolume(const std::string& ticker) {
    auto start = std::chrono::high_resolution_clock::now();

    double result = 0.0;
    if (totalVolumeByTicker.find(ticker) != totalVolumeByTicker.end()) {
        result = totalVolumeByTicker[ticker];
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "getTotalVolume took " << duration.count() << " us" << std::endl;

    return result;
}

bool StockDatabase::hasDataForDateAndTicker(const std::string& date, const std::string& ticker) {
    auto start = std::chrono::high_resolution_clock::now();

    bool result = (byDateAndTicker.find(date) != byDateAndTicker.end() &&
        byDateAndTicker[date].find(ticker) != byDateAndTicker[date].end());

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "hasDataForDateAndTicker took " << duration.count() << " us" << std::endl;

    return result;
}