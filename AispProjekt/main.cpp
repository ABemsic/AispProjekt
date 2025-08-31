#include "StockDatabase.h"
#include <iostream>
#include <algorithm>

int main() {
    StockDatabase db;

    std::cout << "Loading data..." << std::endl;
    if (!db.loadFromCSV("all_stock_data.csv", 1000000)) {
        std::cerr << "Failed to load data" << std::endl;
        return 1;
    }

    // Prikaz statistike podataka
    std::cout << "\n=== Data Statistics ===" << std::endl;
    db.printDataStats();

    // Pronaði neke moderne tickere za testiranje
    std::cout << "\n=== Checking available tickers ===" << std::endl;
    db.printTickerInfo("AAPL");
    db.printTickerInfo("MSFT");
    db.printTickerInfo("GOOGL");
    db.printTickerInfo("TSLA");
    db.printTickerInfo("AMZN");

    // Koristi stvarne datume iz podataka
    auto tickers = db.getAllUniqueTickers();
    std::string testTicker;
    std::string testDate;

    // Pronaði prvi ticker s dovoljno podataka
    for (const auto& ticker : tickers) {
        if (db.hasTicker(ticker)) {
            auto prices = db.getClosePricesForTicker(ticker);
            if (prices.size() > 10) {
                testTicker = ticker;
                testDate = prices[prices.size() / 2].first; // Srednji datum
                break;
            }
        }
    }

    if (testTicker.empty()) {
        std::cout << "No suitable ticker found for testing" << std::endl;
        return 1;
    }

    std::cout << "\n=== Testing with real data: " << testTicker << " ===" << std::endl;

    // 1. Dohvati sve podatke za odreðeni datum
    auto stocks = db.getStocksByDate(testDate);
    std::cout << "1. Found " << stocks.size() << " stocks for " << testDate << std::endl;

    // 2. Prosjeèna završna cijena
    double avgClose = db.getAverageClosePrice(testTicker);
    std::cout << "2. Average close price for " << testTicker << ": " << avgClose << std::endl;

    // 3. Najviša cijena (koristi raspon datuma iz podataka)
    auto prices = db.getClosePricesForTicker(testTicker);
    if (prices.size() > 2) {
        std::string startDate = prices[0].first;
        std::string endDate = prices.back().first;
        double highest = db.getHighestPrice(testTicker, startDate, endDate);
        std::cout << "3. Highest price for " << testTicker << " (" << startDate << " to " << endDate << "): " << highest << std::endl;
    }

    // 4. Jedinstvene oznake dionica
    std::cout << "4. Number of unique tickers: " << tickers.size() << std::endl;

    // 5. Provjera postojanja tickera
    bool hasTestTicker = db.hasTicker(testTicker);
    bool hasFakeTicker = db.hasTicker("FAKE123");
    std::cout << "5. Has " << testTicker << ": " << hasTestTicker << ", Has FAKE123: " << hasFakeTicker << std::endl;

    // 6. Broj datuma iznad praga (koristi realan prag)
    double threshold = avgClose * 0.5; // 50% prosjeène cijene
    int countAbove = db.countDatesAboveThreshold(threshold);
    std::cout << "6. Dates with at least one stock above " << threshold << ": " << countAbove << std::endl;

    // 7. Završna cijena za odreðeni datum
    double closePrice = db.getClosePrice(testTicker, testDate);
    std::cout << "7. " << testTicker << " close price on " << testDate << ": " << closePrice << std::endl;

    // 8. Svi datumi i cijene za dionicu
    std::cout << "8. First 5 close prices for " << testTicker << ":" << std::endl;
    for (int i = 0; i < std::min(5, (int)prices.size()); i++) {
        std::cout << "   " << prices[i].first << ": " << prices[i].second << std::endl;
    }

    // 9. Ukupni volumen
    double totalVolume = db.getTotalVolume(testTicker);
    std::cout << "9. Total volume for " << testTicker << ": " << totalVolume << std::endl;

    // 10. Provjera postojanja podataka
    bool hasData = db.hasDataForDateAndTicker(testDate, testTicker);
    std::cout << "10. Has data for " << testTicker << " on " << testDate << ": " << hasData << std::endl;

    // Ruèni unos
    std::cout << "\n=== Manual Insert ===" << std::endl;
    StockRecord newRecord("2024-01-01", "TEST", 100.0, 105.0, 99.0, 102.0, 1000000.0, 0.5, 0.0);
    db.addRecord(newRecord);

    // Testiranje nakon ruènog unosa
    std::cout << "\n=== Testing After Manual Insert ===" << std::endl;
    bool hasTest = db.hasTicker("TEST");
    std::cout << "Has TEST ticker after manual insert: " << hasTest << std::endl;

    double testClose = db.getClosePrice("TEST", "2024-01-01");
    std::cout << "TEST close price on 2024-01-01: " << testClose << std::endl;

    return 0;
}