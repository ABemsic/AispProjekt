#ifndef STOCKDATABASE_H
#define STOCKDATABASE_H

#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <set>
#include <chrono>
#include <iostream>
#include <functional>

struct StockRecord {
    std::string date;
    std::string ticker;
    double open;
    double high;
    double low;
    double close;
    double volume;
    double dividends;
    double stockSplits;

    StockRecord(const std::string& d, const std::string& t, double o,
        double h, double l, double c, double v, double div, double splits)
        : date(d), ticker(t), open(o), high(h), low(l), close(c), volume(v),
        dividends(div), stockSplits(splits) {
    }
};

class StockDatabase {
private:
    // Osnovno pohranjivanje podataka
    std::vector<StockRecord> allRecords;

    // Strukture za brzo pretraživanje
    std::unordered_map<std::string, std::vector<const StockRecord*>> byTicker;
    std::unordered_map<std::string, std::vector<const StockRecord*>> byDate;
    std::map<std::string, std::map<std::string, const StockRecord*>> byDateAndTicker;

    // Dodatne optimizacije
    std::unordered_map<std::string, double> avgCloseByTicker;
    std::unordered_map<std::string, double> totalVolumeByTicker;
    std::set<std::string> allTickers;
    std::set<std::string> datesAboveThreshold;

    // Pomocne metode
    void buildIndexes();
    void calculateAggregates();
    void precomputeThresholdDates(double threshold);

public:
    StockDatabase();
    ~StockDatabase();

    // Uèitavanje podataka
    bool loadFromCSV(const std::string& filename, int maxRows = 1000000);

    // Ruèni unos
    void addRecord(const StockRecord& record);

    // Implementacije upita (prvih 10)
    std::vector<StockRecord> getStocksByDate(const std::string& date);
    double getAverageClosePrice(const std::string& ticker);
    double getHighestPrice(const std::string& ticker, const std::string& startDate, const std::string& endDate);
    std::set<std::string> getAllUniqueTickers();
    bool hasTicker(const std::string& ticker);
    int countDatesAboveThreshold(double threshold);
    double getClosePrice(const std::string& ticker, const std::string& date);
    std::vector<std::pair<std::string, double>> getClosePricesForTicker(const std::string& ticker);
    double getTotalVolume(const std::string& ticker);
    bool hasDataForDateAndTicker(const std::string& date, const std::string& ticker);

    // Debug metode
    void printDataStats();
    void printTickerInfo(const std::string& ticker);
};

#endif